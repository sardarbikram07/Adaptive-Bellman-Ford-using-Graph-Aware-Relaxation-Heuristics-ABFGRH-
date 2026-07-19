#pragma once

#include <QWidget>
#include <QTimer>
#include <QPainter>
#include <QScrollArea>

namespace abfgrh {

// A custom canvas that animates a shortest-path tree cycle closure
class DemoCanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit DemoCanvasWidget(QWidget* parent = nullptr);
    void start_animation();
    void stop_animation();

protected:
    void paintEvent(QPaintEvent* event) override;

private slots:
    void update_frame();

private:
    int m_step;
    QTimer* m_timer;
};

class ResearchDemoPage : public QWidget {
    Q_OBJECT

public:
    explicit ResearchDemoPage(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void setup_ui();

    DemoCanvasWidget* m_canvas;
};

} // namespace abfgrh
