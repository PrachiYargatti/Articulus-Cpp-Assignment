#ifndef MyCanvas_h
#define MyCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleFitter.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"

//! Problem 2 (+ extra credit) - best-fit circle / ellipse through user-selected grid points.
//!
//! Controls: left click toggles a grid point, G fits a circle, E fits an ellipse (extra credit),
//! C clears everything, ESC quits. This class only handles input and drawing; the mathematics
//! lives in CircleFitter / EllipseFitter.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    CoordinateMapper mapper() const;

    void fitCircle();
    void fitEllipse();
    void clearAll();
    //! Forget previously fitted shapes (they no longer match the selection).
    void discardFits();

    void drawGrid();
    void drawFits();
    void drawStatus();

    GridModel   _grid;
    CircleFit   _circle;   //!< Only drawn if _circle.ok().
    EllipseFit  _ellipse;  //!< Only drawn if _ellipse.ok().
    std::string _status;
};

#endif // MyCanvas_h
