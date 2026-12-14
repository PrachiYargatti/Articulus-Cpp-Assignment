#include "LinearSolver.h"
#include <cmath>
#include <utility>

bool solveLinearSystem(const Mat3& A, const Vec3& b, Vec3& x, double relativeTolerance)
{
    // Work on an augmented copy [A | b].
    double a[3][4];
    double scale = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            a[r][c] = A.m[r][c];
            scale = std::fmax(scale, std::fabs(A.m[r][c]));
        }
        a[r][3] = b.v[r];
    }
    if (!(scale > 0.0)) {
        return false;  // zero (or NaN) matrix
    }
    const double pivotLimit = relativeTolerance * scale;

    // Forward elimination.
    for (int col = 0; col < 3; ++col) {
        // Partial pivoting: bring the row with the largest |entry| in this column to the diagonal.
        int best = col;
        for (int r = col + 1; r < 3; ++r) {
            if (std::fabs(a[r][col]) > std::fabs(a[best][col])) {
                best = r;
            }
        }
        if (!(std::fabs(a[best][col]) > pivotLimit)) {
            return false;  // singular (or NaN)
        }
        if (best != col) {
            for (int c = 0; c < 4; ++c) {
                std::swap(a[best][c], a[col][c]);
            }
        }
        for (int r = col + 1; r < 3; ++r) {
            const double factor = a[r][col] / a[col][col];
            for (int c = col; c < 4; ++c) {
                a[r][c] -= factor * a[col][c];
            }
        }
    }

    // Back substitution.
    for (int r = 2; r >= 0; --r) {
        double sum = a[r][3];
        for (int c = r + 1; c < 3; ++c) {
            sum -= a[r][c] * x.v[c];
        }
        x.v[r] = sum / a[r][r];
    }
    return true;
}
