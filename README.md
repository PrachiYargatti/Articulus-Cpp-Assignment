# Articulus Surgical – Software Engineer (C++) Assignment

**Candidate:** Prachi Gajanan Yaragatti
**Language / API:** C++11, OpenGL + GLUT (the supplied `glut.h` / `glut32.lib`), no other libraries

Two small interactive programs on a 20 × 20 grid of points, plus the optional extra credit:

| Program | What it does |
|---|---|
| **Problem 1 – Circle Rasterization** | Click-and-drag a circle with the mouse; the grid points that best represent it turn blue, and the original, inner and outer circles are drawn. |
| **Problem 2 – Best-Fit Circle** | Click grid points to select them; **G** draws the least-squares best-fit circle, **C** resets. |
| **Extra credit – Best-Fit Ellipse** | Built into Problem 2: **E** draws the best-fit (rotated) ellipse of the selected points. |

---

## 1. Development environment

* Windows, Visual Studio 2013 project format (opens in newer Visual Studio versions too)
* Win32 (x86) configuration – the supplied `glut32.lib` is a 32-bit library
* Dependencies: only what came with the skeleton – `Common/glut.h`, `Common/glut32.lib`, `Common/glut32.dll`
* The shared, OpenGL-free math code is also compiled and unit-tested with `g++ -std=c++11` (see *Tests*)

## 2. Build instructions

1. Open `Articulus_CppAssignment.sln` in Visual Studio.
   *If a newer Visual Studio offers to "Retarget Solution", accept the defaults.*
2. Choose configuration **Debug | Win32** (or Release | Win32).
3. Right-click the project you want to run → **Set as Startup Project**, then **Build → Build Solution** (F7).
4. Run with **F5** / **Ctrl+F5**. Executables are written to `bin\<Configuration>\Problem1.exe` and `Problem2.exe`; a post-build step copies `glut32.dll` next to them.

No absolute paths are used anywhere – include and library directories are `$(SolutionDir)Common`.

## 3. Controls

### Problem 1 – Circle Rasterization
| Input | Action |
|---|---|
| Left button **down** | Sets the circle center at the exact mouse position (not snapped to a grid point). Clears the previous result and returns all points to gray. |
| **Drag** with left button held | Radius = distance from the center to the mouse; a thin blue preview circle follows the mouse. |
| Left button **up** | Preview is removed; the grid points that best represent the circle turn **blue**; the original circle is drawn **thick blue** and the inner and outer circles **thin red**. |
| Press and drag again | Resets everything and starts a new circle. |
| **ESC** | Quit |

### Problem 2 – Best-Fit Circle / Ellipse
| Input | Action |
|---|---|
| Left click on a point | Toggles it between gray and blue (clicks in the gaps between points are ignored). |
| **G** | Fits and draws the best-fit **circle** (red) to the selected points. |
| **E** | *(extra credit)* Fits and draws the best-fit **ellipse** (green). Can be shown together with the circle. |
| **C** | Resets the grid to all gray and removes the fitted shapes. |
| **ESC** | Quit |

A status line at the bottom of each window reports results (radius, center, RMS error, number of points, …) and error messages such as *"Points are collinear"*. Changing the selection after a fit removes the (now stale) fitted shape.

## 4. Source layout

```
Articulus_Cpp_Assignment/
├── Articulus_CppAssignment.sln          Visual Studio solution (both programs)
├── Common/                              shared code (used by both projects)
│   ├── Canvas.h/.cpp                    supplied skeleton + small extensions (see below)
│   ├── AppConfig.h                      every tunable constant in one place
│   ├── GridModel.h/.cpp                 the 20x20 lattice and its selection state (grid space)
│   ├── CoordinateMapper.h               grid space <-> canvas pixels
│   ├── GeometryUtils.h/.cpp             Point2, distance, duplicate removal, point-set statistics
│   ├── LinearSolver.h/.cpp              3x3 Gaussian elimination with partial pivoting
│   ├── CircleRasterizer.h/.cpp          Problem 1 algorithm
│   ├── CircleFitter.h/.cpp              Problem 2 algorithm
│   ├── EllipseFitter.h/.cpp             extra credit algorithm
│   ├── FitResult.h/.cpp                 result structs + status codes + messages
│   └── glut.h, glut32.lib, glut32.dll   supplied GLUT files
├── Problem1_CircleRasterization/        main.cpp, MyCanvas.h/.cpp, .vcxproj(.filters)
├── Problem2_BestFitCircle/              main.cpp, MyCanvas.h/.cpp, .vcxproj(.filters)
├── Tests/                               unit + headless tests (see below)
└── Documentation/                       Algorithm_Explanation.md, Testing_Report.md, Screenshots/
```

**Design in one sentence:** `MyCanvas` (input, state, drawing) → `GridModel` / `CoordinateMapper` (data, coordinate spaces) → `CircleRasterizer`, `CircleFitter`, `EllipseFitter` (pure math, return values, no OpenGL).

### Changes to the supplied skeleton
* `Canvas::onMouseMotion()` – new virtual handler, forwarded from a new `glutMotionFunc()` callback (required for dragging).
* `Canvas::setLineWidth/setPointSize/resetLineWidth/resetPointSize` – the original `drawCircle()` has no pen width.
* `Canvas::drawCircleExact()` / `drawEllipse()` – circle/ellipse with floating-point parameters (the original `drawCircle()` takes integers, which would round the user's radius and center).
* `Canvas::drawText()` – status line.
* `std::cosf/atan2f` (MSVC-only names) replaced by standard `std::cos/atan2`. Everything else is unchanged.

## 5. Algorithms (short version – full details in `Documentation/Algorithm_Explanation.md`)

**Coordinate spaces.** The grid lives in *grid space* (continuous `(col,row)`, lattice points at integers, spacing 1). `CoordinateMapper` converts to/from canvas pixels. All geometry runs in grid space, so it is independent of window size and a resize cannot break a stored result.

**Problem 1 – which points represent the circle?** For every grid line `x = col` the circle crosses at `y = cy ± sqrt(r² − (col−cx)²)`; the nearest row to each crossing is chosen. The same is done for every row (nearest column). The union is a closed, gap-free ring (like Bresenham, but for a circle with arbitrary real center and radius) and every chosen point is guaranteed to be within **0.5 grid spacings** of the circle. Cost: O(columns + rows) – no scan of all 400 points. Inner / outer circles = min / max distance of the chosen points from the center.

**Problem 2 – best-fit circle.**
1. Center the points on their centroid and scale them (numerical conditioning).
2. Algebraic least squares (Kåsa): `x² + y² + A x + B y + C = 0` is linear in `A, B, C` → 3×3 normal equations → Gaussian elimination with partial pivoting → center `(−A/2, −B/2)`, `r = √(A²/4 + B²/4 − C)`.
3. A few Levenberg–Marquardt iterations minimise the true geometric error `Σ(|P−c| − r)²`, which removes the bias of the algebraic fit on partial arcs.
4. Validation: < 3 distinct points, collinear (covariance matrix singular), non-finite or non-positive r², absurdly large radius → clean error, never a crash or bogus circle.

**Extra credit – best-fit ellipse.** Direct least-squares ellipse fit (Fitzgibbon–Pilu–Fisher) in the numerically stable Halir–Flusser form: constrained conic fit `4AC − B² = 1`, reduced to a 3×3 eigenproblem (closed-form cubic + Newton polishing), then conversion to center, semi-axes and rotation angle. Needs ≥ 5 distinct points; always yields a real ellipse (never a hyperbola).

## 6. Tests

```
sh Tests/run_math_tests.sh        # 63 checks on the math/grid modules   (g++, no GL needed)
sh Tests/run_headless_tests.sh    # 55 checks that drive the real MyCanvas classes of both programs
                                  # with simulated mouse/keyboard events against a recording fake of GLUT
```
Results and the manual test checklist are in `Documentation/Testing_Report.md`.

## 7. Known limitations

* The grid is square: in a non-square window the grid stays square and centered (cells are never stretched).
* A circle that lies completely inside or completely outside the grid, or has zero radius, highlights nothing (a message explains why).
* The window is resizable but the status text is a fixed-size bitmap font.
* Fitting is triggered by **G** / **E** only; changing the selection removes the old shape instead of refitting automatically (this follows the assignment text).
* Only the Win32 configuration is provided because the supplied `glut32.lib` is 32-bit.
