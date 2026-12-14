# Testing Report

Candidate: Prachi Gajanan Yaragatti

## 1. How the program was tested

| Level | What | Environment | Result |
|---|---|---|---|
| **A. Unit tests** (`Tests/MathTests.cpp`) | Grid model, coordinate mapper, linear solver, circle rasterizer, circle fitter, ellipse fitter. 2000 randomised circles for the rasterizer properties. | g++ 13.3, `-std=c++11 -Wall -Wextra`, Linux | **63 / 63 pass**, no warnings (`Tests/results_math_tests.txt`) |
| **B. Headless application tests** (`Tests/Headless/`) | The *real* `Canvas` + `MyCanvas` code of Problem 1 and Problem 2 is driven with simulated mouse-down / drag / up and keyboard events. OpenGL/GLUT is replaced by a recording fake, so the test inspects exactly what would be drawn (point colors and counts, circle radii, line widths, status text). | same | **Problem 1: 26 / 26, Problem 2: 29 / 29** (`Tests/results_headless_tests.txt`) |
| **C. Manual run in Visual Studio** | Real window, real mouse. Checklist in section 3. | Windows, Visual Studio, Win32 | *fill in after running – see section 3* |

Levels A and B verify logic, geometry and event handling. Level C is needed to confirm what a human sees (anti-aliasing, pen thickness, feel of the drag) and that the Visual Studio projects build on the target machine.

Reproduce A and B with `sh Tests/run_math_tests.sh` and `sh Tests/run_headless_tests.sh`.

## 2. Requirement-level results (from A and B)

| Test | Expected result | Actual result | Status |
|---|---|---|---|
| Application startup (P1, P2) | 400 gray points, no circle | 400 points drawn, all gray (127,127,127), no circle | Pass |
| Mouse-motion callback | Registered next to mouse / keyboard callbacks | `glutMotionFunc` registered | Pass |
| P1 mouse down | Center = exact click position | Preview circle centered at (300.00, 300.00) for a click at (300,300) | Pass |
| P1 circle drag | Preview updates continuously | Radius 100 px, then 120 px after moving the mouse, preview follows | Pass |
| P1 release | Preview removed, 3 circles drawn | Exactly 3 circles: thick blue (4 px) + 2 thin red (1.3 px); preview gone | Pass |
| P1 circle rasterization | Nearest points highlighted | 24 blue points for r = 100 px; every blue point within ½ spacing of the circle | Pass |
| P1 inner/outer circles | Bracket the highlighted points | Inner ≥ r − ½ spacing, outer ≤ r + ½ spacing | Pass |
| P1 rasterizer, 2000 random circles | ≤ 0.5 radial error, no duplicates, closed ring | 0 violations | Pass |
| P1 reset | Grid returns to gray, old circles gone | New mouse-down → 400 gray points, no old circles | Pass |
| P1 center not snapped | Result depends on sub-grid center position | Shifting the center by 0.3 grid units changes the selected set | Pass |
| P1 edge cases | No crash | zero radius, tiny circle at border, circle outside the grid, circle enclosing the whole grid, circle partly off-grid, window resize: all handled with a message | Pass |
| P2 point selection | Click toggles gray ↔ blue | Select → 1 blue; click again → 0 blue | Pass |
| P2 click tolerance | Gaps / margins select nothing | Click between points and in the margin: nothing selected; click 3 px off a point: selected | Pass |
| P2 best-fit circle (G) | Circle through the selected points | 8 lattice points on x²+y²=25 → center (10,10), r = 5 (checked in pixels: error < 0.5 px) | Pass |
| P2 clear (C) | Grid resets, circle removed | 400 gray, no circle | Pass |
| P2 repeated fitting | Works repeatedly | G pressed twice, re-fit after changing the selection: correct each time | Pass |
| P2 invalid input | No crash, message | see table below | Pass |
| Extra credit ellipse (E) | Ellipse of the selected points | Green ellipse drawn; ≥ 5 points required; exact recovery on exact data (table below) | Pass |

### Invalid-input handling (Problem 2)

| Input condition | Expected handling | Actual | Status |
|---|---|---|---|
| No points | message | "No points selected – click some grid points first." | Pass |
| One point | insufficient points | "Not enough distinct points: at least 3 are needed." | Pass |
| Two points | insufficient points | same | Pass |
| Three collinear points (diagonal, horizontal, vertical, fractional slope) | reject | `FitCollinear` – "Points are collinear – no unique fit exists." | Pass |
| Repeated points | handled | duplicates counted once; 10 identical points → too few; 3 distinct + repeats → exact circumcircle | Pass |
| Valid points on a circle | circle displayed | center/radius recovered to 1e-9 | Pass |
| Nearly collinear points | detect instability | legitimate near-line grid points give a large *finite* circle; numerically degenerate input (1e-7 deviation over 2000 units) is rejected | Pass |
| Far from origin (10⁶) | still accurate | radius error < 1e-4 | Pass |

### Circle-fit accuracy

| Data | Result |
|---|---|
| 12 exact points, center (9.3, 7.1), r = 5.2 | center/radius error < 1e-9 |
| 40 points, noise ±0.3, r = 6 | within 0.2 of truth |
| Noisy 75° arc (true r = 7) | algebraic fit r = 6.72 (biased), refined fit r = 7.37, lower geometric RMS error (0.131 vs 0.137) |
| Order of points reversed | identical result |

### Ellipse-fit accuracy (exact data, 16 points unless noted)

| Case | Result |
|---|---|
| horizontal (a=6, b=3) | center, axes to 1e-6 |
| vertical (a=7, b=2.5, 90°) | exact |
| rotated 30° and −50° | center, axes and angle exact (1e-6) |
| nearly circular (5.0 / 4.9) and perfect circle | exact |
| minimum of 5 points | exact |
| noisy (±0.1, 40 pts) | axes within 0.3 |
| short arc / hyperbola-shaped data (poorly distributed) | no crash; finite result or clean error |

## 3. Manual test checklist – Visual Studio (fill in after running on Windows)

| # | Test | Expected | Actual | Pass / Fail |
|---|---|---|---|---|
| 1 | Build `Problem1` and `Problem2` (Debug and Release, Win32) | builds with no errors | | |
| 2 | Start Problem 1 | 20×20 gray grid, centered | | |
| 3 | Press, drag, release | blue preview follows the mouse; on release 3 circles + blue points | | |
| 4 | Visual check of pens | original thick blue, inner/outer thin red | | |
| 5 | Press and drag a second time | previous result disappears at once | | |
| 6 | Small circle / large circle / near the border | no crash, sensible output | | |
| 7 | Click without dragging | no crash, message in the status line | | |
| 8 | Resize the window | grid stays centered and square, result re-scales | | |
| 9 | Start Problem 2 | 20×20 gray grid | | |
| 10 | Click points, click again | blue ↔ gray | | |
| 11 | Select ≥ 3 points on a circle, press G | red circle through the points | | |
| 12 | Press C | grid gray, circle gone | | |
| 13 | G with 0, 1, 2 points, 3 collinear points | message, no circle | | |
| 14 | E with ≥ 5 points | green ellipse | | |
| 15 | ESC | program exits | | |
