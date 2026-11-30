# Circle rasterization and curve fitting

| Program | Task |
|---|---|
| `CircleRasterizer` | Problem 1: drag out a circle and highlight the grid points that represent it |
| `CurveFitter` | Problem 2 and extra credit: select points, fit a circle or an ellipse |
| `Tests` | Console tests of the algorithms |

## Building and running

Requirements: Windows and Visual Studio 2019 or 2022 with the *Desktop development with C++*
workload.

1. Open `Assignment.sln`. The projects use the default toolset of the installed Visual Studio.
2. Keep the platform at **x86**, because the supplied GLUT library is 32 bit.
3. Build the solution.
4. Right click a project, choose *Set as Startup Project*, and run it.

Executables are written to `build\<Configuration>\`, and `glut32.dll` is copied next to them.
`Tests` returns the number of failed checks as its exit code.

## Controls

| Program | Input | Action |
|---|---|---|
| CircleRasterizer | Left drag | Press sets the centre, drag sets the radius, release rasterizes |
| | `M` | Switch between thin and band selection |
| CurveFitter | Left click on a point | Toggle it (gray / blue) |
| | `G` | Best fit circle (red) |
| | `E` | Best fit ellipse (green) |
| | `C` | Reset the grid |
| Both | `Esc` | Quit |

Status messages of the fitter appear in the window title and on the console.

## Design

```
src/core        Geometry and algorithms. No GLUT, no pixels.
src/framework   Canvas (window, events, drawing) and GridCanvas (grid view)
src/apps        One small canvas class and main() per program
tests           Tests of src/core
third_party     GLUT files from the supplied skeleton
projects        Visual Studio projects; shared settings are in build_files
```

* **Two coordinate systems.** In grid space neighbouring points are one unit apart. All state
  and all algorithms use grid space. `GridCanvas` alone converts to and from pixels, with the
  same scale on both axes. Circles therefore stay round and follow the window when it is
  resized. The circle centre is never snapped to a grid point.
* **Changes to the skeleton's `Canvas`.** Added mouse drag events, floating point
  coordinates, per shape line widths, ellipses, and a segment count that grows with size.
  `Canvas` no longer takes ownership of the object. One file-local, non-owning pointer remains
  because GLUT callbacks carry no user data.

## Problem 1: which points represent a circle?

There is no single right answer, so two definitions are provided.

### Thin mode (default)

*For every grid line the circle crosses, take the point on that line closest to the crossing.*

* Where the circle is closer to horizontal (top and bottom), work column by column. For each
  column `x`, solve `y = cy ± sqrt(r² - (x - cx)²)` and round to the nearest row.
* Where it is closer to vertical (left and right), do the same row by row.
* Using only one line family would leave gaps where the circle is steep relative to it.
* The two regions meet at 45 degrees, an offset of `r / √2` from the centre. Because the
  centre is not on the grid, stopping exactly there can leave a hole at the hand-over. Each
  pass therefore continues for another half unit, and duplicates are removed.
* A circle small enough to fit between grid lines crosses none of them. The point nearest to
  its centre is then selected.

**Properties.** Rounding moves a point at most 0.5 along a grid line, and the distance to the
circle is never larger than that, so every selected point is within half a unit of the circle.
The tests check this bound, and 8-connectivity for random circles of radius 1 to 7 that lie
inside the grid.

**Cost.** Only crossed lines are visited: `n = O(min(r, N))` for an `N × N` grid, plus
`O(n log n)` to remove duplicates.

### Band mode

*Take every point with `| distance to centre - r | ≤ 0.6` grid units.*

This gives a thicker outline with two layers in places, similar to the example figure in the
assignment. The half width 0.6 was chosen by comparing with that figure.

For each row the annulus is the chord of the outer disk minus the chord of the inner disk, so
at most two column intervals are visited. The cost is proportional to the number of rows
crossed plus the number of points selected, plus sorting. A brute force test over all grid
points verifies the result.

### Inner and outer circles

Both are centred on the user's centre. Their radii are the smallest and largest distance to a
highlighted point, so together they bound the tightest such ring containing the selection.

## Problem 2: best fit circle

"Best" means the smallest sum of squared **perpendicular distances** from the points to the
circle. That problem is nonlinear, so it is solved in two stages.

**1. Estimate (Taubin's method).** Write the circle as `A(x² + y²) + Bx + Cy + D = 0`.
Minimise the sum of squares of the left side, subject to its mean squared gradient being 1.
The simpler Kåsa fit omits this normalization and tends to return circles that are too small
when the points cover a short arc.

The points are first moved to their centroid and scaled to an RMS radius of 1. Then `D = -A`,
and substituting `w = (x² + y² - 1) / 2` and `A' = 2A` turns the constraint into
`A'² + B² + C² = 1`. The solution `(A', B, C)` is the eigenvector with the smallest
eigenvalue of the 3×3 scatter matrix of `(w, x, y)`, found with Jacobi rotations.

**2. Refinement (Levenberg-Marquardt).** Starting from the estimate, minimise
`Σ (|p - c| - r)²` over the centre and radius. A step is accepted only if the error does not
increase, so the result is never worse than the estimate.

Cost is `O(n)` per iteration. Fewer than three points, or collinear points, are reported to
the user.

## Extra credit: best fit ellipse

The method is the direct ellipse fit of Fitzgibbon, Pilu and Fisher in the numerically stable
form of Halíř and Flusser.

* An ellipse is a conic `ax² + bxy + cy² + dx + ey + f = 0` with `4ac - b² > 0`.
* Minimising the algebraic error with the constraint `4ac - b² = 1` can only produce an
  ellipse, never a hyperbola or parabola.
* The scatter matrix is split into quadratic and linear blocks. The linear coefficients are
  eliminated, which leaves a 3×3 eigenproblem.
* Its eigenvalues come from the characteristic cubic. The eigenvector comes from cross
  products of matrix rows. The one satisfying `4ac - b² > 0` is the answer.
* The conic is converted to centre, semi-axes and rotation for drawing.

This form also handles points lying exactly on an ellipse, where the scatter matrix is
singular.

**Limitation.** This fit minimises *algebraic*, not perpendicular, error, so it is not the
same criterion as the circle fit. It can favour flatter ellipses for noisy points on a short
arc. A geometric refinement, as used for the circle, would be the natural next step.

At least five points are needed. Collinear points are rejected, as are results whose axes are
extremely large or small compared with the spread of the points.

## References

* G. Taubin, "Estimation of planar curves, surfaces and nonplanar space curves defined by
  implicit equations", *IEEE TPAMI*, 1991.
* A. Fitzgibbon, M. Pilu, R. Fisher, "Direct least square fitting of ellipses",
  *IEEE TPAMI*, 1999.
* R. Halíř, J. Flusser, "Numerically stable direct least squares fitting of ellipses",
  *WSCG*, 1998.

No third party libraries are used apart from GLUT, which came with the skeleton.
