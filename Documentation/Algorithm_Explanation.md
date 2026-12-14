# Algorithm Explanation

Candidate: Prachi Gajanan Yaragatti

Notation: `N = 20` is the number of grid points per side, "grid space" is the continuous coordinate system `(x, y) = (col, row)` in which lattice points sit at integers and neighbours are 1.0 apart; "canvas space" is window pixels (origin top-left, Y down).

---

## 1. Shared foundation

### 1.1 Grid generation (`GridModel`)
400 `Point { col, row, selected }` records are created once in row-major order (`index = row·20 + col`). Everything starts unselected (gray). The model stores *logical* positions only. Pixel positions are derived on demand because they depend on the window size.

### 1.2 Coordinate mapping (`CoordinateMapper`)
The grid is centered in the window with a 10 % margin:

```
spacing  = min( W·0.8 / (N−1),  H·0.8 / (N−1) )          // uniform → cells stay square
originX  = (W − spacing·(N−1)) / 2,   originY likewise
canvas   = origin + grid · spacing          grid = (canvas − origin) / spacing
```
The mapper is rebuilt from the current window size whenever needed. Results are stored in grid space, so a window resize (or a different window size) never invalidates them, and the algorithms never see pixels. This is the "separation of canvas space and grid space" the assignment asks for.

### 1.3 Nearest grid point to a click (`GridModel::findNearest`)
Because the lattice is regular, the nearest point to `(gx, gy)` is `(round(gx), round(gy))` – **O(1)** instead of a linear scan over 400 points. It is accepted only if it is inside the grid and within 0.4 spacings of the click, so clicks in the gaps or margins select nothing.

---

## 2. Problem 1 – Circle rasterization

### 2.1 Interaction
* **Mouse down:** `center = (x, y)` exactly as received (stored as `double`, never snapped), old result cleared, state = *dragging*.
* **Mouse motion** (new `glutMotionFunc` forwarding): `r = √((x−cx)² + (y−cy)²)`, kept as `double`; preview circle redrawn.
* **Mouse up:** state = *done*. Center and radius are converted once to grid space (`center_g = mapper.canvasToGrid(center)`, `r_g = r / spacing`) and handed to `CircleRasterizer`.

### 2.2 What does "nearest to the circle" mean?
The assignment leaves this open. The strategy chosen here:

> A lattice point represents the circle if it is the lattice point **nearest to the circle along a grid line**.

For every vertical grid line `x = c` that meets the circle (`h² = r² − (c − cx)² ≥ 0`) the circle crosses at `y = cy ± h`; the rows `round(cy − h)` and `round(cy + h)` are selected. The same is done for every horizontal line `y = r0` (columns `round(cx ± w)`, `w² = r² − (r0 − cy)²`). The union is the result.

Why both sweeps? The column sweep alone leaves gaps where the circle is steep (near 3 and 9 o'clock), the row sweep alone where it is flat. Together they produce a closed ring of points – the same idea as Bresenham's midpoint circle, but for a circle with arbitrary real center and radius, which Bresenham does not handle.

**Guarantee.** A chosen point is at most 0.5 from a point *on* the circle (rounding error along one axis), so by the triangle inequality `| |P − C| − r | ≤ 0.5` – every chosen point is within half a grid spacing of the circle radially. Verified by 2000 randomised circles in the unit tests (also: no duplicates; ring is closed, i.e. every point has ≥ 2 neighbours, whenever the circle lies inside the grid).

Alternative considered: "all points with `| |P−C| − r | ≤ tol`" over the 400 points. It needs a tolerance choice (too small → gaps, too large → thick, uneven band) and costs O(400); the sweep approach has no tuning parameter and costs O(20 + 20).

### 2.3 Inner and outer circles
With `d_i = |P_i − C|` for the chosen points:

```
r_inner = min d_i        r_outer = max d_i        (both centered on the ORIGINAL center)
```
This is the smallest annulus around the original center that contains all highlighted points. By the guarantee above, `r − 0.5 ≤ r_inner ≤ r_outer ≤ r + 0.5`. An empty selection (zero radius, or the circle misses the grid) yields an invalid result, which suppresses the red circles and shows a message – no crash.

### 2.4 Rendering
Order: clear → gray points → blue points → circles (inner/outer thin red, original thick blue, via `glLineWidth` around the draw call, restored afterwards) → text → swap. The original skeleton's `drawCircle()` takes integer arguments; `drawCircleExact()` was added so that the radius is not rounded to pixels before drawing.

### 2.5 Complexity
Grid creation O(400); rasterization O(N + N) + one pass over the 400 cells to collect results; nearest point O(1); drawing O(400 + 3·120).

---

## 3. Problem 2 – Best-fit circle

### 3.1 Point selection
A left click is converted to grid space, `findNearest` returns the point (or nothing), and the point's `selected` flag is toggled (gray ↔ blue). `G` collects the selected positions (`x = col`, `y = row`) and calls `CircleFitter::fit`; `C` clears all flags and fitted shapes.

### 3.2 Mathematics – algebraic least squares (Kåsa)
A circle with center `(a, b)` and radius `r`: `(x−a)² + (y−b)² = r²`. Expanding,

```
x² + y² + A·x + B·y + C = 0,     A = −2a,  B = −2b,  C = a² + b² − r²
```
This is **linear in (A, B, C)**. For `n` points we minimise

```
E(A,B,C) = Σ ( zᵢ + A·uᵢ + B·vᵢ + C )²,       zᵢ = uᵢ² + vᵢ²
```
Setting the partial derivatives to zero gives the 3 × 3 normal equations

```
⎡ Σu²   Σuv   Σu ⎤ ⎡A⎤       ⎡ Σuz ⎤
⎢ Σuv   Σv²   Σv ⎥ ⎢B⎥  = −  ⎢ Σvz ⎥
⎣ Σu    Σv    n  ⎦ ⎣C⎦       ⎣ Σz  ⎦
```
Recovery: `a = −A/2`, `b = −B/2`, `r = √(A²/4 + B²/4 − C)`.

*Conditioning.* Before building the system the points are translated so their centroid is the origin and scaled so their RMS distance from it is 1 (`u = (x − x̄)/s`). The matrix entries are then O(1) wherever the points are on the grid; results are transformed back at the end (tested at a distance of 10⁶ from the origin).

### 3.3 Gaussian elimination with partial pivoting (`LinearSolver`)
Forward elimination on the augmented matrix `[A | b]`. At each column the row with the largest absolute entry is swapped to the diagonal (partial pivoting – avoids division by tiny numbers and improves stability), then entries below are eliminated; back substitution gives the solution. If the chosen pivot is smaller than `1e-12 ·` (largest matrix entry), the matrix is declared singular and the solver returns `false`. Fixed 3 × 3 size → constant time.

### 3.4 Geometric refinement (Levenberg–Marquardt)
The algebraic error is not the true distance error, and Kåsa's fit is biased towards smaller circles when the points only cover an arc (the unit tests show a noisy 75° arc: algebraic radius 6.72 vs refined 7.37, true 7.0). So the algebraic result is used as the starting point for a damped Gauss–Newton iteration on `Σ(|Pᵢ − (a,b)| − r)²`:

```
residual eᵢ = dᵢ − r ,  Jᵢ = [ −(xᵢ−a)/dᵢ , −(yᵢ−b)/dᵢ , −1 ]
solve ( JᵀJ + μ·diag ) δ = −Jᵀe        (same 3 × 3 solver)
accept step only if the error decreases (then μ /= 10) else μ *= 10
```
It stops when the step is below 1e-13 or after 50 iterations. By construction it never returns a fit with higher geometric error than the algebraic one (unit-tested).

### 3.5 Invalid / degenerate input
| Situation | Detection | Result |
|---|---|---|
| nothing selected | `n = 0` | `FitNoPoints` – message |
| 1 or 2 points | distinct points < 3 | `FitTooFewPoints` |
| repeated points | duplicates removed first (sort + unique, O(n log n)) | count as one point |
| collinear points | smaller eigenvalue of the covariance matrix ≤ 1e-9 × larger eigenvalue; singular normal-equation matrix as a second safeguard | `FitCollinear` |
| nearly collinear | fitted radius > 10⁴ × extent of the data | `FitNearlyCollinear` |
| bad numbers | `r² ≤ 0`, NaN or Inf anywhere | `FitNumericalFailure` |

The fitting classes never call OpenGL and never throw: they return a status code plus the parameters; `MyCanvas` turns the status into an on-screen message.

### 3.6 Complexity
Summation O(n), solving O(1) (3 × 3), refinement O(50·n) worst case, drawing O(120).

---

## 4. Extra credit – best-fit ellipse (`EllipseFitter`)

### 4.1 Model
General conic `A x² + B xy + C y² + D x + E y + F = 0`. Plain algebraic least squares on a conic can return a hyperbola or parabola. Fitzgibbon, Pilu & Fisher (1999) add the constraint `4AC − B² = 1`, which makes the solution **always an ellipse**.

### 4.2 Numerically stable solution (Halir & Flusser, 1998)
With the per-point vectors `D1 = [x², xy, y²]` and `D2 = [x, y, 1]` (after the same centering/scaling as above), the scatter matrices are `S1 = D1ᵀD1`, `S2 = D1ᵀD2`, `S3 = D2ᵀD2`. Splitting the parameters into `a1 = (A,B,C)` and `a2 = (D,E,F)`:

```
a2 = −S3⁻¹ S2ᵀ a1                       (solved with the 3×3 Gaussian solver)
M  = S1 + S2·T ,  T = −S3⁻¹ S2ᵀ
C1⁻¹ M a1 = λ a1 ,    C1 = [0 0 2; 0 −1 0; 2 0 0]
```
`C1⁻¹M` is a 3 × 3 matrix. Its eigenvalues are the roots of the characteristic cubic (closed form: Cardano or the trigonometric form, then three Newton polishing steps); the eigenvector of each root is the null vector of `(C1⁻¹M − λI)`, taken as the cross product of two of its rows. Exactly one eigenvector satisfies `4·a1[0]·a1[2] − a1[1]² > 0`; that is the ellipse.

### 4.3 Conic → geometry
```
center      : solve [2A B; B 2C] c = −[D; E]
F0          : F + (D·cx + E·cy)/2                         (conic value at the center)
Q = [A B/2; B/2 C] has eigenvalues λ1 ≥ λ2;  axis direction θ = ½·atan2(B, A − C)
semi-axes   : √(−F0/λ1)  along θ ,  √(−F0/λ2)  along θ + 90°
```
Results are un-normalised (`center = x̄ + s·c`, axes `× s`), the larger axis is reported as the major axis and θ is normalised to (−90°, 90°]. The check `−F0/λ > 0` for both axes guards against an imaginary ellipse.

### 4.4 Drawing
The skeleton has no ellipse helper, so `Canvas::drawEllipse` emits a 120-segment `GL_LINE_LOOP`: for `t ∈ [0, 2π)` the point `(a cos t, b sin t)` is rotated by θ and translated to the center. Grid space and canvas space are both Y-down and related by a uniform scale, so θ is used unchanged.

### 4.5 Requirements / validation
Needs ≥ 5 distinct points; collinear data and singular systems are rejected (`FitCollinear`); data that has no real ellipse is reported as `FitNotAnEllipse`. Tested: horizontal, vertical, rotated (+30°, −50°), nearly circular, perfect circle, exactly five points, noisy data, a short arc (poorly distributed points) and hyperbola-shaped data.
