#include "MyCanvas.h"
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include "AppConfig.h"

namespace {
const unsigned char kKeyEscape = 27;
}

MyCanvas::MyCanvas()
: _phase(PhaseIdle)
, _dragRadius(0.0)
, _circleRadius(0.0)
{
    _status = "Press the left mouse button to set the center, drag to set the radius, release to rasterize.";
}

MyCanvas::~MyCanvas()
{
}

CoordinateMapper MyCanvas::mapper() const
{
    return CoordinateMapper(_width, _height, config::kGridColumns, config::kGridRows, config::kGridMarginFraction);
}

// ---------------------------------------------------------------------------------------------
// Rendering. Fixed order so nothing is lost on a refresh: grid, preview / result circles, text.
// ---------------------------------------------------------------------------------------------

void MyCanvas::display()
{
    clear();
    drawGrid();
    switch (_phase) {
    case PhaseDragging: drawPreview(); break;
    case PhaseDone:     drawResult();  break;
    default: break;
    }
    drawStatus();
    swapBuffers();
}

void MyCanvas::drawGrid()
{
    const CoordinateMapper map = mapper();
    // Two passes so that blue (selected) points are always drawn on top of gray ones.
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

void MyCanvas::drawPreview()
{
    // Thin blue rubber-band circle while the mouse is being dragged.
    setLineWidth(config::kLineWidthThin);
    drawCircleExact(_dragCenter.x, _dragCenter.y, _dragRadius, config::kBlue.r, config::kBlue.g, config::kBlue.b);
    resetLineWidth();
}

void MyCanvas::drawResult()
{
    const CoordinateMapper map = mapper();
    const geom::Point2 center = map.gridToCanvas(_circleCenter);
    const double s = map.spacing();

    // Inner and outer circles of the chosen points: thin red.
    if (_raster.valid()) {
        setLineWidth(config::kLineWidthThin);
        drawCircleExact(center.x, center.y, _raster.innerRadius * s, config::kRed.r, config::kRed.g, config::kRed.b);
        drawCircleExact(center.x, center.y, _raster.outerRadius * s, config::kRed.r, config::kRed.g, config::kRed.b);
    }
    // The user's original circle: thick blue.
    setLineWidth(config::kLineWidthThick);
    drawCircleExact(center.x, center.y, _circleRadius * s, config::kBlue.r, config::kBlue.g, config::kBlue.b);
    resetLineWidth();
}

void MyCanvas::drawStatus()
{
    drawText(10, static_cast<int>(_height) - 12, _status, config::kText.r, config::kText.g, config::kText.b);
}

// ---------------------------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------------------------

void MyCanvas::beginCircle(int x, int y)
{
    // New gesture: forget everything from the previous circle and restore the grid to gray.
    _grid.clearSelection();
    _raster = RasterResult();
    _circleRadius = 0.0;
    // The exact mouse position becomes the center - it is deliberately NOT snapped to a grid point.
    _dragCenter = geom::Point2(x, y);
    _dragRadius = 0.0;
    _phase = PhaseDragging;
    _status = "Drag to set the radius...";
}

void MyCanvas::updateRadius(int x, int y)
{
    // Euclidean distance from the stored center; kept as a double until it is drawn.
    _dragRadius = geom::distance(_dragCenter, geom::Point2(x, y));
}

void MyCanvas::finishCircle(int x, int y)
{
    updateRadius(x, y);
    _phase = PhaseDone;

    // Move from pixel space into grid space, then do all geometry there.
    const CoordinateMapper map = mapper();
    _circleCenter = map.canvasToGrid(_dragCenter);
    _circleRadius = _dragRadius / map.spacing();
    _raster = CircleRasterizer::rasterize(_grid.columns(), _grid.rows(), _circleCenter, _circleRadius);

    for (size_t i = 0; i < _raster.cells.size(); ++i) {
        _grid.setSelected(_raster.cells[i].col, _raster.cells[i].row, true);
    }

    std::ostringstream text;
    if (_raster.valid()) {
        text << std::fixed << std::setprecision(2)
             << "Radius " << _circleRadius << " | " << _raster.cells.size() << " points highlighted"
             << " | inner r = " << _raster.innerRadius << ", outer r = " << _raster.outerRadius
             << " (grid units)";
    } else if (_circleRadius <= 0.0) {
        text << "Radius is zero - drag away from the center to draw a circle.";
    } else {
        text << "The circle does not pass through the grid - no points highlighted.";
    }
    _status = text.str();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            beginCircle(x, y);
        } else if (state == GLUT_UP && _phase == PhaseDragging) {
            finishCircle(x, y);
        }
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (_phase == PhaseDragging) {
        updateRadius(x, y);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    if (key == kKeyEscape) {
        std::exit(0);
    }
    refresh();
}
