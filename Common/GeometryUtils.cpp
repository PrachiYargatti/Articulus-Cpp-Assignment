#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>

namespace geom {

namespace {
bool lessXY(const Point2& a, const Point2& b)
{
    return (a.x < b.x) || (a.x == b.x && a.y < b.y);
}
}  // namespace

double distance(const Point2& a, const Point2& b)
{
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

int roundToInt(double value)
{
    return static_cast<int>(std::floor(value + 0.5));
}

std::vector<Point2> removeDuplicates(const std::vector<Point2>& points, double tolerance)
{
    std::vector<Point2> sorted(points);
    std::sort(sorted.begin(), sorted.end(), lessXY);
    std::vector<Point2> unique;
    unique.reserve(sorted.size());
    for (size_t i = 0; i < sorted.size(); ++i) {
        const Point2& p = sorted[i];
        const bool isDuplicate = !unique.empty()
            && std::fabs(p.x - unique.back().x) <= tolerance
            && std::fabs(p.y - unique.back().y) <= tolerance;
        if (!isDuplicate) {
            unique.push_back(p);
        }
    }
    return unique;
}

PointSetStats computeStats(const std::vector<Point2>& points)
{
    PointSetStats s;
    const double n = static_cast<double>(points.size());
    double minX = points[0].x, maxX = points[0].x;
    double minY = points[0].y, maxY = points[0].y;
    double sumX = 0.0, sumY = 0.0;
    for (size_t i = 0; i < points.size(); ++i) {
        sumX += points[i].x;
        sumY += points[i].y;
        minX = std::min(minX, points[i].x);
        maxX = std::max(maxX, points[i].x);
        minY = std::min(minY, points[i].y);
        maxY = std::max(maxY, points[i].y);
    }
    s.mean = Point2(sumX / n, sumY / n);
    for (size_t i = 0; i < points.size(); ++i) {
        const double dx = points[i].x - s.mean.x;
        const double dy = points[i].y - s.mean.y;
        s.cxx += dx * dx;
        s.cxy += dx * dy;
        s.cyy += dy * dy;
    }
    s.cxx /= n;
    s.cxy /= n;
    s.cyy /= n;
    // Eigenvalues of the symmetric 2x2 covariance matrix. The smaller one is computed as
    // det / maxEigen, which avoids the catastrophic cancellation of (mean - radius) when the
    // points are (almost) collinear.
    const double halfTrace = 0.5 * (s.cxx + s.cyy);
    const double halfDiff  = 0.5 * (s.cxx - s.cyy);
    s.maxEigen = halfTrace + std::sqrt(halfDiff * halfDiff + s.cxy * s.cxy);
    const double det = s.cxx * s.cyy - s.cxy * s.cxy;
    s.minEigen = (s.maxEigen > 0.0) ? std::max(0.0, det / s.maxEigen) : 0.0;
    s.extent = std::sqrt((maxX - minX) * (maxX - minX) + (maxY - minY) * (maxY - minY));
    return s;
}

}  // namespace geom
