#include "uv_tangent_demo.h"
#include <QPainter>
#include <QMouseEvent>
#include <QDebug>

UVTangentDemo::UVTangentDemo(QWidget *parent)
    : QWidget(parent), draggedVertex(-1)
{
    setMinimumSize(800, 600);
    setMouseTracking(true);

    // 初始化三角形顶点
    // 顶点 0 (红)
    vertices[0].pos = QPointF(200, 400);
    vertices[0].uv = QPointF(0.5f, 0.5f);
    vertices[0].color = Qt::red;

    // 顶点 1 (绿)
    vertices[1].pos = QPointF(500, 400);
    vertices[1].uv = QPointF(1.0f, 1.0f);
    vertices[1].color = Qt::green;

    // 顶点 2 (蓝)
    vertices[2].pos = QPointF(350, 150);
    vertices[2].uv = QPointF(0.5f, 1.0f);
    vertices[2].color = Qt::blue;

    calculateTangentSpace();
}

void UVTangentDemo::calculateTangentSpace()
{
    // 1. 计算三角形两条边 (屏幕空间向量)
    QVector2D e0(vertices[1].pos - vertices[0].pos);
    QVector2D e1(vertices[2].pos - vertices[0].pos);

    // 2. 计算对应的UV差值
    QVector2D deltaUV0(vertices[1].uv - vertices[0].uv);
    QVector2D deltaUV1(vertices[2].uv - vertices[0].uv);

    // 3. 计算分母 (UV空间的行列式)
    // 对应公式: denom = ΔU0 * ΔV1 - ΔV0 * ΔU1
    float denominator = deltaUV0.x() * deltaUV1.y() - deltaUV0.y() * deltaUV1.x();

    if (qAbs(denominator) < 0.0001f) {
        // UV退化情况 (三点共线或UV重合)，防止除零
        tangent = QVector2D(1, 0);
        bitangent = QVector2D(0, 1);
    } else {
        float r = 1.0f / denominator;

        // 4. 计算切线 (Tangent) - 对准U轴
        // 对应公式: T = (E0 * ΔV1 - E1 * ΔV0) * r
        tangent = (e0 * deltaUV1.y() - e1 * deltaUV0.y()) * r;

        // 5. 计算副切线 (Bitangent) - 对准V轴
        // 对应公式: B = (E1 * ΔU0 - E0 * ΔU1) * r
        bitangent = (e1 * deltaUV0.x() - e0 * deltaUV1.x()) * r;
    }

    // 6. 计算法线 (2D中垂直于三角形平面)
    // 在2D演示中，我们用垂直于边E0的向量来模拟法线
    normal = QVector2D(-e0.y(), e0.x()); 

    // 7. 归一化
    tangent.normalize();
    bitangent.normalize();
    normal.normalize();
    
    update(); // 触发重绘
}

void UVTangentDemo::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // --- 背景 ---
    painter.fillRect(rect(), QColor(240, 240, 245));
    
    // 网格
    painter.setPen(QPen(QColor(220, 220, 225), 1));
    for (int x = 0; x < width(); x += 50) painter.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 50) painter.drawLine(0, y, width(), y);

    // --- 绘制三角形 ---
    QPolygonF triangle;
    for (const auto &v : vertices) triangle.append(v.pos);
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(200, 220, 255, 180)); // 半透明填充
    painter.drawPolygon(triangle);
    
    painter.setPen(QPen(Qt::black, 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolygon(triangle);

    // --- 绘制顶点 ---
    for (int i = 0; i < 3; ++i) {
        painter.setPen(QPen(Qt::black, 1));
        painter.setBrush(vertices[i].color);
        painter.drawEllipse(vertices[i].pos, VERTEX_RADIUS, VERTEX_RADIUS);
        
        painter.setPen(Qt::white);
        painter.drawText(vertices[i].pos + QPointF(-3, 4), QString::number(i));
        
        painter.setPen(Qt::darkGray);
        painter.drawText(vertices[i].pos + QPointF(VERTEX_RADIUS + 5, -VERTEX_RADIUS - 5),
                        QString("UV(%1,%2)").arg(vertices[i].uv.x(), 0, 'f', 2)
                                           .arg(vertices[i].uv.y(), 0, 'f', 2));
    }

    // --- 绘制切线空间坐标系 (从顶点0出发) ---
    QPointF origin = vertices[0].pos;
    
    // 切线 (红色) -> 对准UV的U轴
    drawArrow(painter, origin, origin + tangent.toPointF() * 80, Qt::red, 12);
    painter.setPen(Qt::red);
    painter.drawText(origin + tangent.toPointF() * 85, "U轴 (切线)");

    // 副切线 (绿色) -> 对准UV的V轴
    drawArrow(painter, origin, origin + bitangent.toPointF() * 80, Qt::green, 12);
    painter.setPen(Qt::green);
    painter.drawText(origin + bitangent.toPointF() * 85, "V轴 (副切线)");

    // 法线 (蓝色) -> 垂直于表面
    drawArrow(painter, origin, origin + normal.toPointF() * 60, Qt::blue, 10);
    painter.setPen(Qt::blue);
    painter.drawText(origin + normal.toPointF() * 65, "法线");

    // --- 右上角：UV空间示意图 ---
    QPointF uvOrigin(width() - 150, 100);
    painter.setPen(QPen(Qt::gray, 1));
    painter.drawRect(uvOrigin.x() - 50, uvOrigin.y() - 50, 100, 100);
    painter.drawText(uvOrigin.x() - 40, uvOrigin.y() - 60, "UV空间");

    drawArrow(painter, uvOrigin, uvOrigin + QPointF(40, 0), Qt::red, 8);
    painter.drawText(uvOrigin + QPointF(45, 5), "U");
    drawArrow(painter, uvOrigin, uvOrigin + QPointF(0, 40), Qt::green, 8);
    painter.drawText(uvOrigin + QPointF(5, 50), "V");

    // 绘制UV点
    for (int i = 0; i < 3; ++i) {
        QPointF uvPoint = uvOrigin + QPointF(
            (vertices[i].uv.x() - 0.5f) * 100,
            (vertices[i].uv.y() - 0.5f) * 100
        );
        painter.setPen(Qt::NoPen);
        painter.setBrush(vertices[i].color);
        painter.drawEllipse(uvPoint, 5, 5);
        painter.setPen(Qt::darkGray);
        painter.drawText(uvPoint + QPointF(8, -8), QString("UV%1").arg(i));
    }

    // --- 文字说明 ---
    painter.setPen(Qt::black);
    painter.drawText(20, 30, "UV切线方向动态演示");
    painter.drawText(20, 55, "拖动顶点改变三角形形状，观察切线方向变化");
    painter.drawText(20, 80, "红色: U轴方向 (切线) - 始终对准UV空间的U方向");
    painter.drawText(20, 105, "绿色: V轴方向 (副切线) - 始终对准UV空间的V方向");
    painter.drawText(20, 130, "蓝色: 法线方向 - 垂直于三角形平面");

    // 显示公式
    painter.drawText(20, height() - 120, "切线核心公式:");
    painter.drawText(20, height() - 95, "T = (E0 * ΔUV1.y - E1 * ΔUV0.y) / denom");
    painter.drawText(20, height() - 70, "B = (E1 * ΔUV0.x - E0 * ΔUV1.x) / denom");
    painter.drawText(20, height() - 45, "denom = ΔUV0.x * ΔUV1.y - ΔUV0.y * ΔUV1.x");

    // 显示当前数值
    painter.drawText(width() - 300, height() - 80, 
                     QString("切线: (%1, %2)").arg(tangent.x(), 0, 'f', 3)
                                               .arg(tangent.y(), 0, 'f', 3));
    painter.drawText(width() - 300, height() - 55, 
                     QString("副切线: (%1, %2)").arg(bitangent.x(), 0, 'f', 3)
                                                .arg(bitangent.y(), 0, 'f', 3));
}

void UVTangentDemo::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        for (int i = 0; i < 3; ++i) {
            if (isPointNearVertex(event->pos(), vertices[i].pos)) {
                draggedVertex = i;
                break;
            }
        }
    }
}

void UVTangentDemo::mouseMoveEvent(QMouseEvent *event)
{
    if (draggedVertex >= 0) {
        vertices[draggedVertex].pos = event->pos();
        calculateTangentSpace(); // 拖动时实时重算
    }
}

void UVTangentDemo::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && draggedVertex >= 0) {
        draggedVertex = -1;
    }
}

bool UVTangentDemo::isPointNearVertex(const QPointF &point, const QPointF &vertex)
{
    QPointF diff = point - vertex;
    return diff.x() * diff.x() + diff.y() * diff.y() <= VERTEX_RADIUS * VERTEX_RADIUS;
}

void UVTangentDemo::drawArrow(QPainter &painter, const QPointF &start, const QPointF &end, 
                              const QColor &color, float headSize)
{
    painter.setPen(QPen(color, 2));
    painter.setBrush(color);
    painter.drawLine(start, end);

    QVector2D direction(end - start);
    if (direction.length() < 1e-6f) return;
    
    direction.normalize();
    QVector2D perpendicular(-direction.y(), direction.x());

    QPointF headEnd = end;
    QPointF head1 = headEnd - direction.toPointF() * headSize + perpendicular.toPointF() * headSize * 0.5f;
    QPointF head2 = headEnd - direction.toPointF() * headSize - perpendicular.toPointF() * headSize * 0.5f;

    QPolygonF arrowHead;
    arrowHead << headEnd << head1 << head2;
    painter.drawPolygon(arrowHead);
}