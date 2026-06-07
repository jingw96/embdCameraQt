#include "videoopenglwidget.h"

#include <QMatrix4x4>

static const char *vertexShaderSource =
    "attribute highp vec4 vertex;\n"
    "attribute mediump vec2 texCoord;\n"
    "uniform mediump mat4 matrix;\n"
    "varying mediump vec2 texc;\n"
    "void main(void)\n"
    "{\n"
    "    gl_Position = matrix * vertex;\n"
    "    texc = texCoord;\n"
    "}\n";

static const char *fragmentShaderSource =
    "varying mediump vec2 texc;\n"
    "uniform sampler2D texture;\n"
    "void main(void)\n"
    "{\n"
    "    gl_FragColor = texture2D(texture, texc);\n"
    "}\n";

VideoOpenGLWidget::VideoOpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_texture(nullptr)
    , m_rotation(0)
    , m_frameDirty(false)
{
    setMinimumSize(320, 240);
}

VideoOpenGLWidget::~VideoOpenGLWidget()
{
    makeCurrent();
    delete m_texture;
    doneCurrent();
}

void VideoOpenGLWidget::setFrame(QImage image)
{
    if (image.isNull()) {
        return;
    }

    if (image.format() != QImage::Format_RGB888) {
        image = image.convertToFormat(QImage::Format_RGB888);
    }

    m_frame = std::move(image);
    m_frameDirty = true;
    update();
}

void VideoOpenGLWidget::clearFrame()
{
    m_frame = QImage();
    m_frameDirty = true;
    update();
}

void VideoOpenGLWidget::setRotation(int degrees)
{
    degrees %= 360;
    if (degrees < 0) {
        degrees += 360;
    }

    if (m_rotation == degrees) {
        return;
    }

    m_rotation = degrees;
    update();
}

void VideoOpenGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.51f, 0.51f, 0.51f, 1.0f);

    m_program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_program.bindAttributeLocation("vertex", 0);
    m_program.bindAttributeLocation("texCoord", 1);
    m_program.link();
}

void VideoOpenGLWidget::ensureTexture()
{
    if (m_frame.isNull()) {
        return;
    }

    if (!m_texture
        || m_texture->width() != m_frame.width()
        || m_texture->height() != m_frame.height()) {
        delete m_texture;
        m_texture = new QOpenGLTexture(QOpenGLTexture::Target2D);
        m_texture->setMinificationFilter(QOpenGLTexture::Linear);
        m_texture->setMagnificationFilter(QOpenGLTexture::Linear);
        m_texture->setWrapMode(QOpenGLTexture::ClampToEdge);
        m_texture->setSize(m_frame.width(), m_frame.height());
        m_texture->setFormat(QOpenGLTexture::RGB8_UNorm);
        m_texture->allocateStorage();
    }

    if (m_frameDirty) {
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (m_frame.bytesPerLine() == m_frame.width() * 3) {
            m_texture->setData(QOpenGLTexture::RGB, QOpenGLTexture::UInt8, m_frame.constBits());
        } else {
            const QImage tight = m_frame.copy();
            m_texture->setData(QOpenGLTexture::RGB, QOpenGLTexture::UInt8, tight.constBits());
        }
        m_frameDirty = false;
    }
}

void VideoOpenGLWidget::computeQuad(float &x0, float &y0, float &x1, float &y1) const
{
    if (m_frame.isNull() || width() <= 0 || height() <= 0) {
        x0 = -1.0f;
        y0 = -1.0f;
        x1 = 1.0f;
        y1 = 1.0f;
        return;
    }

    const float widgetAspect = static_cast<float>(width()) / static_cast<float>(height());
    const float imageAspect = static_cast<float>(m_frame.width()) / static_cast<float>(m_frame.height());

    if (widgetAspect > imageAspect) {
        const float w = imageAspect / widgetAspect;
        x0 = -w;
        x1 = w;
        y0 = -1.0f;
        y1 = 1.0f;
    } else {
        const float h = widgetAspect / imageAspect;
        x0 = -1.0f;
        x1 = 1.0f;
        y0 = -h;
        y1 = h;
    }
}

void VideoOpenGLWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT);

    if (m_frame.isNull()) {
        return;
    }

    ensureTexture();
    if (!m_texture) {
        return;
    }

    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
    computeQuad(x0, y0, x1, y1);

    const GLfloat vertices[] = {
        x0, y0,
        x1, y0,
        x1, y1,
        x0, y1
    };

    const GLfloat texCoords[] = {
        0.0f, 1.0f,
        1.0f, 1.0f,
        1.0f, 0.0f,
        0.0f, 0.0f
    };

    m_program.bind();
    QMatrix4x4 matrix;
    matrix.rotate(m_rotation, 0.0f, 0.0f, 1.0f);
    m_program.setUniformValue("matrix", matrix);
    m_program.setUniformValue("texture", 0);

    m_texture->bind(0);

    m_program.enableAttributeArray(0);
    m_program.enableAttributeArray(1);
    m_program.setAttributeArray(0, vertices, 2);
    m_program.setAttributeArray(1, texCoords, 2);

    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    m_program.disableAttributeArray(0);
    m_program.disableAttributeArray(1);
    m_texture->release();
    m_program.release();
}

void VideoOpenGLWidget::resizeGL(int w, int h)
{
    Q_UNUSED(w);
    Q_UNUSED(h);
}
