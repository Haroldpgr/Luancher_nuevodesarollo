#include "HeadWidget.h"
#include <QImage>
#include <QOpenGLTexture>
#include <QOpenGLShaderProgram>
#include <QMouseEvent>
#include <QOpenGLFunctions>

// Para gluPerspective
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>

HeadWidget::HeadWidget(QWidget *parent)
    : QOpenGLWidget(parent), texture(nullptr), rotX(0), rotY(0) {
    setMouseTracking(true);
}

void HeadWidget::loadSkin(const QString &path) {
    if (texture) {
        delete texture;
        texture = nullptr;
    }

    QImage fullSkin(path);
    if (!fullSkin.isNull()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        fullSkin = fullSkin.flipped(Qt::Vertical);
#else
        fullSkin = fullSkin.mirrored();
#endif
        texture = new QOpenGLTexture(fullSkin);
        texture->setMinificationFilter(QOpenGLTexture::Linear);
        texture->setMagnificationFilter(QOpenGLTexture::Linear);
        update();
    }
}


void HeadWidget::setTexturePath(const QString &path) {
    QImage img(path);
    if (img.isNull()) {
        qWarning("Error: imagen no cargada desde %s", qUtf8Printable(path));
        return;
    }

    makeCurrent();

    delete texture;
    texture = nullptr;

    texture = new QOpenGLTexture(img.flipped(Qt::Vertical));
    doneCurrent();

    update();
}

void HeadWidget::initializeGL() {
    initializeOpenGLFunctions();
    qDebug("OpenGL inicializado correctamente.");
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
}

void HeadWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, GLfloat(w) / GLfloat(h), 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void HeadWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -4.0f);
    glRotatef(rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    if (texture && texture->isCreated())
        texture->bind();

    glBegin(GL_QUADS);
    // Frente (cara principal)
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f,  1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f, -1.0f,  1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f( 1.0f,  1.0f,  1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f,  1.0f,  1.0f);
    
    glEnd();

    if (texture && texture->isCreated())
        texture->release();
}

void HeadWidget::mouseMoveEvent(QMouseEvent *event) {
    QPoint delta = event->pos() - lastPos;
    lastPos = event->pos();
    rotX += delta.y() * 0.5f;
    rotY += delta.x() * 0.5f;
    update();
}
