// Headless GUI-flow test for Problem 2 (+ extra credit): drives the real MyCanvas.
#include "stub_glut.h"
#include "headless_common.h"
#include "MyCanvas.h"

static void clickPoint(int col, int row) { mouseDown(px(col), px(row)); mouseUp(px(col), px(row)); }

int main()
{
    MyCanvas* c = new MyCanvas();
    c->create(600, 600, "test");
    frame();
    CHECK(countAllPoints() == 400 && countPoints(127, 127, 127) == 400, "startup: 400 gray points");
    CHECK(countLoops() == 0, "startup: no circle");

    clickPoint(5, 5); frame();
    CHECK(countPoints(0, 0, 255) == 1 && countPoints(127, 127, 127) == 399, "click selects a point (blue)");
    clickPoint(5, 5); frame();
    CHECK(countPoints(0, 0, 255) == 0 && countPoints(127, 127, 127) == 400, "clicking the same point again deselects it (gray)");
    mouseDown(px(5) + 12, px(5) + 12); mouseUp(px(5) + 12, px(5) + 12); frame();
    CHECK(countPoints(0, 0, 255) == 0, "click in the gap between four points selects nothing");
    mouseDown(10, 10); mouseUp(10, 10); mouseDown(590, 300); mouseUp(590, 300); frame();
    CHECK(countPoints(0, 0, 255) == 0, "click in the margin outside the grid selects nothing");
    mouseDown(px(7) + 3, px(8) - 3); mouseUp(px(7) + 3, px(8) - 3); frame();
    CHECK(countPoints(0, 0, 255) == 1, "click a few pixels off a point still selects it");
    clickPoint(7, 8); frame();
    CHECK(countPoints(0, 0, 255) == 0, "...and toggles it off again");

    // --- invalid inputs -------------------------------------------------------------------------
    key('g'); frame();
    CHECK(countLoops() == 0 && gl().text.find("No points") != std::string::npos, "G with no points: message, no circle, no crash");
    clickPoint(3, 3); key('G'); frame();
    CHECK(countLoops() == 0 && gl().text.find("at least 3") != std::string::npos, "G with 1 point: 'insufficient points'");
    clickPoint(9, 3); key('g'); frame();
    CHECK(countLoops() == 0 && gl().text.find("at least 3") != std::string::npos, "G with 2 points: 'insufficient points'");
    clickPoint(15, 3); key('g'); frame();
    CHECK(countLoops() == 0 && gl().text.find("collinear") != std::string::npos, "G with 3 collinear points: rejected with message");
    key('c'); frame();
    CHECK(countPoints(0, 0, 255) == 0 && countPoints(127, 127, 127) == 400, "C clears the selection");

    // --- valid circle: lattice points on x^2+y^2=25 around (10,10) ---------------------------------
    int dx[8] = { 5, -5, 0, 0, 3, -3, 4, -4 };
    int dy[8] = { 0, 0, 5, -5, 4, -4, -3, 3 };
    for (int i = 0; i < 8; ++i) clickPoint(10 + dx[i], 10 + dy[i]);
    frame();
    CHECK(countPoints(0, 0, 255) == 8, "8 points selected (blue)");
    key('g'); frame();
    CHECK(countLoops() == 1, "G: best-fit circle displayed");
    const GlPrimitive* cp = loop(0);
    double cx = 0, cy = 0;
    if (cp) loopCenter(*cp, cx, cy, 600);
    const double sp = 480.0 / 19.0;
    CHECK(cp && std::fabs(cx - (60 + 10 * sp)) < 0.01 && std::fabs(cy - (60 + 10 * sp)) < 0.01 && std::fabs(loopRadius(*cp) - 5 * sp) < 0.5,
          "fitted circle has center (10,10) and radius 5 grid units (pixel check)");
    CHECK(countPoints(0, 0, 255) == 8, "selected points stay visible together with the circle");
    key('g'); frame();
    CHECK(countLoops() == 1, "pressing G repeatedly works (still one circle)");
    clickPoint(10, 10); frame();
    CHECK(countLoops() == 0, "changing the selection removes the stale circle");
    key('g'); frame();
    CHECK(countLoops() == 1 && countPoints(0, 0, 255) == 9, "fitting again with the new selection works");
    key('C'); frame();
    CHECK(countLoops() == 0 && countPoints(127, 127, 127) == 400, "C resets grid and removes the fitted circle");

    // --- repeated points (same point clicked twice -> toggles, never duplicated) ---------------------
    clickPoint(2, 2); clickPoint(2, 2); clickPoint(2, 2); clickPoint(8, 2); clickPoint(5, 8); key('g'); frame();
    CHECK(countLoops() == 1, "three distinct points after repeated clicks -> circle");
    key('c');

    // --- extra credit: ellipse ---------------------------------------------------------------------
    int ex[10] = { 4, 6, 8, 12, 14, 16, 16, 14, 6, 4 };
    int ey[10] = { 10, 6, 5, 5, 6, 10, 12, 14, 14, 12 };
    for (int i = 0; i < 4; ++i) clickPoint(ex[i], ey[i]);
    key('e'); frame();
    CHECK(countLoops() == 0 && gl().text.find("at least 5") != std::string::npos, "E with 4 points: 'at least 5' message");
    for (int i = 4; i < 10; ++i) clickPoint(ex[i], ey[i]);
    key('E'); frame();
    CHECK(countLoops() == 1, "E: best-fit ellipse displayed");
    const GlPrimitive* ep = loop(0);
    CHECK(ep && ep->r == 0 && ep->g > 100 && ep->b == 0, "ellipse is drawn in green");
    key('g'); frame();
    CHECK(countLoops() == 2, "circle (red) and ellipse (green) can be shown together");
    key('c'); frame();
    CHECK(countLoops() == 0, "C removes both");
    key('e'); frame();
    CHECK(countLoops() == 0 && gl().text.find("No points") != std::string::npos, "E with nothing selected: message");

    // --- window resize ---------------------------------------------------------------------------------
    for (int i = 0; i < 8; ++i) clickPoint(10 + dx[i], 10 + dy[i]);
    key('g');
    Canvas::GetInstance().reshape(900, 700);
    frame();
    CHECK(countAllPoints() == 400 && countLoops() == 1, "after resize circle and grid are still drawn");
    std::printf("\n%d checks, %d failed\n", g_run, g_failed);
    return g_failed ? 1 : 0;
}
