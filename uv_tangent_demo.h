#ifndef UVTANGENTDEMO_H
#define UVTANGENTDEMO_H

#include <QWidget>
#include <QVector2D>

class UVTangentDemo : public QWidget
{
    Q_OBJECT

public:
    explicit UVTangentDemo(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    struct Vertex {
        QPointF pos;      // 2D位置 (屏幕空间)
        QPointF uv;       // UV坐标 (纹理空间)
        QColor color;     // 顶点颜色
    };

    // 三角形数据
    Vertex vertices[3];

    // 切线空间向量 (屏幕空间中的方向)
    QVector2D tangent;
    QVector2D bitangent;
    QVector2D normal;

    // 交互状态
    int draggedVertex; // -1 表示没有拖动
    static constexpr float VERTEX_RADIUS = 8.0f;

    // 核心计算逻辑
    void calculateTangentSpace();

    // 辅助绘制函数
    bool isPointNearVertex(const QPointF &point, const QPointF &vertex);
    void drawArrow(QPainter &painter, const QPointF &start, const QPointF &end,
                   const QColor &color, float headSize = 10.0f);
};

#endif // UVTANGENTDEMO_H