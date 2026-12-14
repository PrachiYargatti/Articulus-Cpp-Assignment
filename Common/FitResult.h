#ifndef FitResult_h
#define FitResult_h

#include <string>
#include "GeometryUtils.h"

//! Outcome of a circle / ellipse fit. Fitting never throws or crashes on bad input; it reports
//! one of these codes instead so the UI can show a meaningful message.
enum FitStatus {
    FitOk = 0,
    FitNoPoints,        //!< Nothing selected.
    FitTooFewPoints,    //!< Fewer distinct points than the model needs (3 circle, 5 ellipse).
    FitCollinear,       //!< All points lie on a line; no circle/ellipse exists.
    FitNearlyCollinear, //!< Result would be a numerically meaningless, gigantic circle.
    FitNotAnEllipse,    //!< The best conic through the points is not a real ellipse.
    FitNumericalFailure //!< Singular system, NaN or Inf encountered.
};

//! Human readable description of a status (used in the on-screen message).
std::string describeStatus(FitStatus status, int minPoints);

//! Best-fit circle.
struct CircleFit {
    FitStatus    status;
    geom::Point2 center;
    double       radius;
    double       rmsError;  //!< Root-mean-square of (distance to center - radius) over the points.
    CircleFit() : status(FitNoPoints), radius(0.0), rmsError(0.0) {}
    bool ok() const { return status == FitOk; }
};

//! Best-fit ellipse (possibly rotated).
struct EllipseFit {
    FitStatus    status;
    geom::Point2 center;
    double       semiMajor;   //!< Length of the longer semi-axis.
    double       semiMinor;   //!< Length of the shorter semi-axis.
    double       angle;       //!< Rotation of the major axis from the +x axis, radians, in grid
                              //!< space (y points down, so positive angles turn clockwise on screen).
    EllipseFit() : status(FitNoPoints), semiMajor(0.0), semiMinor(0.0), angle(0.0) {}
    bool ok() const { return status == FitOk; }
};

#endif  // FitResult_h
