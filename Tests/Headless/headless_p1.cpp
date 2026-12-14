// Headless GUI-flow test for Problem 1: drives the real MyCanvas with simulated mouse events.
#include "stub_glut.h"
#include "headless_common.h"
#include "MyCanvas.h"

int main()
{
    MyCanvas* c = new MyCanvas();
    c->create(600, 600, "test");
    CHECK(gl().motionRegistered && gl().mouseRegistered && gl().keyboardRegistered, "mouse-motion callback is registered together with mouse and keyboard");

    frame();
    CHECK(countAllPoints() == 400, "startup: exactly 400 points drawn");
    CHECK(countPoints(127, 127, 127) == 400, "startup: all 400 points gray");
    CHECK(countLoops() == 0, "startup: no circles");

    // --- draw a circle: center (300,300), drag to (400,300) -> radius 100 px -------------------
    mouseDown(300, 300);
    mouseMove(340, 300);
    mouseMove(400, 300);
    frame();
    CHECK(countLoops() == 1 && countAllPoints() == 400, "dragging: one preview circle, grid unchanged");
    const GlPrimitive* pv = loop(0);
    double cx, cy;
    if (pv) loopCenter(*pv, cx, cy, 600);
    CHECK(pv && std::fabs(cx - 300) < 0.01 && std::fabs(cy - 300) < 0.01 && std::fabs(loopRadius(*pv) - 100) < 0.5, "dragging: preview centered exactly at mouse-down point with radius 100");
    CHECK(countPoints(127, 127, 127) == 400, "dragging: points still gray");
    mouseMove(420, 300);
    frame();
    pv = loop(0);
    CHECK(pv && std::fabs(loopRadius(*pv) - 120) < 0.5, "dragging further updates the radius continuously (r=120)");
    mouseMove(400, 300);
    mouseUp(400, 300);
    frame();
    int blue = countPoints(0, 0, 255);
    CHECK(blue > 0 && blue + countPoints(127, 127, 127) == 400, "release: some points blue, the rest gray, total still 400");
    std::printf("      (blue points: %d)\n", blue);
    CHECK(countLoops() == 3, "release: exactly three circles drawn (original, inner, outer)");
    int thickBlue = 0, thinRed = 0, previewLeft = 0;
    double rOrig = 0, rIn = 0, rOut = 0;
    for (int k = 0; k < countLoops(); ++k) {
        const GlPrimitive* p = loop(k);
        if (p->r == 0 && p->g == 0 && p->b == 255 && p->lineWidth > 3.0f) { ++thickBlue; rOrig = loopRadius(*p); }
        else if (p->r > 150 && p->g == 0 && p->b == 0 && p->lineWidth < 2.0f) { ++thinRed; (rIn == 0 ? rIn : rOut) = loopRadius(*p); }
        else ++previewLeft;
    }
    CHECK(thickBlue == 1 && thinRed == 2 && previewLeft == 0, "original circle is thick blue, inner & outer are thin red, preview gone");
    if (rIn > rOut) { double t = rIn; rIn = rOut; rOut = t; }
    CHECK(std::fabs(rOrig - 100) < 0.5, "original circle keeps the exact radius (100 px)");
    const double spacing = 480.0 / 19.0;
    CHECK(rIn <= rOrig + 1e-6 + 0.5 * spacing && rIn >= rOrig - 0.5 * spacing - 1 && rOut >= rOrig - 1e-6 - 0.5 * spacing && rOut <= rOrig + 0.5 * spacing + 1 && rIn <= rOut,
          "inner/outer circles lie within half a grid spacing of the original");
    CHECK(gl().text.find("points highlighted") != std::string::npos, "status line reports the result");

    // Every blue point must be within half a spacing of the original circle (pixel check).
    bool allNear = true;
    for (size_t i = 0; i < gl().prims.size(); ++i) {
        const GlPrimitive& p = gl().prims[i];
        if (p.mode != GL_POINTS || !(p.r == 0 && p.g == 0 && p.b == 255)) continue;
        const double x = p.v[0].first - 0.5, y = 600 - (p.v[0].second - 0.5);
        const double d = std::sqrt((x - 300) * (x - 300) + (y - 300) * (y - 300));
        if (std::fabs(d - 100) > 0.5 * spacing + 1.0) allNear = false;
    }
    CHECK(allNear, "every blue point is within half a grid spacing of the drawn circle");

    // --- second drag resets the previous result -------------------------------------------------
    mouseDown(200, 250);
    frame();
    CHECK(countPoints(127, 127, 127) == 400 && countPoints(0, 0, 255) == 0, "new mouse-down: grid back to all gray");
    CHECK(countLoops() == 1, "new mouse-down: old circles gone (only the new zero-size preview)");
    mouseMove(230, 250);
    mouseUp(230, 250);
    frame();
    CHECK(countLoops() == 3 && countPoints(0, 0, 255) > 0, "second circle rasterized independently");
    pv = loop(0);

    // --- edge cases ----------------------------------------------------------------------------
    mouseDown(300, 300); mouseUp(300, 300); frame();
    CHECK(countLoops() <= 1 && countPoints(0, 0, 255) == 0 && gl().text.find("zero") != std::string::npos, "click without drag (radius 0): no crash, nothing highlighted, message shown");
    mouseDown(30, 30); mouseMove(400, 400); mouseUp(400, 400); frame();
    CHECK(countAllPoints() == 400 && countLoops() == 3 && countPoints(0, 0, 255) > 0, "large circle centered outside the grid, partly crossing it: points highlighted, no crash");
    mouseDown(30, 30); mouseMove(580, 580); mouseUp(580, 580); frame();
    CHECK(countAllPoints() == 400 && countPoints(0, 0, 255) == 0 && countLoops() == 1, "huge circle that fully encloses the grid (r ~ 778 px): nothing highlighted, no crash");
    mouseDown(590, 590); mouseMove(595, 590); mouseUp(595, 590); frame();
    CHECK(countAllPoints() == 400, "tiny circle near the canvas border: no crash");
    mouseDown(1000, 1000); mouseMove(1100, 1000); mouseUp(1100, 1000); frame();
    CHECK(countPoints(0, 0, 255) == 0 && gl().text.find("does not pass") != std::string::npos, "circle completely outside the grid: empty selection handled");
    const int loopsBefore = countLoops(), blueBefore = countPoints(0, 0, 255);
    mouseMove(10, 10); frame();
    CHECK(countLoops() == loopsBefore && countPoints(0, 0, 255) == blueBefore, "mouse motion without a pressed button changes nothing");
    Canvas::GetInstance().onMouseButton(GLUT_RIGHT_BUTTON, GLUT_DOWN, 100, 100);
    key('x');
    frame();
    CHECK(countLoops() == loopsBefore && countPoints(0, 0, 255) == blueBefore, "right button and unrelated keys change nothing");

    // --- window resize keeps the picture consistent ----------------------------------------------
    mouseDown(300, 300); mouseMove(400, 300); mouseUp(400, 300);
    Canvas::GetInstance().reshape(900, 700);
    frame();
    CHECK(countAllPoints() == 400 && countLoops() == 3, "after resize the result is still drawn");

    std::printf("\n%d checks, %d failed\n", g_run, g_failed);
    return g_failed ? 1 : 0;
}
