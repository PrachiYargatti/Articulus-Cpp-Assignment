#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include <algorithm>
#include "GeometryUtils.h"

//! Converts between the two coordinate spaces of the application:
//!
//!  * grid space   - continuous (col, row) coordinates; lattice points sit at integers 0..N-1,
//!                   neighbouring points are 1.0 apart; row 0 is the top row.
//!  * canvas space - window pixels; origin top-left, X right, Y down (same as Canvas).
//!
//! The mapping is a uniform scale plus a translation that keeps the grid centered in the window
//! with a margin around it. It is rebuilt from the current window size whenever it is needed, so
//! all results stored in grid space survive a window resize.
class CoordinateMapper
{
public:
    //! \param canvasWidth,canvasHeight  Current window size in pixels.
    //! \param columns,rows              Number of lattice points per direction (>= 2).
    //! \param marginFraction            Border kept free around the grid (fraction of the window).
    CoordinateMapper(double canvasWidth, double canvasHeight, int columns, int rows, double marginFraction)
    {
        const double usableW = canvasWidth  * (1.0 - 2.0 * marginFraction);
        const double usableH = canvasHeight * (1.0 - 2.0 * marginFraction);
        _spacing = std::min(usableW / (columns - 1), usableH / (rows - 1));
        _originX = 0.5 * (canvasWidth  - _spacing * (columns - 1));
        _originY = 0.5 * (canvasHeight - _spacing * (rows - 1));
    }

    //! Pixel distance between two neighbouring grid points.
    double spacing() const { return _spacing; }

    geom::Point2 gridToCanvas(const geom::Point2& g) const
    {
        return geom::Point2(_originX + g.x * _spacing, _originY + g.y * _spacing);
    }

    geom::Point2 canvasToGrid(const geom::Point2& c) const
    {
        return geom::Point2((c.x - _originX) / _spacing, (c.y - _originY) / _spacing);
    }

private:
    double _spacing;
    double _originX;
    double _originY;
};

#endif  // CoordinateMapper_h
