#include "Skin3DWidget.h"
#include <QtMath>
#include <QOpenGLFunctions>
#include <QMouseEvent>

Skin3DWidget::Skin3DWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFixedSize(160, 240);
    setMouseTracking(true);
}

void Skin3DWidget::setSkin(const QImage &img) {
    // Reemplazamos .mirrored(false, true) con .flipped(Qt::Vertical)
    skin = img.convertToFormat(QImage::Format_RGBA8888).flipped(Qt::Vertical);
    update();
}

void Skin3DWidget::initializeGL() {
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
}

void Skin3DWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = float(w) / h;
    float zNear = 1.0f, zFar = 100.0f;
    float top = zNear * tanf(qDegreesToRadians(60.0f / 2));
    glFrustum(-top*aspect, top*aspect, -top, top, zNear, zFar);
    glMatrixMode(GL_MODELVIEW);
}

void Skin3DWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(0, -1.0f, -6.0f);
    glRotatef(pitch, 1,0,0);
    glRotatef(yaw, 0,1,0);

    if (skin.isNull()) return;

    if (textureId) glDeleteTextures(1, &textureId);
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,skin.width(),skin.height(),0,GL_RGBA,GL_UNSIGNED_BYTE,skin.bits());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);

    // Cabeza
    drawCube(0,1.5f,0,1,1,1,
             QRect(8,8,8,8), QRect(24,8,8,8),
             QRect(0,8,8,8), QRect(16,8,8,8),
             QRect(8,0,8,8), QRect(16,0,8,8));

    // Cuerpo
    drawCube(0,0.75f,0,1,1.5f,0.5f,
             QRect(20,20,8,12), QRect(32,20,8,12),
             QRect(16,20,4,12), QRect(28,20,4,12),
             QRect(20,16,8,4), QRect(28,16,8,4));

    // Pierna izquierda
    drawCube(-0.3f,-0.75f,0,0.5f,1.5f,0.5f,
             QRect(4,20,4,12), QRect(8,20,4,12),
             QRect(0,20,4,12), QRect(12,20,4,12),
             QRect(4,16,4,4), QRect(8,16,4,4));

    // Pierna derecha
    drawCube(0.3f,-0.75f,0,0.5f,1.5f,0.5f,
             QRect(4,20,4,12), QRect(8,20,4,12),
             QRect(0,20,4,12), QRect(12,20,4,12),
             QRect(4,16,4,4), QRect(8,16,4,4));

    // Brazo izquierda
    drawCube(-0.75f,0.75f,0,0.5f,1.5f,0.5f,
             QRect(44,20,4,12), QRect(48,20,4,12),
             QRect(40,20,4,12), QRect(52,20,4,12),
             QRect(44,16,4,4), QRect(48,16,4,4));

    // Brazo derecha
    drawCube(0.75f,0.75f,0,0.5f,1.5f,0.5f,
             QRect(44,20,4,12), QRect(48,20,4,12),
             QRect(40,20,4,12), QRect(52,20,4,12),
             QRect(44,16,4,4), QRect(48,16,4,4));
}

void Skin3DWidget::drawCube(float x, float y, float z, float w, float h, float d,
                            const QRect &front, const QRect &back,
                            const QRect &left, const QRect &right,
                            const QRect &top, const QRect &bottom)
{
    float hw = w/2, hh = h/2, hd = d/2;
    auto uv = [&](const QRect &r, float u, float v) {
        return QPointF((r.x()+u*r.width())/skin.width(),
                       (r.y()+v*r.height())/skin.height());
    };
    auto tv = [&](const QRect &r, float u, float v, float vx, float vy, float vz){
        QPointF t = uv(r, u, v);
        glTexCoord2f(t.x(), t.y());
        glVertex3f(x + hw*vx, y + hh*vy, z + hd*vz);
    };

    glBegin(GL_QUADS);
    tv(front, 0,0,-1,1,1);  tv(front,1,0,1,1,1);
    tv(front, 1,1,1,-1,1); tv(front,0,1,-1,-1,1);
    tv(back,0,0,1,1,-1); tv(back,1,0,-1,1,-1);
    tv(back,1,1,-1,-1,-1); tv(back,0,1,1,-1,-1);
    tv(left,0,0,-1,1,-1); tv(left,1,0,-1,1,1);
    tv(left,1,1,-1,-1,1); tv(left,0,1,-1,-1,-1);
    tv(right,0,0,1,1,1); tv(right,1,0,1,1,-1);
    tv(right,1,1,1,-1,-1); tv(right,0,1,1,-1,1);
    tv(top,0,0,-1,1,-1); tv(top,1,0,1,1,-1);
    tv(top,1,1,1,1,1); tv(top,0,1,-1,1,1);
    tv(bottom,0,0,-1,-1,1); tv(bottom,1,0,1,-1,1);
    tv(bottom,1,1,1,-1,-1); tv(bottom,0,1,-1,-1,-1);
    glEnd();
}

void Skin3DWidget::mouseMoveEvent(QMouseEvent *e) {
    yaw = (e->pos().x() - width()/2.0f) * 0.2f;
    pitch = (e->pos().y() - height()/2.0f) * 0.2f;
    update();
}
