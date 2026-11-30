#include "EllipseFit.h"

#include <algorithm>
#include <cmath>

#include "LinearAlgebra.h"
#include "PointSet.h"

namespace
{
    using linalg::Matrix3;
    using linalg::Vector3;

    //! The conic a x^2 + b x y + c y^2 + d x + e y + f = 0.
    struct Conic
    {
        double a, b, c, d, e, f;
    };

    //! Blocks of the scatter matrix, split into the quadratic terms (x^2, xy, y^2) and the
    //! linear terms (x, y, 1).
    struct ScatterBlocks
    {
        Matrix3 quadratic; //!< S1
        Matrix3 mixed;     //!< S2
        Matrix3 linear;    //!< S3
    };

    ScatterBlocks buildScatter(const std::vector<geometry::Vec2>& points)
    {
        ScatterBlocks s{};
        for (const geometry::Vec2& p : points) {
            const Vector3 q = { p.x * p.x, p.x * p.y, p.y * p.y };
            const Vector3 l = { p.x, p.y, 1.0 };
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    s.quadratic[r][c] += q[r] * q[c];
                    s.mixed[r][c] += q[r] * l[c];
                    s.linear[r][c] += l[r] * l[c];
                }
            }
        }
        return s;
    }

    //! Minimises the algebraic error subject to 4ac - b^2 = 1, which admits only ellipses.
    std::optional<Conic> fitConic(const std::vector<geometry::Vec2>& points)
    {
        const ScatterBlocks s = buildScatter(points);

        // For fixed quadratic coefficients a1, the best linear coefficients are
        // a2 = T a1 with T = -S3^-1 S2^T. T is found one column at a time.
        const Matrix3 rhs = linalg::transpose(s.mixed);
        Matrix3 columnsOfT{};
        for (int column = 0; column < 3; ++column) {
            const auto x = linalg::solve(s.linear,
                { -rhs[0][column], -rhs[1][column], -rhs[2][column] });
            if (!x) {
                return std::nullopt;
            }
            columnsOfT[column] = *x;
        }
        const Matrix3 t = linalg::transpose(columnsOfT);

        // Eliminating a2 leaves (S1 + S2 T) a1 = lambda C1 a1, where C1 is the constraint
        // matrix of 4ac - b^2. Multiply by C1^-1 to get an ordinary eigenproblem.
        Matrix3 reduced = linalg::multiply(s.mixed, t);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                reduced[r][c] += s.quadratic[r][c];
            }
        }
        Matrix3 system{};
        for (int c = 0; c < 3; ++c) {
            system[0][c] = reduced[2][c] / 2.0;
            system[1][c] = -reduced[1][c];
            system[2][c] = reduced[0][c] / 2.0;
        }

        // Exactly one eigenvector satisfies the ellipse condition.
        for (double value : linalg::realEigenvalues(system)) {
            const auto v = linalg::eigenvector(system, value);
            if (!v) {
                continue;
            }
            const Vector3& a1 = *v;
            if (4.0 * a1[0] * a1[2] - a1[1] * a1[1] > 0.0) {
                const Vector3 a2 = linalg::multiply(t, a1);
                return Conic{ a1[0], a1[1], a1[2], a2[0], a2[1], a2[2] };
            }
        }
        return std::nullopt;
    }

    //! Converts a conic known to satisfy 4ac - b^2 > 0 into centre, axes and rotation.
    std::optional<geometry::Ellipse> toEllipse(Conic k)
    {
        // Make the quadratic form positive definite.
        if (k.a < 0.0) {
            k = { -k.a, -k.b, -k.c, -k.d, -k.e, -k.f };
        }
        const double determinant = 4.0 * k.a * k.c - k.b * k.b;
        if (determinant <= 0.0) {
            return std::nullopt;
        }
        // The centre is where the gradient vanishes.
        const geometry::Vec2 center = { (k.b * k.e - 2.0 * k.c * k.d) / determinant,
                                        (k.b * k.d - 2.0 * k.a * k.e) / determinant };
        // Value of the conic at the centre. It is negative for a real ellipse.
        const double atCenter = k.f + (k.d * center.x + k.e * center.y) / 2.0;
        if (atCenter >= 0.0) {
            return std::nullopt;
        }
        // Eigenvalues of [[a, b/2], [b/2, c]]. The smaller one belongs to the major axis.
        const double mean = (k.a + k.c) / 2.0;
        const double spread = std::hypot((k.a - k.c) / 2.0, k.b / 2.0);
        const double smaller = mean - spread;
        const double larger = mean + spread;
        if (smaller <= 0.0) {
            return std::nullopt;
        }
        // atan2 gives the direction of the larger eigenvalue (the minor axis).
        const double rotation = 0.5 * std::atan2(k.b, k.a - k.c) + geometry::pi / 2.0;

        return geometry::Ellipse{ center,
                                  std::sqrt(-atCenter / smaller),
                                  std::sqrt(-atCenter / larger),
                                  rotation };
    }
}

namespace ellipsefit
{
    std::optional<geometry::Ellipse> fit(const std::vector<geometry::Vec2>& points)
    {
        if (points.size() < minimumPoints) {
            return std::nullopt;
        }
        const pointset::Normalized set = pointset::normalize(points);
        if (pointset::isCollinear(set)) {
            return std::nullopt;
        }
        const auto conic = fitConic(set.points);
        if (!conic) {
            return std::nullopt;
        }
        auto ellipse = toEllipse(*conic);
        if (!ellipse) {
            return std::nullopt;
        }
        // Reject degenerate results, such as the extremely long and thin ellipses that
        // approximate a pair of parallel lines. Limits are relative to the spread of the data.
        static const double largestAxis = 100.0;
        static const double smallestAxis = 1e-3;
        if (!(ellipse->semiMajor < largestAxis && ellipse->semiMinor > smallestAxis)) {
            return std::nullopt;
        }
        ellipse->center = set.toOriginal(ellipse->center);
        ellipse->semiMajor *= set.scale;
        ellipse->semiMinor *= set.scale;
        return ellipse;
    }
}
