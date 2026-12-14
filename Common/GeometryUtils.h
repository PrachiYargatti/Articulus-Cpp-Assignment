#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cstddef>
#include <vector>

//! Small geometry helpers shared by the rasterizer and the fitting modules.
//! Nothing in this file knows about OpenGL or the canvas.
namespace geom {

const double kPi = 3.14159265358979323846;

//! A point in the plane (double precision on purpose: geometry is never rounded to pixels).
struct Point2 {
    double x;
    double y;
    Point2() : x(0.0), y(0.0) {}
    Point2(double px, double py) : x(px), y(py) {}
};

//! Euclidean distance between two points.
double distance(const Point2& a, const Point2& b);

//! Round to the nearest integer (halves round up). Used when snapping a value to a grid index.
int roundToInt(double value);

//! Return the input without duplicates (points closer than \p tolerance in both coordinates are
//! considered identical). O(n log n). The output order is sorted by x, then y.
std::vector<Point2> removeDuplicates(const std::vector<Point2>& points, double tolerance);

//! Second-order statistics of a point cloud, used to normalise the data and to detect collinearity.
struct PointSetStats {
    Point2 mean;       //!< Centroid.
    double cxx;        //!< Mean of (x - mean.x)^2.
    double cxy;        //!< Mean of (x - mean.x)(y - mean.y).
    double cyy;        //!< Mean of (y - mean.y)^2.
    double maxEigen;   //!< Larger eigenvalue of the covariance matrix.
    double minEigen;   //!< Smaller eigenvalue (0 means all points lie on a line).
    double extent;     //!< Diagonal length of the axis aligned bounding box.
    PointSetStats() : cxx(0), cxy(0), cyy(0), maxEigen(0), minEigen(0), extent(0) {}
};

//! Compute the statistics above in one pass over the points. \p points must not be empty.
PointSetStats computeStats(const std::vector<Point2>& points);

}  // namespace geom

#endif  // GeometryUtils_h
