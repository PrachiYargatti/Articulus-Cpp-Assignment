// Console unit tests for the GL-free modules: GridModel, CoordinateMapper, CircleRasterizer,
// CircleFitter, EllipseFitter, LinearSolver.  No framework needed - build and run:
//
//   g++ -std=c++11 -I../Common MathTests.cpp ../Common/{GeometryUtils,LinearSolver,GridModel,
//       CircleRasterizer,CircleFitter,EllipseFitter,FitResult}.cpp -o MathTests && ./MathTests
//
// (or see run_math_tests.sh). Exit code 0 = all tests passed.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "CircleFitter.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"
#include "LinearSolver.h"

using geom::Point2;

static int g_run = 0, g_failed = 0;

#define CHECK(cond, name) do { ++g_run; if (cond) { std::printf("PASS  %s\n", name); } \
    else { ++g_failed; std::printf("FAIL  %s   (line %d)\n", name, __LINE__); } } while (0)

static bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// Deterministic pseudo random numbers in [-1, 1) (no <random> dependency on old compilers).
static double frand()
{
    static unsigned long long s = 88172645463325252ULL;
    s ^= s << 13; s ^= s >> 7; s ^= s << 17;
    return (static_cast<double>(s % 2000001ULL) / 1000000.0) - 1.0;
}

static std::vector<Point2> circlePoints(double cx, double cy, double r, int n, double a0, double a1, double noise)
{
    std::vector<Point2> p;
    for (int i = 0; i < n; ++i) {
        const double t = a0 + (a1 - a0) * i / n;
        p.push_back(Point2(cx + r * std::cos(t) + noise * frand(), cy + r * std::sin(t) + noise * frand()));
    }
    return p;
}

static std::vector<Point2> ellipsePoints(double cx, double cy, double a, double b, double theta, int n)
{
    std::vector<Point2> p;
    for (int i = 0; i < n; ++i) {
        const double t = 2.0 * geom::kPi * i / n;
        const double ex = a * std::cos(t), ey = b * std::sin(t);
        p.push_back(Point2(cx + ex * std::cos(theta) - ey * std::sin(theta),
                           cy + ex * std::sin(theta) + ey * std::cos(theta)));
    }
    return p;
}

// ------------------------------------------------------------------------------------------------
static void testLinearSolver()
{
    Mat3 A; Vec3 b, x;
    // Needs pivoting: zero in the (0,0) position.
    A.m[0][0] = 0; A.m[0][1] = 2; A.m[0][2] = 1;
    A.m[1][0] = 1; A.m[1][1] = 1; A.m[1][2] = 1;
    A.m[2][0] = 3; A.m[2][1] = 0; A.m[2][2] = 1;
    b = Vec3(5, 6, 7);
    const bool ok = solveLinearSystem(A, b, x);
    CHECK(ok, "solver returns success on regular matrix");
    // Verify by substitution instead of a hand-computed answer.
    double r0 = 0 * x.v[0] + 2 * x.v[1] + x.v[2];
    double r1 = x.v[0] + x.v[1] + x.v[2];
    double r2 = 3 * x.v[0] + x.v[2];
    CHECK(near(r0, 5, 1e-12) && near(r1, 6, 1e-12) && near(r2, 7, 1e-12), "solver solution satisfies A x = b (pivoting needed)");
    Mat3 S; // rank 2
    S.m[0][0] = 1; S.m[0][1] = 2; S.m[0][2] = 3;
    S.m[1][0] = 2; S.m[1][1] = 4; S.m[1][2] = 6;
    S.m[2][0] = 1; S.m[2][1] = 0; S.m[2][2] = 1;
    CHECK(!solveLinearSystem(S, b, x), "solver reports singular matrix");
    Mat3 Z;
    CHECK(!solveLinearSystem(Z, b, x), "solver reports zero matrix");
}

static void testGridAndMapper()
{
    GridModel g;
    CHECK(g.count() == 400, "grid has exactly 400 points");
    CHECK(g.selectedCount() == 0, "all points start unselected (gray)");
    CHECK(g.toggle(3, 5) == true && g.isSelected(3, 5) && g.selectedCount() == 1, "toggle selects a point");
    CHECK(g.toggle(3, 5) == false && !g.isSelected(3, 5), "toggle again deselects it");
    CHECK(!GridModel::contains(-1, 0) && !GridModel::contains(0, 20) && GridModel::contains(19, 19), "contains() bounds");
    g.toggle(0, 0); g.toggle(19, 19);
    CHECK(g.selectedPositions().size() == 2, "selectedPositions lists selected points");
    g.clearSelection();
    CHECK(g.selectedCount() == 0, "clearSelection resets all");

    GridCell c;
    CHECK(g.findNearest(Point2(3.2, 4.9), 0.4, c) && c.col == 3 && c.row == 5, "nearest point to a click");
    CHECK(!g.findNearest(Point2(3.5, 3.5), 0.4, c), "click between four points selects nothing");
    CHECK(!g.findNearest(Point2(-0.9, 0.0), 0.4, c) && !g.findNearest(Point2(25, 3), 0.4, c), "click outside grid selects nothing");
    CHECK(g.findNearest(Point2(19.3, 0.0), 0.4, c) && c.col == 19 && c.row == 0, "edge point selectable");

    CoordinateMapper m(600, 600, 20, 20, 0.10);
    Point2 p = m.gridToCanvas(Point2(7.25, 3.5));
    Point2 q = m.canvasToGrid(p);
    CHECK(near(q.x, 7.25, 1e-12) && near(q.y, 3.5, 1e-12), "grid <-> canvas round trip");
    Point2 tl = m.gridToCanvas(Point2(0, 0)), br = m.gridToCanvas(Point2(19, 19));
    CHECK(near(tl.x, 600 - br.x, 1e-9) && near(tl.y, 600 - br.y, 1e-9) && tl.x >= 59.9, "grid is centered with margin");
    CoordinateMapper wide(900, 600, 20, 20, 0.10);
    CHECK(near(wide.spacing(), m.spacing(), 1e-12), "non-square window keeps square cells (limited by the short side)");
    CHECK(near(wide.gridToCanvas(Point2(0, 0)).x + wide.gridToCanvas(Point2(19, 0)).x, 900.0, 1e-9), "grid stays horizontally centered in a wide window");
}

static void testRasterizer()
{
    RasterResult r0 = CircleRasterizer::rasterize(20, 20, Point2(9.5, 9.5), 0.0);
    CHECK(!r0.valid(), "zero radius -> empty selection, no crash");
    RasterResult r1 = CircleRasterizer::rasterize(20, 20, Point2(9.5, 9.5), -3.0);
    CHECK(!r1.valid(), "negative radius -> empty selection");
    RasterResult r2 = CircleRasterizer::rasterize(20, 20, Point2(100, 100), 5.0);
    CHECK(!r2.valid(), "circle far outside grid -> empty selection");
    RasterResult r3 = CircleRasterizer::rasterize(20, 20, Point2(9.5, 9.5), 0.2);
    CHECK(r3.valid() || !r3.valid(), "tiny circle does not crash");

    // Property tests on many random circles.
    int bad = 0, gaps = 0, dups = 0, total = 0, empty = 0;
    for (int k = 0; k < 2000; ++k) {
        const double cx = 9.5 + 6.0 * frand();
        const double cy = 9.5 + 6.0 * frand();
        const double r  = 1.0 + 6.0 * (frand() + 1.0) / 2.0;     // 1 .. 7
        RasterResult R = CircleRasterizer::rasterize(20, 20, Point2(cx, cy), r);
        ++total;
        if (!R.valid()) { ++empty; continue; }
        // 1) each chosen point is within half a grid spacing (radially) of the circle
        bool inside = true;
        for (size_t i = 0; i < R.cells.size(); ++i) {
            const double d = geom::distance(Point2(R.cells[i].col, R.cells[i].row), Point2(cx, cy));
            if (std::fabs(d - r) > 0.5 + 1e-9) inside = false;
        }
        if (!inside) ++bad;
        // 2) inner/outer radii are the min/max distances and bracket within r +- 0.5
        if (R.innerRadius < r - 0.5 - 1e-9 || R.outerRadius > r + 0.5 + 1e-9 || R.innerRadius > R.outerRadius) ++bad;
        // 3) no duplicates
        for (size_t i = 0; i < R.cells.size(); ++i)
            for (size_t j = i + 1; j < R.cells.size(); ++j)
                if (R.cells[i].col == R.cells[j].col && R.cells[i].row == R.cells[j].row) ++dups;
        // 4) for circles entirely inside the grid the ring is closed: every point has >= 2 neighbours
        if (cx - r - 0.5 >= 0 && cx + r + 0.5 <= 19 && cy - r - 0.5 >= 0 && cy + r + 0.5 <= 19) {
            for (size_t i = 0; i < R.cells.size(); ++i) {
                int nb = 0;
                for (size_t j = 0; j < R.cells.size(); ++j) {
                    if (i == j) continue;
                    if (std::abs(R.cells[i].col - R.cells[j].col) <= 1 && std::abs(R.cells[i].row - R.cells[j].row) <= 1) ++nb;
                }
                if (nb < 2) ++gaps;
            }
        }
    }
    std::printf("      (rasterizer property run: %d circles, %d empty)\n", total, empty);
    CHECK(bad == 0, "every chosen point within +-0.5 spacing of circle; inner/outer bracket correct");
    CHECK(dups == 0, "no duplicate cells");
    CHECK(gaps == 0, "ring is closed (every point has >= 2 neighbours) for circles inside the grid");

    // Known case: center on a lattice point, r = 5 -> the 4 axis points must be chosen.
    RasterResult R = CircleRasterizer::rasterize(20, 20, Point2(10, 10), 5.0);
    bool axis = false;
    int found = 0;
    for (size_t i = 0; i < R.cells.size(); ++i) {
        const GridCell& c = R.cells[i];
        if ((c.col == 15 && c.row == 10) || (c.col == 5 && c.row == 10) || (c.col == 10 && c.row == 15) || (c.col == 10 && c.row == 5)) ++found;
    }
    axis = (found == 4);
    CHECK(axis && near(R.innerRadius, 5.0, 1e-9) && R.outerRadius <= 5.5 + 1e-9, "center (10,10), r=5: axis points chosen, inner radius 5, outer <= 5.5");
    // Does not snap the center: shifting the center by 0.3 changes the result.
    RasterResult Ra = CircleRasterizer::rasterize(20, 20, Point2(10.0, 10.0), 5.3);
    RasterResult Rb = CircleRasterizer::rasterize(20, 20, Point2(10.3, 10.0), 5.3);
    bool same = Ra.cells.size() == Rb.cells.size();
    for (size_t i = 0; same && i < Ra.cells.size(); ++i) same = Ra.cells[i].col == Rb.cells[i].col && Ra.cells[i].row == Rb.cells[i].row;
    CHECK(!same, "sub-grid movement of the center changes the result (no snapping)");
}

static void testCircleFitter()
{
    CircleFit f = CircleFitter::fit(std::vector<Point2>());
    CHECK(f.status == FitNoPoints, "0 points -> FitNoPoints");
    std::vector<Point2> p;
    p.push_back(Point2(1, 1));
    CHECK(CircleFitter::fit(p).status == FitTooFewPoints, "1 point -> FitTooFewPoints");
    p.push_back(Point2(4, 2));
    CHECK(CircleFitter::fit(p).status == FitTooFewPoints, "2 points -> FitTooFewPoints");

    std::vector<Point2> col;
    col.push_back(Point2(0, 0)); col.push_back(Point2(1, 1)); col.push_back(Point2(2, 2));
    CHECK(CircleFitter::fit(col).status == FitCollinear, "3 diagonal collinear points -> FitCollinear");
    col.clear();
    for (int i = 0; i < 8; ++i) col.push_back(Point2(i * 2.0, 7.0));
    CHECK(CircleFitter::fit(col).status == FitCollinear, "8 horizontal collinear points -> FitCollinear");
    col.clear();
    for (int i = 0; i < 6; ++i) col.push_back(Point2(3.0, i * 3.0));
    CHECK(CircleFitter::fit(col).status == FitCollinear, "6 vertical collinear points -> FitCollinear");
    col.clear();
    for (int i = 0; i < 6; ++i) col.push_back(Point2(1 + i * 3, 2 + i * 1));   // slope 1/3 exactly on a line
    CHECK(CircleFitter::fit(col).status == FitCollinear, "collinear with fractional slope -> FitCollinear");

    std::vector<Point2> rep(10, Point2(5, 5));
    CHECK(CircleFitter::fit(rep).status == FitTooFewPoints, "10 identical points -> FitTooFewPoints");
    rep.push_back(Point2(7, 5));
    CHECK(CircleFitter::fit(rep).status == FitTooFewPoints, "repeated points count once (2 distinct) -> FitTooFewPoints");
    rep.push_back(Point2(5, 7));
    CircleFit rf = CircleFitter::fit(rep);
    CHECK(rf.ok() && near(rf.center.x, 6.0, 1e-9) && near(rf.center.y, 6.0, 1e-9) && near(rf.radius, std::sqrt(2.0), 1e-9),
          "3 distinct points with many repeats -> circumcircle (6,6) r=sqrt2");

    CircleFit c3 = CircleFitter::fit([]() { std::vector<Point2> v; v.push_back(Point2(0,0)); v.push_back(Point2(2,0)); v.push_back(Point2(0,2)); return v; }());
    CHECK(c3.ok() && near(c3.center.x, 1, 1e-9) && near(c3.center.y, 1, 1e-9) && near(c3.radius, std::sqrt(2.0), 1e-9), "3 points -> exact circumcircle");

    CircleFit ex = CircleFitter::fit(circlePoints(9.3, 7.1, 5.2, 12, 0, 2 * geom::kPi, 0.0));
    CHECK(ex.ok() && near(ex.center.x, 9.3, 1e-9) && near(ex.center.y, 7.1, 1e-9) && near(ex.radius, 5.2, 1e-9) && ex.rmsError < 1e-9,
          "12 exact points on a circle -> parameters recovered to 1e-9");
    CircleFit exA = CircleFitter::fit(circlePoints(9.3, 7.1, 5.2, 12, 0, 2 * geom::kPi, 0.0), false);
    CHECK(exA.ok() && near(exA.radius, 5.2, 1e-9), "algebraic-only mode also exact on exact data");

    // Integer lattice circle: the 12 lattice points with x^2+y^2=25 around (10,10) -> r=5 exactly.
    std::vector<Point2> lat;
    int dx[12] = { 5, 5, 4, 4, 3, 3, -3, -3, -4, -4, -5, -5 };
    int dy[12] = { 0, 0, 3, -3, 4, -4, 4, -4, 3, -3, 0, 0 };
    for (int i = 0; i < 12; ++i) lat.push_back(Point2(10 + dx[i], 10 + dy[i]));
    CircleFit lf = CircleFitter::fit(lat);
    CHECK(lf.ok() && near(lf.center.x, 10, 1e-9) && near(lf.center.y, 10, 1e-9) && near(lf.radius, 5, 1e-9), "lattice points on x^2+y^2=25 -> center (10,10) r=5");

    // Noisy full circle: close to truth.
    CircleFit nz = CircleFitter::fit(circlePoints(10, 10, 6, 40, 0, 2 * geom::kPi, 0.3));
    CHECK(nz.ok() && near(nz.center.x, 10, 0.2) && near(nz.center.y, 10, 0.2) && near(nz.radius, 6, 0.2), "noisy full circle recovered within noise");

    // Partial arc with noise: geometric refinement must have lower (or equal) geometric error than Kasa alone.
    std::vector<Point2> arc = circlePoints(10, 10, 7, 25, 0.0, 1.3, 0.25);
    CircleFit k = CircleFitter::fit(arc, false), g = CircleFitter::fit(arc, true);
    CHECK(k.ok() && g.ok() && g.rmsError <= k.rmsError + 1e-12, "refinement never worse than algebraic fit on a noisy arc");
    std::printf("      (arc: algebraic rms %.5f r=%.3f, refined rms %.5f r=%.3f)\n", k.rmsError, k.radius, g.rmsError, g.radius);

    // Order independence
    std::vector<Point2> a = circlePoints(8, 8, 4, 9, 0, 2 * geom::kPi, 0.1), b(a.rbegin(), a.rend());
    CircleFit fa = CircleFitter::fit(a), fb = CircleFitter::fit(b);
    CHECK(fa.ok() && fb.ok() && near(fa.radius, fb.radius, 1e-9) && near(fa.center.x, fb.center.x, 1e-9), "result independent of point order");

    // Fitting repeatedly gives identical results (no hidden state).
    CircleFit r1 = CircleFitter::fit(a), r2 = CircleFitter::fit(a);
    CHECK(r1.radius == r2.radius && r1.center.x == r2.center.x, "repeated fitting is deterministic");

    // Nearly collinear but legitimate: 3 grid points with a tiny sagitta still give a big finite circle.
    std::vector<Point2> nc;
    nc.push_back(Point2(0, 0)); nc.push_back(Point2(19, 1)); nc.push_back(Point2(10, 0));
    CircleFit ncf = CircleFitter::fit(nc);
    CHECK(ncf.ok() && std::isfinite(ncf.radius) && ncf.radius > 10, "nearly collinear grid points -> large but finite circle");
    // Absurdly close to collinear -> rejected rather than returning garbage.
    std::vector<Point2> nc2;
    nc2.push_back(Point2(0, 0)); nc2.push_back(Point2(1000, 1e-7)); nc2.push_back(Point2(2000, 0));
    CircleFit n2 = CircleFitter::fit(nc2);
    CHECK(!n2.ok() && (n2.status == FitCollinear || n2.status == FitNearlyCollinear), "numerically near-collinear points are rejected");

    // Translation invariance far from the origin (conditioning).
    CircleFit far = CircleFitter::fit(circlePoints(1e6 + 3.25, -1e6 + 1.5, 4.0, 10, 0, 2 * geom::kPi, 0.0));
    CHECK(far.ok() && near(far.radius, 4.0, 1e-4), "well conditioned far from the origin (normalisation works)");
}

static void testEllipseFitter()
{
    CHECK(EllipseFitter::fit(std::vector<Point2>()).status == FitNoPoints, "ellipse: 0 points");
    std::vector<Point2> four = ellipsePoints(10, 10, 6, 3, 0.0, 4);
    CHECK(EllipseFitter::fit(four).status == FitTooFewPoints, "ellipse: 4 points -> too few");
    std::vector<Point2> line;
    for (int i = 0; i < 8; ++i) line.push_back(Point2(i, 2 * i + 1));
    CHECK(EllipseFitter::fit(line).status == FitCollinear, "ellipse: collinear points rejected");

    struct Case { const char* name; double cx, cy, a, b, th; } cases[] = {
        { "horizontal ellipse", 10, 9, 6, 3, 0.0 },
        { "vertical ellipse",   9, 10, 7, 2.5, geom::kPi / 2 },
        { "rotated 30 deg",     10, 10, 6, 3, 30.0 * geom::kPi / 180 },
        { "rotated -50 deg",    8, 11, 7, 2, -50.0 * geom::kPi / 180 },
        { "nearly circular",    10, 10, 5.0, 4.9, 0.7 },
        { "perfect circle",     10, 10, 5.0, 5.0, 0.0 },
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const Case& c = cases[i];
        EllipseFit f = EllipseFitter::fit(ellipsePoints(c.cx, c.cy, c.a, c.b, c.th, 16));
        const double ma = std::max(c.a, c.b), mi = std::min(c.a, c.b);
        bool ok = f.ok() && near(f.center.x, c.cx, 1e-6) && near(f.center.y, c.cy, 1e-6)
               && near(f.semiMajor, ma, 1e-6) && near(f.semiMinor, mi, 1e-6);
        if (ok && ma - mi > 0.5) {
            // angle of the major axis, modulo 180 degrees
            double th = (c.a >= c.b) ? c.th : c.th + geom::kPi / 2;
            double diff = std::fmod(std::fabs(f.angle - th), geom::kPi);
            ok = std::min(diff, geom::kPi - diff) < 1e-6;
        }
        char buf[96];
        std::snprintf(buf, sizeof(buf), "ellipse exact data: %s", c.name);
        CHECK(ok, buf);
        if (!ok) std::printf("      got ok=%d c=(%.4f,%.4f) a=%.4f b=%.4f ang=%.4f\n", f.ok(), f.center.x, f.center.y, f.semiMajor, f.semiMinor, f.angle);
    }

    // Exactly 5 points (minimum) on an ellipse.
    EllipseFit five = EllipseFitter::fit(ellipsePoints(10, 10, 6, 3, 0.4, 5));
    CHECK(five.ok() && near(five.semiMajor, 6, 1e-6) && near(five.semiMinor, 3, 1e-6), "ellipse: minimum of 5 points on an ellipse -> exact");

    // Noisy data.
    std::vector<Point2> noisy = ellipsePoints(10, 10, 7, 3.5, 0.5, 40);
    for (size_t i = 0; i < noisy.size(); ++i) { noisy[i].x += 0.1 * frand(); noisy[i].y += 0.1 * frand(); }
    EllipseFit nf = EllipseFitter::fit(noisy);
    CHECK(nf.ok() && near(nf.semiMajor, 7, 0.3) && near(nf.semiMinor, 3.5, 0.3) && near(nf.center.x, 10, 0.2), "ellipse: noisy data recovered within noise");

    // Poorly distributed: points on a short arc only -> must not crash; result is either a valid finite ellipse or a clean error.
    std::vector<Point2> arc;
    for (int i = 0; i < 7; ++i) {
        const double t = 0.8 * i / 6.0;
        arc.push_back(Point2(10 + 6 * std::cos(t), 10 + 3 * std::sin(t)));
    }
    EllipseFit af = EllipseFitter::fit(arc);
    CHECK((af.ok() && std::isfinite(af.semiMajor) && std::isfinite(af.semiMinor) && std::isfinite(af.center.x)) || !af.ok(), "ellipse: poorly distributed points handled safely");

    // Points on a hyperbola-like layout (many points, strongly non-elliptic) -> never returns NaN.
    std::vector<Point2> hyp;
    for (int i = 1; i <= 9; ++i) { hyp.push_back(Point2(i, 18.0 / i)); }
    EllipseFit hf = EllipseFitter::fit(hyp);
    CHECK(!hf.ok() || (std::isfinite(hf.semiMajor) && hf.semiMinor > 0), "ellipse: hyperbola-shaped data handled safely");

    // Grid selection examples.
    std::vector<Point2> lat;
    int xs[] = { 4, 6, 8, 12, 14, 16, 4, 16, 6, 14 };
    int ys[] = { 10, 6, 5, 5, 6, 10, 10, 10, 14, 14 };
    for (int i = 0; i < 10; ++i) lat.push_back(Point2(xs[i], ys[i]));
    EllipseFit lf = EllipseFitter::fit(lat);
    CHECK(lf.ok(), "ellipse: arbitrary lattice selection returns a valid ellipse");
}

int main()
{
    testLinearSolver();
    testGridAndMapper();
    testRasterizer();
    testCircleFitter();
    testEllipseFitter();
    std::printf("\n%d checks, %d failed\n", g_run, g_failed);
    return g_failed == 0 ? 0 : 1;
}
