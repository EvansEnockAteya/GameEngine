
#pragma once

#include <QLabel>
#include <QMouseEvent>

// A QLabel that reports where and with which button it was clicked, in its
// own local pixel space. MainWindow turns that into a camera ray and does
// the picking — this class knows nothing about the scene or physics.
class RenderView : public QLabel
{
    Q_OBJECT

public:
    explicit RenderView(QWidget* parent = nullptr) : QLabel(parent) {}

signals:
    void Clicked(QPoint position, Qt::MouseButton button);

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        emit Clicked(event->pos(), event->button());
        QLabel::mousePressEvent(event);
    }
};
