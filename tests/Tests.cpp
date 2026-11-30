//! Console tests for the GLUT independent core. The exit code is the number of failures.

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "CircleFit.h"
#include "CircleRasterizer.h"
#include "EllipseFit.h"
#include "Grid.h"

namespace
{
    using geometry::Circle;
    using geometry::Ellipse;
    using geometry::Vec2;

    //! Counts and reports failed expectations.
    class Checker
    {
    public:
        void expect(bool condition, const std::string& description)
        {
            if (!condition) {
                ++_failures;
                std::cout << "FAILED: " << description << std::endl;
            }
        }
        int failures() const { return _failures; }

    private:
        int _failures = 0;
    };

    bool near(double a, double b, double tolerance = 1e-6)
    {
        return std::abs(a - b) <= tolerance;
    }

    std::vector<Vec2> sampleEllipse(const Ellipse& e, int count, double firstAngle, double sweep)
    {
        std::vector<Vec2> points;
        for (int i = 0; i < count; ++i) {
            const double t = firstAngle + sweep * i / count;
            const double u = e.semiMajor * std::cos(t);
            const double v = e.semiMinor * std::sin(t);
            points.push_back({ e.center.x + u * std::cos(e.rotation) - v * std::sin(e.rotation),
                               e.center.y + u * std::sin(e.rotation) + v * std::cos(e.rotation) });
        }
        return points;
    }

    //! True if every point can be reached from the first through 8-neighbours.
    bool isConnected(const std::vector<GridIndex>& points)
    {
        if (points.empty()) {
            return false;
        }
        std::vector<bool> reached(points.size(), false);
        std::vector<std::size_t> pending = { 0 };
        reached[0] = true;
        std::size_t count = 1;
        while (!pending.empty()) {
            const GridIndex from = points[pending.back()];
            pending.pop_back();
            for (std::size_t i = 0; i < points.size(); ++i) {
                if (!reached[i] && std::abs(points[i].column - from.column) <= 1 &&
                    std::abs(points[i].row - from.row) <= 1) {
                    reached[i] = true;
                    pending.push_back(i);
                    ++count;
                }
            }
        }
        return count == points.size();
    }

    void testRasterizer(Checker& checker)
    {
        const Grid grid(20, 20);
        std::mt19937 random(12345);
        std::uniform_real_distribution<double> position(8.0, 11.0);
        std::uniform_real_distribution<double> radius(1.0, 7.0);

        bool allConnected = true;
        bool allClose = true;
        bool bandExact = true;
        for (int trial = 0; trial < 5000; ++trial) {
            const Circle circle = { { position(random), position(random) }, radius(random) };

            const auto thin = rasterizer::rasterize(circle, grid, rasterizer::Mode::Thin);
            allConnected = allConnected && isConnected(thin);
            for (const GridIndex& p : thin) {
                const double error = geometry::distance(circle.center, Grid::positionOf(p)) - circle.radius;
                allClose = allClose && std::abs(error) <= 0.5 + 1e-9;
            }

            // Compare the scanline implementation of the band with a brute force count.
            std::size_t expected = 0;
            for (int row = 0; row < grid.rows(); ++row) {
                for (int column = 0; column < grid.columns(); ++column) {
                    const double d = geometry::distance(circle.center, Grid::positionOf({ column, row }));
                    if (std::abs(d - circle.radius) <= rasterizer::bandHalfWidth) {
                        ++expected;
                    }
                }
            }
            const auto band = rasterizer::rasterize(circle, grid, rasterizer::Mode::Band);
            bandExact = bandExact && band.size() == expected;
        }
        checker.expect(allConnected, "thin outline is connected");
        checker.expect(allClose, "thin outline stays within half a grid unit of the circle");
        checker.expect(bandExact, "band selection matches brute force");

        const auto tiny = rasterizer::rasterize({ { 4.4, 6.6 }, 0.2 }, grid, rasterizer::Mode::Thin);
        checker.expect(tiny.size() == 1 && tiny[0].column == 4 && tiny[0].row == 7,
                       "a circle inside one cell selects the nearest point");

        for (auto mode : { rasterizer::Mode::Thin, rasterizer::Mode::Band }) {
            checker.expect(rasterizer::rasterize({ { 100.0, 100.0 }, 3.0 }, grid, mode).empty(),
                           "a circle outside the grid selects nothing");
            bool inside = true;
            for (const GridIndex& p : rasterizer::rasterize({ { 0.3, 0.7 }, 9.0 }, grid, mode)) {
                inside = inside && grid.contains(p);
            }
            checker.expect(inside, "a clipped circle selects only grid points");
        }

        checker.expect(!rasterizer::enclosingRadii({ 0.0, 0.0 }, {}), "no radii without points");
    }

    void testCircleFit(Checker& checker)
    {
        const Ellipse truth = { { 7.3, 11.8 }, 5.25, 5.25, 0.0 };
        const auto full = circlefit::fit(sampleEllipse(truth, 12, 0.1, 2.0 * geometry::pi));
        checker.expect(full && near(full->center.x, 7.3) && near(full->center.y, 11.8) &&
                       near(full->radius, 5.25), "exact circle is recovered");

        const auto arc = circlefit::fit(sampleEllipse(truth, 6, 0.0, geometry::pi / 3.0));
        checker.expect(arc && near(arc->radius, 5.25, 1e-4), "circle is recovered from a short arc");

        auto noisy = sampleEllipse(truth, 20, 0.0, geometry::pi);
        for (std::size_t i = 0; i < noisy.size(); ++i) {
            noisy[i].x += (i % 2 == 0) ? 0.2 : -0.2;
        }
        const auto estimate = circlefit::fitAlgebraic(noisy);
        const auto refined = circlefit::fit(noisy);
        checker.expect(estimate && refined &&
                       circlefit::squaredError(noisy, *refined) <=
                       circlefit::squaredError(noisy, *estimate),
                       "refinement does not increase the error");

        const auto triangle = circlefit::fit({ { 0, 0 }, { 4, 0 }, { 0, 4 } });
        checker.expect(triangle && near(triangle->center.x, 2.0) && near(triangle->center.y, 2.0),
                       "three points give their circumcircle");
        checker.expect(!circlefit::fit({ { 1, 1 }, { 2, 2 } }), "two points are rejected");
        checker.expect(!circlefit::fit({ { 1, 1 }, { 2, 2 }, { 3, 3 }, { 9, 9 } }),
                       "collinear points are rejected");
    }

    void expectEllipse(Checker& checker, const std::optional<Ellipse>& actual,
                       const Ellipse& expected, const std::string& description)
    {
        const bool matches = actual &&
            near(actual->center.x, expected.center.x, 1e-5) &&
            near(actual->center.y, expected.center.y, 1e-5) &&
            near(actual->semiMajor, expected.semiMajor, 1e-5) &&
            near(actual->semiMinor, expected.semiMinor, 1e-5) &&
            // Rotations that differ by pi describe the same ellipse.
            near(std::sin(actual->rotation - expected.rotation), 0.0, 1e-5);
        checker.expect(matches, description);
    }

    void testEllipseFit(Checker& checker)
    {
        for (double rotation : { 0.0, 0.4, geometry::pi / 4.0, geometry::pi / 2.0, 2.5 }) {
            const Ellipse truth = { { 9.2, 8.7 }, 7.0, 3.0, rotation };
            const std::string label = "ellipse with rotation " + std::to_string(rotation);
            expectEllipse(checker, ellipsefit::fit(sampleEllipse(truth, 30, 0.2, 2.0 * geometry::pi)),
                          truth, label);
            expectEllipse(checker, ellipsefit::fit(sampleEllipse(truth, 5, 0.3, 2.0 * geometry::pi)),
                          truth, label + " from five points");
        }

        const auto round = ellipsefit::fit(
            sampleEllipse({ { 10, 10 }, 4.0, 4.0, 0.0 }, 8, 0.0, 2.0 * geometry::pi));
        checker.expect(round && near(round->semiMajor, 4.0, 1e-5) && near(round->semiMinor, 4.0, 1e-5),
                       "a circle is fitted as an ellipse with equal axes");

        checker.expect(!ellipsefit::fit({ { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } }),
                       "four points are rejected");
        checker.expect(!ellipsefit::fit({ { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 }, { 4, 4 } }),
                       "collinear points are rejected");
    }
}

int main()
{
    Checker checker;
    testRasterizer(checker);
    testCircleFit(checker);
    testEllipseFit(checker);
    if (checker.failures() == 0) {
        std::cout << "All tests passed." << std::endl;
    }
    return checker.failures();
}
