#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QImage>

class Skin3DWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit Skin3DWidget(QWidget *parent = nullptr);
    void setSkin(const QImage &img);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void drawPlayerModel();
    void paintGL() override;
    void mouseMoveEvent(QMouseEvent *event) override;
private:

    void drawCube(float x, float y, float z, float w, float h, float d,
                  const QRect &front, const QRect &back,
                  const QRect &left, const QRect &right,
                  const QRect &top, const QRect &bottom);
    QImage skin;
    float pitch = 0.0f;
    float yaw = 0.0f;
    GLuint textureId = 0;
};

