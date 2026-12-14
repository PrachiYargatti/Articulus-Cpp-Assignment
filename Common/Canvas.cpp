
#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

namespace {
// Defaults set in Canvas::create() and restored by resetLineWidth()/resetPointSize().
const GLfloat kDefaultPointSize = 10.0f;
const GLfloat kDefaultLineWidth = 1.3f;
// Number of line segments used to approximate an ellipse / exact circle.
const int kEllipseSegments = 120;
const double kTwoPi = 6.283185307179586476925286766559;
}

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int, int)
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * static_cast<GLfloat>(std::atan2(0.0, -1.0)) / numSlices;
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle), cy + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawCircleExact(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawEllipse(cx, cy, radius, radius, 0.0, red, green, blue);
}

void Canvas::drawEllipse(double cx, double cy, double semiA, double semiB, double angle,
                         GLubyte red, GLubyte green, GLubyte blue)
{
    const double cosA = std::cos(angle);
    const double sinA = std::sin(angle);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < kEllipseSegments; ++i) {
        const double t = kTwoPi * i / kEllipseSegments;
        // Point on the axis-aligned ellipse, rotated by 'angle' about the center (canvas coords).
        const double ex = semiA * std::cos(t);
        const double ey = semiB * std::sin(t);
        const double px = cx + ex * cosA - ey * sinA;
        const double py = cy + ex * sinA + ey * cosA;
        // Same convention as drawCircle(): flip Y into OpenGL space, half-pixel offset.
        glVertex2f(static_cast<GLfloat>(px + 0.5), static_cast<GLfloat>(static_cast<double>(_height) - py + 0.5));
    }
    glEnd();
}

void Canvas::drawText(GLint x, GLint y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue)
{
    glColor3ub(red, green, blue);
    glRasterPos2f(static_cast<GLfloat>(x), static_cast<GLfloat>(static_cast<GLint>(_height) - y));
    for (size_t i = 0; i < text.size(); ++i) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, static_cast<unsigned char>(text[i]));
    }
}

void Canvas::setLineWidth(GLfloat width)
{
    glLineWidth(width);
}

void Canvas::setPointSize(GLfloat size)
{
    glPointSize(size);
}

void Canvas::resetLineWidth()
{
    glLineWidth(kDefaultLineWidth);
}

void Canvas::resetPointSize()
{
    glPointSize(kDefaultPointSize);
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

//! Forwards drag events (mouse moved while a button is held) to the canvas.
void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(kDefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
