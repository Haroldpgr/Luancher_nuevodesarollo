#pragma once
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QMouseEvent>
#include <QMatrix4x4>
#include <QOpenGLTexture>

class HeadWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit HeadWidget(QWidget *parent = nullptr);
    void setTexturePath(const QString &path);
    void loadSkin(const QString &path);
protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    QOpenGLTexture *texture = nullptr;
    float rotX = 0, rotY = 0;
    QPoint lastPos;
};
