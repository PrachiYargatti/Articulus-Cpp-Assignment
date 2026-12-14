#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <cstddef>
#include <vector>
#include "GeometryUtils.h"
#include "GridModel.h"

//! Result of rasterizing a circle onto the grid.
struct RasterResult {
    std::vector<GridCell> cells;  //!< Grid points that best represent the circle (no duplicates).
    double innerRadius;           //!< Smallest distance from the circle center to a chosen point.
    double outerRadius;           //!< Largest distance from the circle center to a chosen point.
    RasterResult() : innerRadius(0.0), outerRadius(0.0) {}
    //! False if no grid point represents the circle (radius zero, or circle outside the grid).
    bool valid() const { return !cells.empty(); }
};

//! Problem 1: find the grid points that best represent a user-drawn circle.
//!
//! All quantities are in *grid space* (see CoordinateMapper); the circle center is a free
//! floating-point position and is never snapped to the lattice.
//!
//! Definition of "nearest to the circle": a lattice point is chosen if it is the closest lattice
//! point to the circle *along a grid line*. For every column x the circle crosses the vertical line
//! at (up to) two heights y = cy +- sqrt(r^2 - (x-cx)^2); the row nearest to each crossing is
//! chosen. The same is done for every row (nearest column to each horizontal crossing). The union
//! is a closed, gap-free ring of points - like a Bresenham circle, but for a circle with arbitrary
//! real center and radius.
//!
//! Guarantee: every chosen point is within 0.5 grid spacings of the circle radially
//! (|distance to center - r| <= 0.5), because it is at most 0.5 from a point of the circle.
//!
//! Complexity: O(columns + rows) - no need to examine all 400 points.
class CircleRasterizer
{
public:
    //! \param columns,rows   Grid size.
    //! \param center         Circle center in grid space (may lie outside the grid).
    //! \param radius         Circle radius in grid spacings; values <= 0 give an empty result.
    //! \return the chosen points plus the inner/outer radii (min / max distance of chosen points
    //!         from the center). The radii are only meaningful if the result is valid().
    static RasterResult rasterize(int columns, int rows, const geom::Point2& center, double radius);
};

#endif  // CircleRasterizer_h
