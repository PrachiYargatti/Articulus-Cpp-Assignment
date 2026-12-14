#ifndef GridModel_h
#define GridModel_h

#include <cstddef>
#include <vector>
#include "AppConfig.h"
#include "GeometryUtils.h"

//! Logical (column, row) address of a grid point. Column 0 / row 0 is the upper left point.
struct GridCell {
    int col;
    int row;
    GridCell() : col(0), row(0) {}
    GridCell(int c, int r) : col(c), row(r) {}
};

//! The 20 x 20 lattice of points and their selection state.
//!
//! The model lives purely in *grid space*: a point is identified by integer (col, row) indices and
//! neighbouring points are exactly 1.0 apart. It knows nothing about pixels; the translation to
//! canvas pixels is the job of CoordinateMapper. This keeps all geometry independent of the
//! window size.
class GridModel
{
public:
    //! One lattice point: its logical position and whether it is highlighted (blue) or not (gray).
    struct Point {
        int  col;
        int  row;
        bool selected;
    };

    //! Create the grid with every point unselected.
    GridModel();

    int columns() const { return config::kGridColumns; }
    int rows()    const { return config::kGridRows; }
    int count()   const { return static_cast<int>(_points.size()); }

    //! True if (col, row) addresses a point of the grid.
    static bool contains(int col, int row);

    //! Access a point by index (0 .. count()-1, row-major).
    const Point& at(int index) const { return _points[index]; }

    bool isSelected(int col, int row) const;
    void setSelected(int col, int row, bool selected);
    //! Flip the selection state of (col, row); returns the new state.
    bool toggle(int col, int row);
    //! Return every point to the unselected (gray) state.
    void clearSelection();
    //! Number of selected points.
    int selectedCount() const;
    //! Grid-space positions (x = col, y = row) of all selected points.
    std::vector<geom::Point2> selectedPositions() const;

    //! Find the grid point nearest to \p gridPos (grid-space coordinates).
    //! Because the lattice is regular the nearest point is found in O(1) by rounding, instead of
    //! scanning all 400 points. The point is only reported if it lies within \p maxDistance
    //! (in grid spacings) so that clicks in the gaps between points select nothing.
    //! \return true and fill \p cell if such a point exists.
    bool findNearest(const geom::Point2& gridPos, double maxDistance, GridCell& cell) const;

private:
    static int indexOf(int col, int row) { return row * config::kGridColumns + col; }

    std::vector<Point> _points;
};

#endif  // GridModel_h
