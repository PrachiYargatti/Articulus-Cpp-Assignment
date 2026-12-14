// Helpers shared by the two headless test drivers.
#ifndef HEADLESS_COMMON_H
#define HEADLESS_COMMON_H
#include <cmath>
#include <cstdio>
#include "Canvas.h"

static int g_run = 0, g_failed = 0;
#define CHECK(cond, name) do { ++g_run; if (cond) std::printf("PASS  %s\n", name); \
    else { ++g_failed; std::printf("FAIL  %s   (line %d)\n", name, __LINE__); } } while (0)

// Count primitives of a kind in the last frame.
inline int countPoints(unsigned char r, unsigned char g, unsigned char b)
{
    int n = 0;
    for (size_t i = 0; i < gl().prims.size(); ++i) {
        const GlPrimitive& p = gl().prims[i];
        if (p.mode == GL_POINTS && p.r == r && p.g == g && p.b == b) ++n;
    }
    return n;
}
inline int countAllPoints()
{
    int n = 0;
    for (size_t i = 0; i < gl().prims.size(); ++i) if (gl().prims[i].mode == GL_POINTS) ++n;
    return n;
}
inline int countLoops()
{
    int n = 0;
    for (size_t i = 0; i < gl().prims.size(); ++i) if (gl().prims[i].mode == GL_LINE_LOOP) ++n;
    return n;
}
// Return the k-th line loop of the frame (0-based) or 0.
inline const GlPrimitive* loop(int k)
{
    for (size_t i = 0; i < gl().prims.size(); ++i)
        if (gl().prims[i].mode == GL_LINE_LOOP && k-- == 0) return &gl().prims[i];
    return 0;
}
// Mean of the loop's vertices = its center (vertices are evenly spaced). Returned in canvas pixels, Y down.
inline void loopCenter(const GlPrimitive& p, double& cx, double& cy, double height)
{
    double sx = 0, sy = 0;
    for (size_t i = 0; i < p.v.size(); ++i) { sx += p.v[i].first; sy += p.v[i].second; }
    cx = sx / p.v.size() - 0.5;
    cy = height - (sy / p.v.size() - 0.5);
}
// Mean distance of the loop's vertices from (cx, cy) (all in the same OpenGL space).
inline double loopRadius(const GlPrimitive& p)
{
    double sx = 0, sy = 0;
    for (size_t i = 0; i < p.v.size(); ++i) { sx += p.v[i].first; sy += p.v[i].second; }
    sx /= p.v.size(); sy /= p.v.size();
    double s = 0;
    for (size_t i = 0; i < p.v.size(); ++i) s += std::sqrt((p.v[i].first - sx) * (p.v[i].first - sx) + (p.v[i].second - sy) * (p.v[i].second - sy));
    return s / p.v.size();
}
inline void frame() { Canvas::GetInstance().display(); }
inline void mouseDown(int x, int y) { Canvas::GetInstance().onMouseButton(GLUT_LEFT_BUTTON, GLUT_DOWN, x, y); }
inline void mouseUp(int x, int y)   { Canvas::GetInstance().onMouseButton(GLUT_LEFT_BUTTON, GLUT_UP, x, y); }
inline void mouseMove(int x, int y) { Canvas::GetInstance().onMouseMotion(x, y); }
inline void key(unsigned char k)    { Canvas::GetInstance().onKeyboard(k, 0, 0); }
// Pixel position of grid point (col,row) for the default 600x600 window (margin 10%).
inline int px(int col) { return static_cast<int>(std::floor(60.0 + col * (480.0 / 19.0) + 0.5)); }
#endif
