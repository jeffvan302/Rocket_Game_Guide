#pragma once
#include "desk.h"
inline Desk *desk = nullptr;
class Scope : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int panel MEMBER panel NOTIFY panelChanged)
    int panel = 0;
    int hoverColumn = -1, hoverNode = -1;
    void selectNode(int column, int node);
    QImage sky;
    using P = QPointF;
    using C = QColor;
    const C text{"#e7f1ff"}, muted{"#94a6c1"}, mint{"#54e4ca"}, blue{"#7f9bff"}, orange{"#ffb16b"};
    void label(QPainter &p, double x, double y, QString s, C color, int px = 11) {
        QFont font("Consolas");
        font.setPixelSize(px);
        p.setFont(font);
        p.setPen(color);
        p.drawText(P(x, y), s);
    }
    void landscape(double W, double H);
    void scene(QPainter &, double, double);
    void graph(QPainter &, double, double);
    void network(QPainter &, double, double);

  public:
    Q_INVOKABLE QJsonObject nodeInfo(double x, double y);
    Q_INVOKABLE void clearNode() { selectNode(-1, -1); }
    Scope() {
        connect(desk, &Desk::frame, this, [this] {
            if (panel == 0)
                update();
        });
        connect(desk, &Desk::testPlot, this, [this] {
            if (panel == 3)
                update();
        });
        connect(desk, &Desk::panels, this, [this] {
            if (panel)
                update();
        });
    }
    void paint(QPainter *painter) override {
        auto &p = *painter;
        double w = width(), h = height();
        if (w < 40 || h < 40)
            return;
        p.setRenderHint(QPainter::Antialiasing);
        if (panel == 1 || panel == 3)
            graph(p, w, h);
        else if (panel == 2)
            network(p, w, h);
        else
            scene(p, w, h);
    }
  Q_SIGNALS:
    void panelChanged();
};
