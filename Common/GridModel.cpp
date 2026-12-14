#include "GridModel.h"
#include <cstddef>

GridModel::GridModel()
{
    _points.reserve(config::kGridColumns * config::kGridRows);
    for (int row = 0; row < config::kGridRows; ++row) {
        for (int col = 0; col < config::kGridColumns; ++col) {
            Point p;
            p.col = col;
            p.row = row;
            p.selected = false;
            _points.push_back(p);
        }
    }
}

bool GridModel::contains(int col, int row)
{
    return col >= 0 && col < config::kGridColumns && row >= 0 && row < config::kGridRows;
}

bool GridModel::isSelected(int col, int row) const
{
    return contains(col, row) && _points[indexOf(col, row)].selected;
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (contains(col, row)) {
        _points[indexOf(col, row)].selected = selected;
    }
}

bool GridModel::toggle(int col, int row)
{
    if (!contains(col, row)) {
        return false;
    }
    Point& p = _points[indexOf(col, row)];
    p.selected = !p.selected;
    return p.selected;
}

void GridModel::clearSelection()
{
    for (size_t i = 0; i < _points.size(); ++i) {
        _points[i].selected = false;
    }
}

int GridModel::selectedCount() const
{
    int n = 0;
    for (size_t i = 0; i < _points.size(); ++i) {
        if (_points[i].selected) {
            ++n;
        }
    }
    return n;
}

std::vector<geom::Point2> GridModel::selectedPositions() const
{
    std::vector<geom::Point2> result;
    for (size_t i = 0; i < _points.size(); ++i) {
        if (_points[i].selected) {
            result.push_back(geom::Point2(_points[i].col, _points[i].row));
        }
    }
    return result;
}

bool GridModel::findNearest(const geom::Point2& gridPos, double maxDistance, GridCell& cell) const
{
    const int col = geom::roundToInt(gridPos.x);
    const int row = geom::roundToInt(gridPos.y);
    if (!contains(col, row)) {
        return false;
    }
    if (geom::distance(gridPos, geom::Point2(col, row)) > maxDistance) {
        return false;
    }
    cell = GridCell(col, row);
    return true;
}
