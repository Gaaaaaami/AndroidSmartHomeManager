#include "database.h"
#include <stdio.h>
#include <string.h>

// 辅助宏，简化 strncpy 操作
#define COPY_STR(dest, src) strncpy(dest, (const char*)(src), sizeof(dest)-1); dest[sizeof(dest)-1] = '\0'

database::database() : m_db(nullptr) {}

database::~database() {
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db != nullptr) {
        sqlite3_close(m_db);
        m_db = nullptr;
        printf("database: connection closed\n");
    }
}

bool database::initialize_table(const char* path) {
    if (path == nullptr) return false;
    if (m_db != nullptr) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
    if (sqlite3_open(path, &m_db) != SQLITE_OK) {
        printf("initialize_table: failed to open database '%s'\n", path);
        return false;
    }
    sqlite3_exec(m_db, "PRAGMA encoding='UTF-8';", nullptr, nullptr, nullptr);
    char* errMsg = nullptr;
    if (sqlite3_exec(m_db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, &errMsg) != SQLITE_OK) {
        printf("WAL mode failed: %s\n", errMsg);
        sqlite3_free(errMsg);
    }
    sqlite3_busy_timeout(m_db, 3000); // ✅ 非常重要

    printf("database: successfully opened database '%s'\n", path);
    return true;
}

bool database::create_table(const char* table_name) {
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr || table_name == nullptr) return false;

    char sql[2048];
    sprintf(sql,
        "CREATE TABLE IF NOT EXISTS %s ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "room_id TEXT NOT NULL,"
        "created_at INTEGER NOT NULL,"
        "tenant_name TEXT NOT NULL,"
        "tenant_phone TEXT,"
        "tenant_id_card TEXT,"
        "record_month TEXT NOT NULL,"
        "water_start REAL NOT NULL,"
        "water_end REAL NOT NULL,"
        "elec_start REAL NOT NULL,"
        "elec_end REAL NOT NULL,"
        "water_price REAL NOT NULL,"
        "elec_price REAL NOT NULL,"
        "rent_price REAL NOT NULL,"
        "deposit REAL NOT NULL,"
        "water_fee REAL NOT NULL,"
        "elec_fee REAL NOT NULL,"
        "rent_fee REAL NOT NULL,"
        "total_fee REAL NOT NULL,"
        "is_paid INTEGER DEFAULT 0,"
        "paid_at INTEGER DEFAULT 0,"
        "remark TEXT DEFAULT '',"
        "UNIQUE(room_id, record_month)"
        ");",
        table_name);

    char* err_msg = nullptr;
    if (sqlite3_exec(m_db, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        printf("create_table [%s] failed: %s\n", table_name, err_msg);
        sqlite3_free(err_msg);
        return false;
    }
    printf("create_table [%s] success\n", table_name);
    return true;
}

// 填充 Record 的辅助函数
void database::fill_record(sqlite3_stmt* stmt, BillRecord& r) {
    //std::lock_guard<std::mutex> d(this->m_mutex);
    int i = 0;
    r.id = sqlite3_column_int(stmt, i++);
    COPY_STR(r.room_id, sqlite3_column_text(stmt, i++));
    r.created_at = sqlite3_column_int64(stmt, i++);
    COPY_STR(r.tenant_name, sqlite3_column_text(stmt, i++));
    COPY_STR(r.tenant_phone, sqlite3_column_text(stmt, i++));
    COPY_STR(r.tenant_id_card, sqlite3_column_text(stmt, i++));
    COPY_STR(r.record_month, sqlite3_column_text(stmt, i++));
    r.water_start = sqlite3_column_double(stmt, i++);
    r.water_end = sqlite3_column_double(stmt, i++);
    r.elec_start = sqlite3_column_double(stmt, i++);
    r.elec_end = sqlite3_column_double(stmt, i++);
    r.water_price = sqlite3_column_double(stmt, i++);
    r.elec_price = sqlite3_column_double(stmt, i++);
    r.rent_price = sqlite3_column_double(stmt, i++);
    r.deposit = sqlite3_column_double(stmt, i++);
    r.water_fee = sqlite3_column_double(stmt, i++);
    r.elec_fee = sqlite3_column_double(stmt, i++);
    r.rent_fee = sqlite3_column_double(stmt, i++);
    r.total_fee = sqlite3_column_double(stmt, i++);
    r.is_paid = sqlite3_column_int(stmt, i++);
    r.paid_at = sqlite3_column_int64(stmt, i++);
    COPY_STR(r.remark, sqlite3_column_text(stmt, i++));
}

bool database::get_distinct_rooms(const char* table_name, std::vector<database::BillRecord>& results) {
    std::lock_guard<std::mutex> d(this->m_mutex);


    if (m_db == nullptr || table_name == nullptr) return false;
    results.clear();

    /*
     * 核心 SQL 逻辑：
     * 1. 按 room_id 分组（去重房间号）
     * 2. 每组取 created_at 最大的那条记录（最新账单）
     * 3. 关联原表获取完整字段
     */
    const char* sql =
        "SELECT t.* FROM %s t "
        "INNER JOIN ("
        "SELECT room_id, MAX(record_month) as latest_month "  // 关键修改：用 MAX(record_month)
        "FROM %s GROUP BY room_id"
        ") sub ON t.room_id = sub.room_id AND t.record_month = sub.latest_month "
        "ORDER BY t.room_id ASC;";

    char full_sql[2048];
    sprintf(full_sql, sql, table_name, table_name); // 两次替换表名

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        printf("get_distinct_room_records: prepare failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }

    // 遍历结果，填充 BillRecord
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = {0};
        fill_record(stmt, r); // 复用已有的 fill_record 辅助函数
        results.push_back(r);
    }

    sqlite3_finalize(stmt);
    return true;
}
bool database::insert_record(const char* table_name, const BillRecord& r) {

    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr || table_name == nullptr) return false;

    const char* sql =
        "INSERT INTO %s ("
        "room_id, created_at, tenant_name, tenant_phone, tenant_id_card, "
        "record_month, water_start, water_end, elec_start, elec_end, "
        "water_price, elec_price, rent_price, deposit, "
        "water_fee, elec_fee, rent_fee, total_fee, "
        "is_paid, paid_at, remark"
        ") VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);";

    char full_sql[2048];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    int idx = 1;
    sqlite3_bind_text(stmt, idx++, r.room_id, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, idx++, r.created_at);
    sqlite3_bind_text(stmt, idx++, r.tenant_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.tenant_phone, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.tenant_id_card, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.record_month, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, idx++, r.water_start);
    sqlite3_bind_double(stmt, idx++, r.water_end);
    sqlite3_bind_double(stmt, idx++, r.elec_start);
    sqlite3_bind_double(stmt, idx++, r.elec_end);
    sqlite3_bind_double(stmt, idx++, r.water_price);
    sqlite3_bind_double(stmt, idx++, r.elec_price);
    sqlite3_bind_double(stmt, idx++, r.rent_price);
    sqlite3_bind_double(stmt, idx++, r.deposit);
    sqlite3_bind_double(stmt, idx++, r.water_fee);
    sqlite3_bind_double(stmt, idx++, r.elec_fee);
    sqlite3_bind_double(stmt, idx++, r.rent_fee);
    sqlite3_bind_double(stmt, idx++, r.total_fee);
    sqlite3_bind_int(stmt, idx++, r.is_paid);
    sqlite3_bind_int64(stmt, idx++, r.paid_at);
    sqlite3_bind_text(stmt, idx++, r.remark, -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        printf("insert_record failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }
    printf("insert_record success\n");
    return true;
}

// ======================= 查询函数 =======================
// 注意：这里的 SELECT 必须包含所有字段，顺序要和 fill_record 一致

bool database::search_by_room(const char* table_name, const char* room_id, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr || room_id == nullptr) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s WHERE room_id = ? ORDER BY record_month DESC;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, room_id, -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

bool database::search_by_name(const char* table_name, const char* name, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr || name == nullptr) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s WHERE CAST(tenant_name AS TEXT) LIKE ? COLLATE NOCASE ORDER BY created_at DESC;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);

    char like_name[128];
    sprintf(like_name, "%%%s%%", name);
    sqlite3_bind_text(stmt, 1, like_name, -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

bool database::search_by_phone(const char* table_name, const char* phone, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr || phone == nullptr) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s WHERE tenant_phone LIKE ? ORDER BY created_at DESC;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);

    char like_phone[64];
    sprintf(like_phone, "%%%s%%", phone);
    sqlite3_bind_text(stmt, 1, like_phone, -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

bool database::search_by_month(const char* table_name, const char* month, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr || month == nullptr) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s WHERE record_month = ? ORDER BY room_id ASC;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, month, -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

bool database::get_all_records(const char* table_name, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s ORDER BY created_at DESC;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

bool database::get_records_by_page(const char* table_name, int offset, int range, std::vector<BillRecord>& results) {
    if (m_db == nullptr || table_name == nullptr || offset < 0 || range <= 0) return false;
    results.clear();

    const char* sql =
        "SELECT id,room_id,created_at,tenant_name,tenant_phone,tenant_id_card,"
        "record_month,water_start,water_end,elec_start,elec_end,"
        "water_price,elec_price,rent_price,deposit,"
        "water_fee,elec_fee,rent_fee,total_fee,is_paid,paid_at,remark "
        "FROM %s ORDER BY created_at DESC LIMIT ? OFFSET ?;";

    char full_sql[1024];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, range);
    sqlite3_bind_int(stmt, 2, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        BillRecord r = { 0 };
        fill_record(stmt, r);
        results.push_back(r);
    }
    sqlite3_finalize(stmt);
    return true;
}

int database::get_total_count(const char* table_name) {
    if (m_db == nullptr || table_name == nullptr) return 0;
    char sql[256];
    sprintf(sql, "SELECT COUNT(*) FROM %s;", table_name);
    sqlite3_stmt* stmt = nullptr;
    int count = 0;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            count = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return count;
}

bool database::update_full_record(const char* table_name, int id, const BillRecord& r) {
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr || table_name == nullptr) return false;

    const char* sql =
        "UPDATE %s SET "
        "room_id=?, created_at=?, tenant_name=?, tenant_phone=?, tenant_id_card=?, "
        "record_month=?, water_start=?, water_end=?, elec_start=?, elec_end=?, "
        "water_price=?, elec_price=?, rent_price=?, deposit=?, "
        "water_fee=?, elec_fee=?, rent_fee=?, total_fee=?, "
        "is_paid=?, paid_at=?, remark=? "
        "WHERE id=?;";

    char full_sql[2048];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    int idx = 1;
    sqlite3_bind_text(stmt, idx++, r.room_id, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, idx++, r.created_at);
    sqlite3_bind_text(stmt, idx++, r.tenant_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.tenant_phone, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.tenant_id_card, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, idx++, r.record_month, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, idx++, r.water_start);
    sqlite3_bind_double(stmt, idx++, r.water_end);
    sqlite3_bind_double(stmt, idx++, r.elec_start);
    sqlite3_bind_double(stmt, idx++, r.elec_end);
    sqlite3_bind_double(stmt, idx++, r.water_price);
    sqlite3_bind_double(stmt, idx++, r.elec_price);
    sqlite3_bind_double(stmt, idx++, r.rent_price);
    sqlite3_bind_double(stmt, idx++, r.deposit);
    sqlite3_bind_double(stmt, idx++, r.water_fee);
    sqlite3_bind_double(stmt, idx++, r.elec_fee);
    sqlite3_bind_double(stmt, idx++, r.rent_fee);
    sqlite3_bind_double(stmt, idx++, r.total_fee);
    sqlite3_bind_int(stmt, idx++, r.is_paid);
    sqlite3_bind_int64(stmt, idx++, r.paid_at);
    sqlite3_bind_text(stmt, idx++, r.remark, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, idx++, id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        printf("update_full_record failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }
    printf("update_full_record success for id=%d\n", id);
    return true;
}

bool database::update_partial_record(const char* table_name, int id, const BillRecord& r)
{
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr || table_name == nullptr) return false;

    const char* sql =
        "UPDATE %s SET is_paid=?, paid_at=?, remark=? WHERE id=?;";

    char full_sql[512];
    sprintf(full_sql, sql, table_name);

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, full_sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, r.is_paid);
    sqlite3_bind_int64(stmt, 2, r.paid_at);
    sqlite3_bind_text(stmt, 3, r.remark, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        printf("update_partial_record failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }
    printf("update_partial_record success for id=%d\n", id);
    return true;
}

bool database::delete_record(const char* table_name, int id) {
    // 参数检查
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr || table_name == nullptr) {
        printf("delete_record: invalid parameters\n");
        return false;
    }
    if (id <= 0) {
        printf("delete_record: invalid id\n");
        return false;
    }

    char sql[512];
    sqlite3_stmt* stmt = nullptr;


    // ---------- 物理删除（硬删除）----------
    // 警告：这行数据将从宇宙中消失！
    printf("delete_record: performing HARD delete on id=%d (DANGER!)\n", id);
    sprintf(sql, "DELETE FROM %s WHERE id = ?;", table_name);

    // 预编译 SQL
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        printf("delete_record: prepare failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }

    // 绑定 ID 参数
    sqlite3_bind_int(stmt, 1, id);

    // 执行
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt); // 释放资源

    if (rc != SQLITE_DONE) {
        printf("delete_record: execution failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }

    printf("delete_record: success (id=%d)\n", id);
    return true;
}

bool database::circle()
{
    std::lock_guard<std::mutex> d(this->m_mutex);
    if (m_db == nullptr) {
        printf("clear_all_tables: database not initialized\n");
        return false;
    }

    // 获取所有表名
    const char* sql = "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%';";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        printf("clear_all_tables: prepare failed: %s\n", sqlite3_errmsg(m_db));
        return false;
    }

    std::vector<std::string> table_names;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* table_name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        table_names.emplace_back(table_name);
    }
    sqlite3_finalize(stmt);

    // 清空每个表
    for (const auto& table_name : table_names) {
        char clear_sql[512];
        sprintf(clear_sql, "DELETE FROM %s;", table_name.c_str());

        sqlite3_stmt* clear_stmt = nullptr;
        sqlite3_prepare_v2(m_db, clear_sql, -1, &clear_stmt, nullptr);
        sqlite3_step(clear_stmt);
        sqlite3_finalize(clear_stmt);

        // 重置自增ID
        char seq_sql[512];
        sprintf(seq_sql, "DELETE FROM sqlite_sequence WHERE name='%s';", table_name.c_str());
        sqlite3_prepare_v2(m_db, seq_sql, -1, &clear_stmt, nullptr);
        sqlite3_step(clear_stmt);
        sqlite3_finalize(clear_stmt);

        printf("clear_all_tables: cleared table %s\n", table_name.c_str());
    }

    printf("clear_all_tables: all tables cleared\n");
    return true;
}

database &database::instance()
{
    static database ins;
    return ins;
}
