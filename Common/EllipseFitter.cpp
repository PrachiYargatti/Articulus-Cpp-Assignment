#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>
#include "LinearSolver.h"

namespace {

const double kDuplicateTolerance = 1e-9;
const double kCollinearRatio     = 1e-9;

bool isFinite(double v) { return std::isfinite(v); }

//! Real roots of the monic cubic  t^3 + a t^2 + b t + c = 0 (closed form, then Newton polishing).
//! \return number of real roots written to \p roots (1 or 3).
int solveCubic(double a, double b, double c, double roots[3])
{
    // Depressed cubic  t^3 + p t + q = 0  with  t = x + a/3.
    const double p = b - a * a / 3.0;
    const double q = 2.0 * a * a * a / 27.0 - a * b / 3.0 + c;
    const double disc = (q * q) / 4.0 + (p * p * p) / 27.0;
    int n;
    if (disc > 0.0) {
        // One real root (Cardano).
        const double s = std::sqrt(disc);
        roots[0] = std::cbrt(-q / 2.0 + s) + std::cbrt(-q / 2.0 - s);
        n = 1;
    } else {
        // Three real roots (trigonometric form). p <= 0 here.
        const double m = 2.0 * std::sqrt(std::fmax(-p / 3.0, 0.0));
        double arg = (m > 0.0) ? (3.0 * q) / (p * m) : 0.0;
        arg = std::fmax(-1.0, std::fmin(1.0, arg));
        const double phi = std::acos(arg) / 3.0;
        for (int k = 0; k < 3; ++k) {
            roots[k] = m * std::cos(phi - 2.0 * geom::kPi * k / 3.0);
        }
        n = 3;
    }
    for (int k = 0; k < n; ++k) {
        double x = roots[k] - a / 3.0;
        for (int it = 0; it < 3; ++it) {  // Newton polishing on the original cubic
            const double f  = ((x + a) * x + b) * x + c;
            const double df = (3.0 * x + 2.0 * a) * x + b;
            if (df == 0.0) break;
            x -= f / df;
        }
        roots[k] = x;
    }
    return n;
}

//! cross = u x v
void cross(const double u[3], const double v[3], double out[3])
{
    out[0] = u[1] * v[2] - u[2] * v[1];
    out[1] = u[2] * v[0] - u[0] * v[2];
    out[2] = u[0] * v[1] - u[1] * v[0];
}

double norm3(const double v[3]) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

//! Null vector of (M - lambda I): the cross product of the two rows that are "most independent".
//! Returns false if the matrix has rank < 2 (the eigenvector is then not unique).
bool eigenvectorFor(const Mat3& M, double lambda, double out[3])
{
    double rows[3][3];
    double scale = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            rows[r][c] = M.m[r][c] - (r == c ? lambda : 0.0);
            scale = std::fmax(scale, std::fabs(M.m[r][c]));
        }
    }
    double best[3] = { 0, 0, 0 };
    double bestNorm = 0.0;
    for (int pair = 0; pair < 3; ++pair) {
        double cand[3];
        cross(rows[pair], rows[(pair + 1) % 3], cand);
        const double n = norm3(cand);
        if (n > bestNorm) {
            bestNorm = n;
            best[0] = cand[0]; best[1] = cand[1]; best[2] = cand[2];
        }
    }
    if (!(bestNorm > 1e-14 * scale * scale)) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        out[i] = best[i] / bestNorm;
    }
    return true;
}

}  // namespace

EllipseFit EllipseFitter::fit(const std::vector<geom::Point2>& input)
{
    EllipseFit out;
    if (input.empty()) {
        out.status = FitNoPoints;
        return out;
    }
    const std::vector<geom::Point2> pts = geom::removeDuplicates(input, kDuplicateTolerance);
    if (static_cast<int>(pts.size()) < kMinPoints) {
        out.status = FitTooFewPoints;
        return out;
    }
    const geom::PointSetStats stats = geom::computeStats(pts);
    if (!(stats.maxEigen > 0.0) || stats.minEigen <= kCollinearRatio * stats.maxEigen) {
        out.status = FitCollinear;
        return out;
    }
    const double scale = std::sqrt(stats.cxx + stats.cyy);

    // --- Scatter matrices (in normalised coordinates) -----------------------------------------
    Mat3 S1, S2, S3;
    for (size_t i = 0; i < pts.size(); ++i) {
        const double x = (pts[i].x - stats.mean.x) / scale;
        const double y = (pts[i].y - stats.mean.y) / scale;
        const double d1[3] = { x * x, x * y, y * y };
        const double d2[3] = { x, y, 1.0 };
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                S1.m[r][c] += d1[r] * d1[c];
                S2.m[r][c] += d1[r] * d2[c];
                S3.m[r][c] += d2[r] * d2[c];
            }
        }
    }

    // T = -S3^-1 S2'  (column i of T solves S3 t = -(row i of S2)).
    Mat3 T;
    for (int i = 0; i < 3; ++i) {
        Vec3 rhs(-S2.m[i][0], -S2.m[i][1], -S2.m[i][2]);
        Vec3 col;
        if (!solveLinearSystem(S3, rhs, col)) {
            out.status = FitCollinear;  // S3 singular <=> points lie on a line
            return out;
        }
        for (int k = 0; k < 3; ++k) {
            T.m[k][i] = col.v[k];
        }
    }

    // M = S1 + S2 T, then premultiply by C1^-1 = [0 0 .5; 0 -1 0; .5 0 0].
    Mat3 M;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = S1.m[i][j];
            for (int k = 0; k < 3; ++k) {
                sum += S2.m[i][k] * T.m[k][j];
            }
            M.m[i][j] = sum;
        }
    }
    Mat3 Mp;
    for (int j = 0; j < 3; ++j) {
        Mp.m[0][j] =  0.5 * M.m[2][j];
        Mp.m[1][j] = -M.m[1][j];
        Mp.m[2][j] =  0.5 * M.m[0][j];
    }

    // --- Eigenvalues of Mp: roots of  l^3 - tr l^2 + (sum of principal 2x2 minors) l - det ----
    const double tr = Mp.m[0][0] + Mp.m[1][1] + Mp.m[2][2];
    const double minors = (Mp.m[1][1] * Mp.m[2][2] - Mp.m[1][2] * Mp.m[2][1])
                        + (Mp.m[0][0] * Mp.m[2][2] - Mp.m[0][2] * Mp.m[2][0])
                        + (Mp.m[0][0] * Mp.m[1][1] - Mp.m[0][1] * Mp.m[1][0]);
    const double det = Mp.m[0][0] * (Mp.m[1][1] * Mp.m[2][2] - Mp.m[1][2] * Mp.m[2][1])
                     - Mp.m[0][1] * (Mp.m[1][0] * Mp.m[2][2] - Mp.m[1][2] * Mp.m[2][0])
                     + Mp.m[0][2] * (Mp.m[1][0] * Mp.m[2][1] - Mp.m[1][1] * Mp.m[2][0]);
    double lambdas[3];
    const int nRoots = solveCubic(-tr, minors, -det, lambdas);

    // --- Pick the eigenvector that satisfies the ellipse constraint 4AC - B^2 > 0 --------------
    double a1[3] = { 0, 0, 0 };
    double bestCond = 0.0;
    for (int k = 0; k < nRoots; ++k) {
        double v[3];
        if (!eigenvectorFor(Mp, lambdas[k], v)) {
            continue;
        }
        const double cond = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (cond > bestCond) {
            bestCond = cond;
            a1[0] = v[0]; a1[1] = v[1]; a1[2] = v[2];
        }
    }
    if (!(bestCond > 1e-12)) {
        out.status = FitNotAnEllipse;
        return out;
    }

    // a2 = T a1  ->  conic coefficients (A,B,C,D,E,F) in normalised coordinates.
    double a2[3];
    for (int k = 0; k < 3; ++k) {
        a2[k] = T.m[k][0] * a1[0] + T.m[k][1] * a1[1] + T.m[k][2] * a1[2];
    }
    const double A = a1[0], B = a1[1], C = a1[2], D = a2[0], E = a2[1], F = a2[2];

    // --- Conic -> geometric parameters ---------------------------------------------------------
    // Center: gradient zero  =>  [2A B; B 2C] c = -[D; E].
    const double denom = 4.0 * A * C - B * B;
    const double cx = (B * E - 2.0 * C * D) / denom;
    const double cy = (B * D - 2.0 * A * E) / denom;
    // Value of the conic at its center; the ellipse is  Q(p - c) = -F0  with Q = [A B/2; B/2 C].
    const double F0 = F + 0.5 * (D * cx + E * cy);
    // Eigenvalues l1 >= l2 of Q; the eigenvector of l1 points at angle theta.
    const double halfSum  = 0.5 * (A + C);
    const double halfDiff = 0.5 * (A - C);
    const double radius   = std::sqrt(halfDiff * halfDiff + 0.25 * B * B);
    const double l1 = halfSum + radius;
    const double l2 = halfSum - radius;
    double theta = 0.5 * std::atan2(B, A - C);
    const double r1sq = -F0 / l1;
    const double r2sq = -F0 / l2;
    if (!(r1sq > 0.0) || !(r2sq > 0.0) || !isFinite(r1sq) || !isFinite(r2sq)) {
        out.status = FitNotAnEllipse;
        return out;
    }
    double s1 = std::sqrt(r1sq);  // semi-axis along theta
    double s2 = std::sqrt(r2sq);  // semi-axis along theta + 90 degrees
    if (s1 < s2) {
        std::swap(s1, s2);
        theta += 0.5 * geom::kPi;
    }
    // Normalise the angle to (-pi/2, pi/2].
    while (theta >  0.5 * geom::kPi) theta -= geom::kPi;
    while (theta <= -0.5 * geom::kPi) theta += geom::kPi;

    out.center    = geom::Point2(stats.mean.x + cx * scale, stats.mean.y + cy * scale);
    out.semiMajor = s1 * scale;
    out.semiMinor = s2 * scale;
    out.angle     = theta;
    if (!isFinite(out.center.x) || !isFinite(out.center.y) || !isFinite(out.semiMajor)
        || !isFinite(out.semiMinor) || !isFinite(out.angle) || !(out.semiMinor > 0.0)) {
        out.status = FitNumericalFailure;
        return out;
    }
    out.status = FitOk;
    return out;
}
