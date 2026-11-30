#include "Canvas.h"

#include <algorithm>
#include <cmath>

namespace
{
    //! GLUT callbacks are plain functions without a user data argument, so one pointer to
    //! the receiving canvas is unavoidable. It is private to this file and does not own.
    Canvas* activeInstance = nullptr;

    void displayCallback() { Canvas::activeCanvas().display(); }
    void reshapeCallback(int width, int height) { Canvas::activeCanvas().reshape(width, height); }
    void keyboardCallback(unsigned char key, int x, int y) { Canvas::activeCanvas().onKeyboard(key, x, y); }
    void motionCallback(int x, int y) { Canvas::activeCanvas().onMouseDrag(x, y); }

    void mouseCallback(int button, int state, int x, int y)
    {
        Canvas::activeCanvas().onMouseButton(button, state, x, y);
    }

    //! Number of line segments for a curve, so that each is only a few pixels long.
    int segmentCount(double largestRadius)
    {
        static const double pixelsPerSegment = 4.0;
        static const int fewest = 32;
        static const int most = 1024;
        const double wanted = 2.0 * geometry::pi * largestRadius / pixelsPerSegment;
        return static_cast<int>(std::max<double>(fewest, std::min<double>(most, wanted)));
    }
}

void Canvas::create(int width, int height, const std::string& title)
{
    _width = width;
    _height = height;
    activeInstance = this;

    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
}

void Canvas::reshape(int width, int height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Top and bottom are swapped so that Y points down, matching mouse coordinates.
    gluOrtho2D(0, _width, _height, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Canvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    static const unsigned char escapeKey = 27;
    if (key == escapeKey) {
        std::exit(0);
    }
}

void Canvas::onMouseDrag(int /*x*/, int /*y*/)
{
}

Canvas& Canvas::activeCanvas()
{
    return *activeInstance;
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::setTitle(const std::string& title)
{
    glutSetWindowTitle(title.c_str());
}

void Canvas::drawPoint(const geometry::Vec2& position, double diameter, const Color& color)
{
    glPointSize(static_cast<GLfloat>(diameter));
    glColor3ub(color.red, color.green, color.blue);
    glBegin(GL_POINTS);
    glVertex2d(position.x, position.y);
    glEnd();
}

void Canvas::drawCircle(const geometry::Circle& circle, const Color& color, double lineWidth)
{
    drawEllipse({ circle.center, circle.radius, circle.radius, 0.0 }, color, lineWidth);
}

void Canvas::drawEllipse(const geometry::Ellipse& ellipse, const Color& color, double lineWidth)
{
    const int segments = segmentCount(ellipse.semiMajor);
    const double cosRotation = std::cos(ellipse.rotation);
    const double sinRotation = std::sin(ellipse.rotation);

    glLineWidth(static_cast<GLfloat>(lineWidth));
    glColor3ub(color.red, color.green, color.blue);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segments; ++i) {
        const double angle = 2.0 * geometry::pi * i / segments;
        const double u = ellipse.semiMajor * std::cos(angle);
        const double v = ellipse.semiMinor * std::sin(angle);
        glVertex2d(ellipse.center.x + u * cosRotation - v * sinRotation,
                   ellipse.center.y + u * sinRotation + v * cosRotation);
    }
    glEnd();
}
