#pragma once
#include "sqlite3.h"
#include <stdint.h>
#include <vector>
#include <mutex>
#include <string>
class database {
public:
    /*
     * 账单记录结构体
     * 对应数据库中的 bill_records 表
     */
    struct BillRecord {
        // ==================== 1. 系统字段 ====================
        int id;                     // 记录 ID（自增主键）
        char room_id[32];           // 房间号
        int64_t created_at;         // 创建时间（Unix 时间戳，毫秒）

        // ==================== 2. 租客信息 ====================
        char tenant_name[64];       // 租客姓名
        char tenant_phone[20];      // 联系电话
        char tenant_id_card[20];    // 身份证号

        // ==================== 3. 账单周期 ====================
        char record_month[32];       // 账单月份（YYYY-MM）

        // ==================== 4. 读数信息 ====================
        double water_start;         // 水表起始读数
        double water_end;           // 水表结束读数
        double elec_start;          // 电表起始读数
        double elec_end;            // 电表结束读数

        // ==================== 5. 单价设置 ====================
        double water_price;         // 水费单价（元/吨）
        double elec_price;          // 电费单价（元/度）
        double rent_price;          // 房租金额
        double deposit;             // 押金金额

        // ==================== 6. 费用计算 ====================
        double water_fee;           // 水费总额
        double elec_fee;            // 电费总额
        double rent_fee;            // 房租总额
        double total_fee;           // 总费用

        // ==================== 7. 支付状态 ====================
        int is_paid;                // 是否已支付（0=未付，1=已付）
        int64_t paid_at;            // 支付时间（Unix 时间戳，毫秒）

        // ==================== 8. 扩展字段 ====================
        char remark[256];           // 备注信息
    };

public:
    database();
    virtual ~database();

    // 单例模式
    static database& instance();

public:

    bool get_distinct_rooms(const char* table_name, std::vector<database::BillRecord>& rooms);
    // 初始化与建表
    bool initialize_table(const char* db_path);
    bool create_table(const char* table_name);

    // 插入记录
    bool insert_record(const char* table_name, const BillRecord& record);

    // 更新记录
    bool update_full_record(const char* table_name, int id, const BillRecord& record);
    bool update_partial_record(const char* table_name, int id, const BillRecord& record);

    // 删除记录
    // soft_delete: true=逻辑删除（推荐），false=物理删除（危险！）
    bool delete_record(const char* table_name, int id);

    // 查询记录
    bool search_by_room(const char* table_name, const char* room_id,
                        std::vector<BillRecord>& results);
    bool search_by_name(const char* table_name, const char* name,
                        std::vector<BillRecord>& results);
    bool search_by_phone(const char* table_name, const char* phone,
                         std::vector<BillRecord>& results);
    bool search_by_month(const char* table_name, const char* month,
                         std::vector<BillRecord>& results);

    // 获取记录列表
    bool get_all_records(const char* table_name, std::vector<BillRecord>& results);
    bool get_records_by_page(const char* table_name, int offset, int limit,
                             std::vector<BillRecord>& results);

    // 统计
    int get_total_count(const char* table_name);

    // 后台循环（如果需要）
    bool circle();

private:
    sqlite3* m_db;

    // 从 SQLite 语句中提取数据填充到 BillRecord
    void fill_record(sqlite3_stmt* stmt, BillRecord& record);
private:
    std::mutex m_mutex;

};