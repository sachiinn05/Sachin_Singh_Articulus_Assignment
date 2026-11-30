#include "LinearAlgebra.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Geometry.h"

namespace
{
    //! Values smaller than this, relative to the size of the matrix, are treated as zero.
    const double relativeTolerance = 1e-12;

    double largestMagnitude(const linalg::Matrix3& m)
    {
        double largest = 0.0;
        for (const auto& row : m) {
            for (double value : row) {
                largest = std::max(largest, std::abs(value));
            }
        }
        return largest;
    }

    //! One Jacobi rotation in the (p, q) plane, chosen to make a[p][q] zero.
    //! The same rotation is accumulated into v, whose columns become the eigenvectors.
    void jacobiRotate(linalg::Matrix3& a, linalg::Matrix3& v, int p, int q)
    {
        const double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
        const double t = std::copysign(1.0, theta) / (std::abs(theta) + std::hypot(theta, 1.0));
        const double c = 1.0 / std::hypot(t, 1.0);
        const double s = t * c;

        linalg::Matrix3 j = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
        j[p][p] = c;
        j[q][q] = c;
        j[p][q] = s;
        j[q][p] = -s;

        a = linalg::multiply(linalg::transpose(j), linalg::multiply(a, j));
        v = linalg::multiply(v, j);
    }
}

namespace linalg
{
    Matrix3 transpose(const Matrix3& m)
    {
        Matrix3 result{};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                result[r][c] = m[c][r];
            }
        }
        return result;
    }

    Matrix3 multiply(const Matrix3& a, const Matrix3& b)
    {
        Matrix3 result{};
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                for (int k = 0; k < 3; ++k) {
                    result[r][c] += a[r][k] * b[k][c];
                }
            }
        }
        return result;
    }

    Vector3 multiply(const Matrix3& m, const Vector3& v)
    {
        return { dot(m[0], v), dot(m[1], v), dot(m[2], v) };
    }

    double dot(const Vector3& a, const Vector3& b)
    {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }

    Vector3 cross(const Vector3& a, const Vector3& b)
    {
        return { a[1] * b[2] - a[2] * b[1],
                 a[2] * b[0] - a[0] * b[2],
                 a[0] * b[1] - a[1] * b[0] };
    }

    std::optional<Vector3> solve(Matrix3 m, Vector3 rhs)
    {
        const double smallestPivot = relativeTolerance * largestMagnitude(m);
        for (int column = 0; column < 3; ++column) {
            int pivot = column;
            for (int row = column + 1; row < 3; ++row) {
                if (std::abs(m[row][column]) > std::abs(m[pivot][column])) {
                    pivot = row;
                }
            }
            if (std::abs(m[pivot][column]) <= smallestPivot) {
                return std::nullopt;
            }
            std::swap(m[column], m[pivot]);
            std::swap(rhs[column], rhs[pivot]);

            for (int row = column + 1; row < 3; ++row) {
                const double factor = m[row][column] / m[column][column];
                for (int k = column; k < 3; ++k) {
                    m[row][k] -= factor * m[column][k];
                }
                rhs[row] -= factor * rhs[column];
            }
        }

        Vector3 x{};
        for (int row = 2; row >= 0; --row) {
            double sum = rhs[row];
            for (int k = row + 1; k < 3; ++k) {
                sum -= m[row][k] * x[k];
            }
            x[row] = sum / m[row][row];
        }
        return x;
    }

    EigenSystem symmetricEigen(Matrix3 m)
    {
        static const int maxSweeps = 50;
        static const std::array<std::pair<int, int>, 3> planes = { { { 0, 1 }, { 0, 2 }, { 1, 2 } } };

        Matrix3 v = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
        const double negligible = relativeTolerance * largestMagnitude(m);
        for (int sweep = 0; sweep < maxSweeps; ++sweep) {
            bool rotated = false;
            for (const auto& plane : planes) {
                if (std::abs(m[plane.first][plane.second]) > negligible) {
                    jacobiRotate(m, v, plane.first, plane.second);
                    rotated = true;
                }
            }
            if (!rotated) {
                break;
            }
        }

        std::array<int, 3> order = { 0, 1, 2 };
        std::sort(order.begin(), order.end(), [&m](int a, int b) { return m[a][a] < m[b][b]; });

        EigenSystem result{};
        for (int i = 0; i < 3; ++i) {
            const int source = order[i];
            result.values[i] = m[source][source];
            result.vectors[i] = { v[0][source], v[1][source], v[2][source] };
        }
        return result;
    }

    std::vector<double> realEigenvalues(const Matrix3& m)
    {
        // Characteristic polynomial: x^3 - trace x^2 + minors x - determinant = 0.
        const double trace = m[0][0] + m[1][1] + m[2][2];
        const double minors = m[0][0] * m[1][1] - m[0][1] * m[1][0]
                            + m[0][0] * m[2][2] - m[0][2] * m[2][0]
                            + m[1][1] * m[2][2] - m[1][2] * m[2][1];
        const double determinant = dot(m[0], cross(m[1], m[2]));

        // Substituting x = t + trace / 3 gives the depressed cubic t^3 + p t + q = 0.
        const double shift = trace / 3.0;
        const double p = minors - trace * shift;
        const double q = -2.0 * shift * shift * shift + shift * minors - determinant;
        const double discriminant = q * q / 4.0 + p * p * p / 27.0;
        const double scale = std::pow(largestMagnitude(m), 6);

        if (discriminant > relativeTolerance * scale) {
            // One real root (Cardano).
            const double root = std::sqrt(discriminant);
            return { std::cbrt(-q / 2.0 + root) + std::cbrt(-q / 2.0 - root) + shift };
        }
        if (p >= 0.0) {
            return { shift }; // Triple root.
        }
        // Three real roots (trigonometric form).
        const double amplitude = 2.0 * std::sqrt(-p / 3.0);
        const double cosine = std::max(-1.0, std::min(1.0, 3.0 * q / (p * amplitude)));
        const double angle = std::acos(cosine) / 3.0;
        std::vector<double> roots;
        for (int k = 0; k < 3; ++k) {
            roots.push_back(amplitude * std::cos(angle - 2.0 * geometry::pi * k / 3.0) + shift);
        }
        return roots;
    }

    std::optional<Vector3> eigenvector(const Matrix3& m, double value)
    {
        Matrix3 shifted = m;
        for (int i = 0; i < 3; ++i) {
            shifted[i][i] -= value;
        }
        // The null vector is orthogonal to every row. The cross product of the most
        // independent pair of rows is the best conditioned estimate of it.
        Vector3 best{};
        double bestLength = 0.0;
        for (int i = 0; i < 3; ++i) {
            const Vector3 candidate = cross(shifted[i], shifted[(i + 1) % 3]);
            const double length = std::sqrt(dot(candidate, candidate));
            if (length > bestLength) {
                best = candidate;
                bestLength = length;
            }
        }
        const double size = largestMagnitude(m);
        if (bestLength <= relativeTolerance * size * size) {
            return std::nullopt;
        }
        return Vector3{ best[0] / bestLength, best[1] / bestLength, best[2] / bestLength };
    }
}
