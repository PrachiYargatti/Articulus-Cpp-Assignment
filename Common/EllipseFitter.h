#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>
#include "FitResult.h"
#include "GeometryUtils.h"

//! Extra credit: best-fit ellipse through a set of points (pure math, no drawing).
//!
//! Algorithm: the *direct least-squares* ellipse fit of Fitzgibbon, Pilu and Fisher (1999) in the
//! numerically stable formulation of Halir and Flusser (1998).
//!
//! A general conic is  A x^2 + B xy + C y^2 + D x + E y + F = 0. Minimising the algebraic error
//! subject to the constraint 4AC - B^2 = 1 guarantees the answer is an ellipse (never a
//! hyperbola or parabola). With D1 = [x^2, xy, y^2] and D2 = [x, y, 1] per point, and the scatter
//! matrices S1 = D1'D1, S2 = D1'D2, S3 = D2'D2, the problem reduces to the 3 x 3 eigenproblem
//!
//!     C1^-1 (S1 - S2 S3^-1 S2') a1 = lambda a1,      C1 = [0 0 2; 0 -1 0; 2 0 0]
//!
//! of which exactly one eigenvector satisfies 4 a1[0] a1[2] - a1[1]^2 > 0. Then
//! (D, E, F) = -S3^-1 S2' a1. The eigenvalues are the roots of the characteristic cubic (solved
//! in closed form, then polished with Newton steps); each eigenvector is the null vector of
//! (M - lambda I), obtained as a cross product of two of its rows.
//! Finally the conic is converted to center, semi-axes and rotation angle.
//!
//! As in CircleFitter the data are centered and scaled first for numerical stability.
class EllipseFitter
{
public:
    //! A conic has 5 degrees of freedom, so 5 distinct points are the minimum.
    static const int kMinPoints = 5;

    //! Fit an ellipse to \p points (any order, duplicates allowed).
    static EllipseFit fit(const std::vector<geom::Point2>& points);
};

#endif  // EllipseFitter_h
