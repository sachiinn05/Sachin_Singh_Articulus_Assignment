#ifndef Canvas_h
#define Canvas_h

#include <cstdlib> // Must precede glut.h, which otherwise redeclares exit().
#include <string>

#include "glut.h"

#include "Geometry.h"

//! An 8 bit per channel RGB colour.
struct Color
{
    GLubyte red;
    GLubyte green;
    GLubyte blue;
};

//! Canvas represents a 2D window with built-in support for drawing points, circles and
//! ellipses, and for processing window refresh, resize, mouse and keyboard events.
//! The canvas coordinate system origin is located in the upper left hand corner with the
//! X axis pointing right and the Y axis pointing down. Units are pixels.
//!
//! Changes with respect to the skeleton: mouse drag events, floating point coordinates,
//! per shape line widths, ellipses, and no transfer of object ownership.
class Canvas
{
public:
    virtual ~Canvas() = default;

    //! Disable copying: GLUT callbacks refer to one particular instance.
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    //! Create the window and route its events to this canvas.
    //! The caller keeps ownership, and the object must outlive the GLUT event loop.
    void create(int width, int height, const std::string& title);

    //! Receive window resize events.
    void reshape(int width, int height);
    //! Redraw the entire canvas.
    virtual void display() = 0;
    //! Receive keyboard input.
    virtual void onKeyboard(unsigned char key, int x, int y);
    //! Receive mouse button presses and releases.
    //! \param button   GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON or GLUT_RIGHT_BUTTON.
    //! \param state    GLUT_UP or GLUT_DOWN.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive mouse motion while any button is held down.
    virtual void onMouseDrag(int x, int y);

    //! The canvas that receives GLUT events. Valid after create().
    static Canvas& activeCanvas();

protected:
    Canvas() = default;

    int width() const { return _width; }
    int height() const { return _height; }

    //! Request a redraw.
    void refresh();
    //! Clear the canvas to the background colour.
    void clear();
    //! Show the finished frame on the screen.
    void swapBuffers();
    //! Change the window title, used here to show instructions and status.
    void setTitle(const std::string& title);

    //! Draw a round point with the given diameter in pixels.
    void drawPoint(const geometry::Vec2& position, double diameter, const Color& color);
    //! Draw a circle outline.
    void drawCircle(const geometry::Circle& circle, const Color& color, double lineWidth);
    //! Draw an ellipse outline.
    void drawEllipse(const geometry::Ellipse& ellipse, const Color& color, double lineWidth);

private:
    int _width = 0;
    int _height = 0;
};

#endif // Canvas_h
