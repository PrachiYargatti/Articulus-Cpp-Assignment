#ifndef AppConfig_h
#define AppConfig_h

//! Central place for every tunable constant used by both programs, so that no magic numbers are
//! scattered through the code base.
namespace config {

//! Simple 8-bit RGB triple used for all drawing colors.
struct Rgb {
    unsigned char r, g, b;
    Rgb(unsigned char red, unsigned char green, unsigned char blue) : r(red), g(green), b(blue) {}
};

// ---- Grid layout ------------------------------------------------------------------------------
const int    kGridColumns        = 20;    //!< Number of grid points horizontally.
const int    kGridRows           = 20;    //!< Number of grid points vertically.
const double kGridMarginFraction = 0.10;  //!< Empty border around the grid, as a fraction of the window.
//! A click selects a grid point only if it lies within this distance of it, measured in grid
//! spacings (0.5 would be "nearest point always wins", 0.4 leaves a dead zone between points).
const double kPickRadius         = 0.40;

// ---- Window -----------------------------------------------------------------------------------
const int kWindowWidth  = 600;
const int kWindowHeight = 600;

// ---- Colors -----------------------------------------------------------------------------------
const Rgb kGray (127, 127, 127);   //!< Unselected grid point.
const Rgb kBlue (  0,   0, 255);   //!< Selected grid point / user circle.
const Rgb kRed  (220,   0,   0);   //!< Inner / outer circles, fitted circle.
const Rgb kGreen(  0, 150,   0);   //!< Fitted ellipse.
const Rgb kText ( 60,  60,  60);   //!< Status text.

// ---- Pen sizes (pixels) -----------------------------------------------------------------------
const float kPointSizeUnselected = 10.0f;
const float kPointSizeSelected   = 12.0f;
const float kLineWidthThin       = 1.3f;
const float kLineWidthThick      = 4.0f;

}  // namespace config

#endif  // AppConfig_h
