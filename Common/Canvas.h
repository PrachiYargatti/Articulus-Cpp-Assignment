#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
//!
//! Changes compared with the supplied skeleton (everything else is unchanged):
//!  * onMouseMotion(): new virtual handler, called while a mouse button is held (needed for the
//!    click-and-drag interaction of Problem 1). Registered with glutMotionFunc().
//!  * setLineWidth()/setPointSize() and their reset functions, so callers can draw thick lines.
//!  * drawCircleExact(): circle with floating point center/radius (drawCircle() rounds to pixels).
//!  * drawEllipse(): rotated ellipse (extra credit).
//!  * drawText(): status line using GLUT bitmap fonts.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive mouse movement events that occur while a mouse button is pressed (dragging).
    //! The default implementation ignores them.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Same as drawCircle() but with floating point center and radius (no rounding to pixels).
    void drawCircleExact(double cx, double cy, double radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw an ellipse outline.
    //! \param cx,cy    Center in canvas pixels.
    //! \param semiA    Semi-axis length along the direction given by \p angle.
    //! \param semiB    Semi-axis length perpendicular to that direction.
    //! \param angle    Rotation of the \p semiA axis from the +X axis in radians, measured in the
    //!                 canvas coordinate system (Y down, so positive angles turn clockwise).
    void drawEllipse(double cx, double cy, double semiA, double semiB, double angle,
                     GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a line of text with its baseline starting at (x, y) in canvas pixels.
    void drawText(GLint x, GLint y, const std::string& text, GLubyte red, GLubyte green, GLubyte blue);
    //! Set the pen width used by subsequent line drawing, in pixels.
    void setLineWidth(GLfloat width);
    //! Set the diameter used by subsequent point drawing, in pixels.
    void setPointSize(GLfloat size);
    //! Restore the default pen width / point size chosen in create().
    void resetLineWidth();
    void resetPointSize();
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
