#include "MyCanvas.h"
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include "AppConfig.h"

namespace {
const unsigned char kKeyEscape = 27;
const char* const kHelpText =
    "Click: select/deselect point | G: best-fit circle | E: best-fit ellipse | C: clear | ESC: quit";
//! Line width of the fitted shapes - a bit thicker than the default so they stand out.
const float kFitLineWidth = 2.5f;
}

MyCanvas::MyCanvas()
{
    _status = "Select at least 3 points (5 for an ellipse).";
}

MyCanvas::~MyCanvas()
{
}

CoordinateMapper MyCanvas::mapper() const
{
    return CoordinateMapper(_width, _height, config::kGridColumns, config::kGridRows, config::kGridMarginFraction);
}

// ---------------------------------------------------------------------------------------------
// Rendering. Fixed order: grid points (gray, then blue), fitted shapes, text.
// ---------------------------------------------------------------------------------------------

void MyCanvas::display()
{
    clear();
    drawGrid();
    drawFits();
    drawStatus();
    swapBuffers();
}

void MyCanvas::drawGrid()
{
    const CoordinateMapper map = mapper();
    for (int pass = 0; pass < 2; ++pass) {
        const bool drawSelected = (pass == 1);
        setPointSize(drawSelected ? config::kPointSizeSelected : config::kPointSizeUnselected);
        const config::Rgb& color = drawSelected ? config::kBlue : config::kGray;
        for (int i = 0; i < _grid.count(); ++i) {
            const GridModel::Point& p = _grid.at(i);
            if (p.selected != drawSelected) {
                continue;
            }
            const geom::Point2 c = map.gridToCanvas(geom::Point2(p.col, p.row));
            drawPoint(geom::roundToInt(c.x), geom::roundToInt(c.y), color.r, color.g, color.b);
        }
    }
    resetPointSize();
}

void MyCanvas::drawFits()
{
    const CoordinateMapper map = mapper();
    const double s = map.spacing();
    setLineWidth(kFitLineWidth);
    if (_circle.ok()) {
        const geom::Point2 c = map.gridToCanvas(_circle.center);
        drawCircleExact(c.x, c.y, _circle.radius * s, config::kRed.r, config::kRed.g, config::kRed.b);
    }
    if (_ellipse.ok()) {
        const geom::Point2 c = map.gridToCanvas(_ellipse.center);
        // Grid space and canvas space have the same orientation (both Y down) and the mapping is a
        // uniform scale, so the angle carries over unchanged.
        drawEllipse(c.x, c.y, _ellipse.semiMajor * s, _ellipse.semiMinor * s, _ellipse.angle,
                    config::kGreen.r, config::kGreen.g, config::kGreen.b);
    }
    resetLineWidth();
}

void MyCanvas::drawStatus()
{
    const int h = static_cast<int>(_height);
    drawText(10, h - 28, _status, config::kText.r, config::kText.g, config::kText.b);
    drawText(10, h - 10, kHelpText, config::kText.r, config::kText.g, config::kText.b);
}

// ---------------------------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------------------------

void MyCanvas::discardFits()
{
    _circle  = CircleFit();
    _ellipse = EllipseFit();
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    discardFits();
    _status = "Grid cleared. Select at least 3 points (5 for an ellipse).";
}

void MyCanvas::fitCircle()
{
    _circle = CircleFitter::fit(_grid.selectedPositions());
    std::ostringstream text;
    if (_circle.ok()) {
        text << std::fixed << std::setprecision(3)
             << "Circle: center (" << _circle.center.x << ", " << _circle.center.y << "), radius "
             << _circle.radius << ", RMS error " << _circle.rmsError << " (grid units)";
    } else {
        text << describeStatus(_circle.status, CircleFitter::kMinPoints);
    }
    _status = text.str();
}

void MyCanvas::fitEllipse()
{
    _ellipse = EllipseFitter::fit(_grid.selectedPositions());
    std::ostringstream text;
    if (_ellipse.ok()) {
        text << std::fixed << std::setprecision(3)
             << "Ellipse: center (" << _ellipse.center.x << ", " << _ellipse.center.y << "), semi-axes "
             << _ellipse.semiMajor << " / " << _ellipse.semiMinor << ", angle "
             << _ellipse.angle * 180.0 / geom::kPi << " deg";
    } else {
        text << describeStatus(_ellipse.status, EllipseFitter::kMinPoints);
    }
    _status = text.str();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        const geom::Point2 gridPos = mapper().canvasToGrid(geom::Point2(x, y));
        GridCell cell;
        if (_grid.findNearest(gridPos, config::kPickRadius, cell)) {
            _grid.toggle(cell.col, cell.row);
            // A fitted shape no longer describes the selection once it changed.
            discardFits();
            std::ostringstream text;
            text << _grid.selectedCount() << " point(s) selected.";
            _status = text.str();
        }
    }
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (key) {
    case 'g': case 'G': fitCircle();  break;
    case 'e': case 'E': fitEllipse(); break;
    case 'c': case 'C': clearAll();   break;
    case kKeyEscape:    std::exit(0); break;
    default: break;
    }
    refresh();
}
