#ifndef LinearSolver_h
#define LinearSolver_h

//! Tiny fixed-size (3 x 3) linear algebra helpers. Both fitting algorithms only ever need 3 x 3
//! systems, so a general matrix library would be overkill (and third-party code is not allowed).

//! A 3-vector.
struct Vec3 {
    double v[3];
    Vec3() { v[0] = v[1] = v[2] = 0.0; }
    Vec3(double a, double b, double c) { v[0] = a; v[1] = b; v[2] = c; }
};

//! A row-major 3 x 3 matrix, m[row][column].
struct Mat3 {
    double m[3][3];
    Mat3()
    {
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                m[r][c] = 0.0;
    }
};

//! Solve A x = b with Gaussian elimination and partial (row) pivoting.
//! \return false if A is numerically singular, i.e. a pivot is smaller than
//!         \p relativeTolerance times the largest absolute entry of A. \p x is then unspecified.
bool solveLinearSystem(const Mat3& A, const Vec3& b, Vec3& x, double relativeTolerance = 1e-12);

#endif  // LinearSolver_h
