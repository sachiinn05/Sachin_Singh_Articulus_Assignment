#include "CircleRasterizer.h"

#include <algorithm>
#include <cmath>

namespace
{
    using geometry::Circle;
    using geometry::Vec2;

    //! The two families of grid lines.
    enum class Axis
    {
        Columns, //!< Vertical lines x = constant.
        Rows     //!< Horizontal lines y = constant.
    };

    //! Closed range of integers. It is empty when first > last.
    struct IndexRange
    {
        int first;
        int last;
    };

    //! Integers in [low, high] that are also valid indices in [0, count).
    //! Clamping happens in floating point so that huge circles cannot overflow an int.
    IndexRange clampedRange(double low, double high, int count)
    {
        const double first = std::max(std::ceil(low), 0.0);
        const double last = std::min(std::floor(high), count - 1.0);
        if (first > last) {
            return { 0, -1 };
        }
        return { static_cast<int>(first), static_cast<int>(last) };
    }

    //! Adds the grid point (along, across), expressed relative to the given line family,
    //! if it lies inside the grid.
    void addIfInside(const Grid& grid, Axis axis, int line, double across,
                     std::vector<GridIndex>& result)
    {
        const int limit = (axis == Axis::Columns) ? grid.rows() : grid.columns();
        const double rounded = std::floor(across + 0.5);
        if (rounded < 0.0 || rounded >= limit) {
            return;
        }
        const int other = static_cast<int>(rounded);
        result.push_back(axis == Axis::Columns ? GridIndex{ line, other } : GridIndex{ other, line });
    }

    //! Samples the two arcs that cross the lines of one family at 45 degrees or less to the
    //! perpendicular of those lines. For columns these are the top and bottom arcs; for rows
    //! they are the left and right arcs.
    void sampleArcs(const Circle& circle, const Grid& grid, Axis axis,
                    std::vector<GridIndex>& result)
    {
        const bool columns = (axis == Axis::Columns);
        const double alongCenter = columns ? circle.center.x : circle.center.y;
        const double acrossCenter = columns ? circle.center.y : circle.center.x;
        const int lineCount = columns ? grid.columns() : grid.rows();

        // The arcs end where the slope reaches 45 degrees, at an offset of r / sqrt(2).
        // Going half a grid unit further makes the two line families overlap, which
        // prevents gaps where one family hands over to the other.
        const double reach = std::min(circle.radius / std::sqrt(2.0) + 0.5, circle.radius);

        const IndexRange lines = clampedRange(alongCenter - reach, alongCenter + reach, lineCount);
        for (int line = lines.first; line <= lines.last; ++line) {
            const double offset = line - alongCenter;
            const double height = std::sqrt(
                std::max(0.0, circle.radius * circle.radius - offset * offset));
            addIfInside(grid, axis, line, acrossCenter - height, result);
            addIfInside(grid, axis, line, acrossCenter + height, result);
        }
    }

    void removeDuplicates(std::vector<GridIndex>& points)
    {
        const auto before = [](const GridIndex& a, const GridIndex& b) {
            return a.row != b.row ? a.row < b.row : a.column < b.column;
        };
        const auto same = [](const GridIndex& a, const GridIndex& b) {
            return a.row == b.row && a.column == b.column;
        };
        std::sort(points.begin(), points.end(), before);
        points.erase(std::unique(points.begin(), points.end(), same), points.end());
    }

    //! True if the circle is so small that it fits between grid lines without crossing any.
    bool missesAllGridLines(const Circle& circle)
    {
        const double toColumn = std::abs(circle.center.x - std::round(circle.center.x));
        const double toRow = std::abs(circle.center.y - std::round(circle.center.y));
        return circle.radius < toColumn && circle.radius < toRow;
    }

    std::vector<GridIndex> rasterizeThin(const Circle& circle, const Grid& grid)
    {
        std::vector<GridIndex> result;
        if (missesAllGridLines(circle)) {
            // The circle lies inside one grid cell. The point closest to such a circle is
            // the one closest to its centre.
            const GridIndex nearest = Grid::nearestIndex(circle.center);
            if (grid.contains(nearest)) {
                result.push_back(nearest);
            }
            return result;
        }
        sampleArcs(circle, grid, Axis::Columns, result);
        sampleArcs(circle, grid, Axis::Rows, result);
        removeDuplicates(result);
        return result;
    }

    //! For each row, the annulus covers at most two intervals of columns: the chord of the
    //! outer disk minus the chord of the inner disk. Only those columns are visited.
    std::vector<GridIndex> rasterizeBand(const Circle& circle, const Grid& grid)
    {
        std::vector<GridIndex> result;
        const double outer = circle.radius + rasterizer::bandHalfWidth;
        const double inner = std::max(0.0, circle.radius - rasterizer::bandHalfWidth);

        const IndexRange rows =
            clampedRange(circle.center.y - outer, circle.center.y + outer, grid.rows());
        for (int row = rows.first; row <= rows.last; ++row) {
            const double dy = row - circle.center.y;
            const double outerHalf = std::sqrt(std::max(0.0, outer * outer - dy * dy));
            const auto addColumns = [&](double low, double high) {
                const IndexRange columns = clampedRange(low, high, grid.columns());
                for (int column = columns.first; column <= columns.last; ++column) {
                    result.push_back({ column, row });
                }
            };

            if (std::abs(dy) >= inner) {
                addColumns(circle.center.x - outerHalf, circle.center.x + outerHalf);
            } else {
                const double innerHalf = std::sqrt(inner * inner - dy * dy);
                addColumns(circle.center.x - outerHalf, circle.center.x - innerHalf);
                addColumns(circle.center.x + innerHalf, circle.center.x + outerHalf);
            }
        }
        removeDuplicates(result);
        return result;
    }
}

namespace rasterizer
{
    std::vector<GridIndex> rasterize(const geometry::Circle& circle, const Grid& grid, Mode mode)
    {
        return mode == Mode::Thin ? rasterizeThin(circle, grid) : rasterizeBand(circle, grid);
    }

    std::optional<RadiusRange> enclosingRadii(const geometry::Vec2& center,
                                              const std::vector<GridIndex>& points)
    {
        std::optional<RadiusRange> range;
        for (const GridIndex& point : points) {
            const double d = geometry::distance(center, Grid::positionOf(point));
            if (!range) {
                range = RadiusRange{ d, d };
            } else {
                range->inner = std::min(range->inner, d);
                range->outer = std::max(range->outer, d);
            }
        }
        return range;
    }
}
