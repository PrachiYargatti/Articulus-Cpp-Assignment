#include "CircleFitter.h"
#include <cmath>
#include "LinearSolver.h"

namespace {

//! Points closer than this (grid units) are the same point.
const double kDuplicateTolerance = 1e-9;
//! Smallest/largest covariance eigenvalue ratio below which the points count as exactly collinear.
const double kCollinearRatio = 1e-9;
//! A fitted radius larger than this many times the extent of the data is considered garbage.
const double kMaxRadiusToExtent = 1e4;
//! Levenberg-Marquardt controls.
const int    kMaxRefineIterations = 50;
const int    kMaxDampingRetries   = 12;
const double kStepTolerance       = 1e-13;

bool isFinite(double v) { return std::isfinite(v); }

//! Sum over points of (distance to (a,b) - r)^2.
double sumSquaredResiduals(const std::vector<geom::Point2>& pts, double a, double b, double r)
{
    double sum = 0.0;
    for (size_t i = 0; i < pts.size(); ++i) {
        const double e = std::sqrt((pts[i].x - a) * (pts[i].x - a) + (pts[i].y - b) * (pts[i].y - b)) - r;
        sum += e * e;
    }
    return sum;
}

//! Minimise the geometric error sum (|P_i - (a,b)| - r)^2 starting from (a, b, r).
//! Levenberg-Marquardt: solve (J^T J + mu * diag) delta = -J^T e, accept the step only if the
//! error decreases, otherwise increase the damping mu. The input values are left unchanged if no
//! improving step exists.
void refineGeometric(const std::vector<geom::Point2>& pts, double& a, double& b, double& r)
{
    double mu = 1e-3;
    double cost = sumSquaredResiduals(pts, a, b, r);
    for (int iter = 0; iter < kMaxRefineIterations; ++iter) {
        Mat3 JtJ;
        Vec3 g;  // J^T e
        for (size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - a;
            const double dy = pts[i].y - b;
            const double d = std::sqrt(dx * dx + dy * dy);
            if (d < 1e-12) {
                continue;  // the gradient of the distance is undefined at the center itself
            }
            const double j[3] = { -dx / d, -dy / d, -1.0 };  // d(residual)/d(a, b, r)
            const double e = d - r;
            for (int p = 0; p < 3; ++p) {
                g.v[p] += j[p] * e;
                for (int q = 0; q < 3; ++q) {
                    JtJ.m[p][q] += j[p] * j[q];
                }
            }
        }

        bool improved = false;
        double stepSize = 0.0;
        for (int retry = 0; retry < kMaxDampingRetries; ++retry) {
            Mat3 damped = JtJ;
            for (int p = 0; p < 3; ++p) {
                damped.m[p][p] += mu * (1.0 + JtJ.m[p][p]);
            }
            Vec3 rhs(-g.v[0], -g.v[1], -g.v[2]);
            Vec3 delta;
            if (solveLinearSystem(damped, rhs, delta)) {
                const double na = a + delta.v[0];
                const double nb = b + delta.v[1];
                const double nr = r + delta.v[2];
                if (isFinite(na) && isFinite(nb) && isFinite(nr) && nr > 0.0) {
                    const double newCost = sumSquaredResiduals(pts, na, nb, nr);
                    if (newCost < cost) {
                        a = na; b = nb; r = nr;
                        cost = newCost;
                        mu = std::fmax(mu * 0.1, 1e-12);
                        stepSize = std::fmax(std::fabs(delta.v[0]), std::fmax(std::fabs(delta.v[1]), std::fabs(delta.v[2])));
                        improved = true;
                        break;
                    }
                }
            }
            mu *= 10.0;
        }
        if (!improved || stepSize < kStepTolerance) {
            break;
        }
    }
}

}  // namespace

CircleFit CircleFitter::fit(const std::vector<geom::Point2>& input, bool refine)
{
    CircleFit out;
    if (input.empty()) {
        out.status = FitNoPoints;
        return out;
    }

    // Repeated points carry no extra information and would only bias the fit: drop them.
    const std::vector<geom::Point2> pts = geom::removeDuplicates(input, kDuplicateTolerance);
    if (static_cast<int>(pts.size()) < kMinPoints) {
        out.status = FitTooFewPoints;
        return out;
    }

    // Collinearity test: the covariance matrix of collinear points is singular.
    const geom::PointSetStats stats = geom::computeStats(pts);
    if (!(stats.maxEigen > 0.0) || stats.minEigen <= kCollinearRatio * stats.maxEigen) {
        out.status = FitCollinear;
        return out;
    }

    // Normalise: centroid -> origin, RMS distance from centroid -> 1.
    const double scale = std::sqrt(stats.cxx + stats.cyy);
    std::vector<geom::Point2> norm(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        norm[i] = geom::Point2((pts[i].x - stats.mean.x) / scale, (pts[i].y - stats.mean.y) / scale);
    }

    // Stage 1: algebraic least squares. Minimise sum (z + A u + B v + C)^2 with z = u^2 + v^2.
    // Normal equations  [ Suu Suv Su ] [A]     [ Suz ]
    //                   [ Suv Svv Sv ] [B] = - [ Svz ]
    //                   [ Su  Sv  n  ] [C]     [ Sz  ]
    Mat3 N;
    Vec3 rhs;
    for (size_t i = 0; i < norm.size(); ++i) {
        const double u = norm[i].x;
        const double v = norm[i].y;
        const double z = u * u + v * v;
        N.m[0][0] += u * u;  N.m[0][1] += u * v;  N.m[0][2] += u;
        N.m[1][1] += v * v;  N.m[1][2] += v;
        rhs.v[0] -= u * z;   rhs.v[1] -= v * z;   rhs.v[2] -= z;
    }
    N.m[1][0] = N.m[0][1];
    N.m[2][0] = N.m[0][2];
    N.m[2][1] = N.m[1][2];
    N.m[2][2] = static_cast<double>(norm.size());

    Vec3 abc;
    if (!solveLinearSystem(N, rhs, abc)) {
        out.status = FitCollinear;  // singular system <=> degenerate (collinear) configuration
        return out;
    }
    double a = -0.5 * abc.v[0];
    double b = -0.5 * abc.v[1];
    const double r2 = a * a + b * b - abc.v[2];
    if (!isFinite(a) || !isFinite(b) || !isFinite(r2) || !(r2 > 0.0)) {
        out.status = FitNumericalFailure;
        return out;
    }
    double r = std::sqrt(r2);

    // Stage 2: remove the bias of the algebraic fit.
    if (refine) {
        refineGeometric(norm, a, b, r);
    }

    // Back to the original coordinates.
    out.center = geom::Point2(stats.mean.x + a * scale, stats.mean.y + b * scale);
    out.radius = r * scale;
    if (!isFinite(out.center.x) || !isFinite(out.center.y) || !isFinite(out.radius) || !(out.radius > 0.0)) {
        out.status = FitNumericalFailure;
        return out;
    }
    if (out.radius > kMaxRadiusToExtent * stats.extent) {
        out.status = FitNearlyCollinear;
        return out;
    }
    out.rmsError = std::sqrt(sumSquaredResiduals(pts, out.center.x, out.center.y, out.radius)
                             / static_cast<double>(pts.size()));
    out.status = FitOk;
    return out;
}
