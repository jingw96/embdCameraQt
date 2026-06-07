#ifndef VIDEOOPENGLWIDGET_H
#define VIDEOOPENGLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QImage>

class VideoOpenGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit VideoOpenGLWidget(QWidget *parent = nullptr);
    ~VideoOpenGLWidget();

    void setFrame(QImage image);
    void clearFrame();
    void setRotation(int degrees);

protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

private:
    void ensureTexture();
    void computeQuad(float &x0, float &y0, float &x1, float &y1) const;

    QOpenGLShaderProgram m_program;
    QOpenGLTexture *m_texture;
    QImage m_frame;
    int m_rotation;
    bool m_frameDirty;
};

#endif // VIDEOOPENGLWIDGET_H
