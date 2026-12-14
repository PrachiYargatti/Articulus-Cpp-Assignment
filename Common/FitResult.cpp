#include "FitResult.h"
#include <sstream>

std::string describeStatus(FitStatus status, int minPoints)
{
    switch (status) {
    case FitOk:               return "OK";
    case FitNoPoints:         return "No points selected - click some grid points first.";
    case FitTooFewPoints: {
        std::ostringstream message;
        message << "Not enough distinct points: at least " << minPoints << " are needed.";
        return message.str();
    }
    case FitCollinear:        return "Points are collinear - no unique fit exists.";
    case FitNearlyCollinear:  return "Points are almost collinear - fit would be numerically unstable.";
    case FitNotAnEllipse:     return "The best conic through these points is not an ellipse.";
    case FitNumericalFailure: return "Numerical failure - the fit could not be computed.";
    }
    return "Unknown error.";
}
