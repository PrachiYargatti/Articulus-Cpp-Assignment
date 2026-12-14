#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {

//! Radii below this (in grid spacings) are treated as "no circle" - avoids dividing hairs about
//! a click that did not move.
const double kMinRadius = 1e-6;

}  // namespace

RasterResult CircleRasterizer::rasterize(int columns, int rows, const geom::Point2& center, double radius)
{
    RasterResult result;
    if (!(radius > kMinRadius) || columns <= 0 || rows <= 0) {
        return result;
    }

    // Marks which cells were already chosen so that the two sweeps below do not create duplicates.
    std::vector<char> chosen(static_cast<size_t>(columns) * rows, 0);
    const double r2 = radius * radius;

    // Sweep 1: vertical grid lines x = col. Pick the row nearest to each of the two crossings.
    for (int col = 0; col < columns; ++col) {
        const double dx = col - center.x;
        const double h2 = r2 - dx * dx;
        if (h2 < 0.0) {
            continue;  // this grid line does not touch the circle
        }
        const double h = std::sqrt(h2);
        const int rowTop    = geom::roundToInt(center.y - h);
        const int rowBottom = geom::roundToInt(center.y + h);
        if (rowTop >= 0 && rowTop < rows) {
            chosen[static_cast<size_t>(rowTop) * columns + col] = 1;
        }
        if (rowBottom >= 0 && rowBottom < rows) {
            chosen[static_cast<size_t>(rowBottom) * columns + col] = 1;
        }
    }

    // Sweep 2: horizontal grid lines y = row. Pick the column nearest to each crossing.
    // (Needed where the circle is steep, otherwise sweep 1 leaves gaps there.)
    for (int row = 0; row < rows; ++row) {
        const double dy = row - center.y;
        const double w2 = r2 - dy * dy;
        if (w2 < 0.0) {
            continue;
        }
        const double w = std::sqrt(w2);
        const int colLeft  = geom::roundToInt(center.x - w);
        const int colRight = geom::roundToInt(center.x + w);
        if (colLeft >= 0 && colLeft < columns) {
            chosen[static_cast<size_t>(row) * columns + colLeft] = 1;
        }
        if (colRight >= 0 && colRight < columns) {
            chosen[static_cast<size_t>(row) * columns + colRight] = 1;
        }
    }

    // Collect the chosen cells and the radial extent of the selection.
    double minDist = 0.0;
    double maxDist = 0.0;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (!chosen[static_cast<size_t>(row) * columns + col]) {
                continue;
            }
            const double d = geom::distance(geom::Point2(col, row), center);
            if (result.cells.empty()) {
                minDist = maxDist = d;
            } else {
                minDist = std::min(minDist, d);
                maxDist = std::max(maxDist, d);
            }
            result.cells.push_back(GridCell(col, row));
        }
    }
    result.innerRadius = minDist;
    result.outerRadius = maxDist;
    return result;
}
