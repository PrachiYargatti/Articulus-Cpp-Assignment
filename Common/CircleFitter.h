#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>
#include "FitResult.h"
#include "GeometryUtils.h"

//! Problem 2: best-fit circle through a set of points (pure math, no drawing).
//!
//! Two stages:
//!  1. Algebraic least squares (Kasa). Writing the circle as x^2 + y^2 + A x + B y + C = 0 makes
//!     the problem *linear* in (A, B, C). Minimising sum (x^2 + y^2 + A x + B y + C)^2 gives a
//!     3 x 3 normal-equation system, solved by Gaussian elimination with partial pivoting. Then
//!     center = (-A/2, -B/2) and r = sqrt(A^2/4 + B^2/4 - C).
//!  2. Geometric refinement (Levenberg-Marquardt / damped Gauss-Newton). The algebraic fit
//!     minimises an unnatural error and is biased towards small circles when the points only cover
//!     an arc. A few iterations that minimise the true sum of squared *distances*
//!     (|P - center| - r)^2 remove that bias. It is initialised by stage 1, so it converges fast.
//!
//! Numerical robustness: points are translated to their centroid and scaled to unit RMS radius
//! before the system is built, so the matrix entries are O(1) regardless of where on the grid the
//! points are.
class CircleFitter
{
public:
    //! Minimum number of distinct points needed.
    static const int kMinPoints = 3;

    //! Fit a circle to \p points (any order, duplicates allowed).
    //! \param refine  Run stage 2 as well. With false only the algebraic fit is returned.
    //! \return fit.status == FitOk and valid center/radius, or a status explaining the failure.
    static CircleFit fit(const std::vector<geom::Point2>& points, bool refine = true);
};

#endif  // CircleFitter_h
