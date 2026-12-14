#ifndef MyCanvas_h
#define MyCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GeometryUtils.h"
#include "GridModel.h"

//! Problem 1 - circle rasterization.
//!
//! The user presses the left mouse button to set the circle center (exactly where the mouse is,
//! no snapping), drags to set the radius and releases to see which grid points best represent
//! the circle. This class only handles input, state and drawing; the geometry is done by
//! CircleRasterizer and the lattice is owned by GridModel.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    //! Interaction state machine.
    enum Phase {
        PhaseIdle,      //!< Nothing drawn yet.
        PhaseDragging,  //!< Left button is down: preview circle follows the mouse.
        PhaseDone       //!< Button released: rasterized result is shown.
    };

    //! Mapper for the current window size (cheap; rebuilt on demand so resizing just works).
    CoordinateMapper mapper() const;

    void beginCircle(int x, int y);
    void updateRadius(int x, int y);
    void finishCircle(int x, int y);

    void drawGrid();
    void drawPreview();
    void drawResult();
    void drawStatus();

    GridModel    _grid;
    Phase        _phase;
    //! While dragging, the circle is kept in canvas pixels (what the user is physically drawing).
    geom::Point2 _dragCenter;
    double       _dragRadius;
    //! After release it is converted once to grid space, which is independent of the window size.
    geom::Point2 _circleCenter;
    double       _circleRadius;
    RasterResult _raster;
    std::string  _status;
};

#endif // MyCanvas_h
