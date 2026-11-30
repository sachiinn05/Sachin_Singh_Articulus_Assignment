#include "CircleFit.h"

#include <cmath>

#include "LinearAlgebra.h"
#include "PointSet.h"

namespace circlefit
{
    std::optional<geometry::Circle> fitAlgebraic(const std::vector<geometry::Vec2>& points)
    {
        if (points.size() < minimumPoints) {
            return std::nullopt;
        }
        const pointset::Normalized set = pointset::normalize(points);
        if (pointset::isCollinear(set)) {
            return std::nullopt;
        }

        // A circle is F(x, y) = A z + B x + C y + D = 0 with z = x^2 + y^2. Taubin's method
        // minimises the sum of F^2 subject to the mean of |grad F|^2 being one. With the
        // points centred, the best D is -A * mean(z), and substituting
        //     w = (z - mean(z)) / (2 sqrt(mean(z))),   A' = 2 sqrt(mean(z)) A
        // turns the constraint into A'^2 + B^2 + C^2 = 1. The solution (A', B, C) is then
        // the eigenvector of the smallest eigenvalue of the scatter matrix of (w, x, y).
        // Normalization makes mean(z) equal to one.
        const double meanZ = 1.0;
        const double wScale = 2.0 * std::sqrt(meanZ);

        linalg::Matrix3 scatter{};
        for (const geometry::Vec2& p : set.points) {
            const linalg::Vector3 row = { (p.x * p.x + p.y * p.y - meanZ) / wScale, p.x, p.y };
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    scatter[r][c] += row[r] * row[c];
                }
            }
        }

        const linalg::Vector3 solution = linalg::symmetricEigen(scatter).vectors[0];
        const double a = solution[0] / wScale;
        const double b = solution[1];
        const double c = solution[2];
        const double d = -a * meanZ;

        // A vanishing A means the best "circle" is a straight line.
        static const double smallestCurvature = 1e-9;
        if (std::abs(a) < smallestCurvature) {
            return std::nullopt;
        }

        const geometry::Vec2 center = { -b / (2.0 * a), -c / (2.0 * a) };
        const double radius = std::sqrt(b * b + c * c - 4.0 * a * d) / (2.0 * std::abs(a));
        return geometry::Circle{ set.toOriginal(center), radius * set.scale };
    }

    geometry::Circle refineGeometric(const std::vector<geometry::Vec2>& points,
                                     const geometry::Circle& initial)
    {
        static const int maxIterations = 100;
        static const double convergedStep = 1e-10;
        static const double initialDamping = 1e-3;
        static const double dampingFactor = 10.0;
        static const double maxDamping = 1e12;

        geometry::Circle best = initial;
        double bestError = squaredError(points, best);
        double damping = initialDamping;

        for (int iteration = 0; iteration < maxIterations && damping < maxDamping; ++iteration) {
            // Normal equations J^T J step = -J^T e for the residuals
            // e_i = |p_i - centre| - radius in the unknowns (centre x, centre y, radius).
            linalg::Matrix3 jtj{};
            linalg::Vector3 negativeGradient{};
            for (const geometry::Vec2& p : points) {
                const double d = geometry::distance(p, best.center);
                // The derivative with respect to the centre is undefined at the centre.
                const geometry::Vec2 toPoint =
                    d > 0.0 ? (p - best.center) * (1.0 / d) : geometry::Vec2{ 0.0, 0.0 };
                const linalg::Vector3 jacobian = { -toPoint.x, -toPoint.y, -1.0 };
                const double residual = d - best.radius;
                for (int r = 0; r < 3; ++r) {
                    negativeGradient[r] -= jacobian[r] * residual;
                    for (int c = 0; c < 3; ++c) {
                        jtj[r][c] += jacobian[r] * jacobian[c];
                    }
                }
            }
            for (int i = 0; i < 3; ++i) {
                jtj[i][i] *= 1.0 + damping;
            }

            const auto step = linalg::solve(jtj, negativeGradient);
            if (!step) {
                damping *= dampingFactor;
                continue;
            }
            const geometry::Circle candidate = {
                { best.center.x + (*step)[0], best.center.y + (*step)[1] },
                best.radius + (*step)[2]
            };
            const double candidateError = squaredError(points, candidate);
            if (candidate.radius > 0.0 && candidateError <= bestError) {
                best = candidate;
                bestError = candidateError;
                damping /= dampingFactor;
                if (std::sqrt(linalg::dot(*step, *step)) < convergedStep) {
                    break;
                }
            } else {
                damping *= dampingFactor;
            }
        }
        return best;
    }

    std::optional<geometry::Circle> fit(const std::vector<geometry::Vec2>& points)
    {
        const auto estimate = fitAlgebraic(points);
        if (!estimate) {
            return std::nullopt;
        }
        return refineGeometric(points, *estimate);
    }

    double squaredError(const std::vector<geometry::Vec2>& points, const geometry::Circle& circle)
    {
        double sum = 0.0;
        for (const geometry::Vec2& p : points) {
            const double residual = geometry::distance(p, circle.center) - circle.radius;
            sum += residual * residual;
        }
        return sum;
    }
}
