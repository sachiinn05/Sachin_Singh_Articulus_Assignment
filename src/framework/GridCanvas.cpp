#include "GridCanvas.h"

#include <algorithm>

namespace
{
    const int gridColumns = 20;
    const int gridRows = 20;
    //! Empty border around the grid, in grid units.
    const double margin = 1.0;
    //! Diameter of a grid point, as a fraction of the grid spacing.
    const double pointFraction = 0.42;

    const Color idleColor = { 190, 190, 190 };
    const Color highlightColor = { 0, 0, 255 };
}

GridCanvas::GridCanvas()
: _grid(gridColumns, gridRows)
{
}

void GridCanvas::display()
{
    clear();
    drawGrid();
    drawOverlay();
    swapBuffers();
}

geometry::Vec2 GridCanvas::toGrid(int x, int y) const
{
    const geometry::Vec2 pixel = { static_cast<double>(x), static_cast<double>(y) };
    return (pixel - origin()) * (1.0 / spacing());
}

geometry::Vec2 GridCanvas::toPixels(const geometry::Vec2& gridPosition) const
{
    return gridPosition * spacing() + origin();
}

geometry::Circle GridCanvas::toPixels(const geometry::Circle& circle) const
{
    return { toPixels(circle.center), circle.radius * spacing() };
}

geometry::Ellipse GridCanvas::toPixels(const geometry::Ellipse& ellipse) const
{
    return { toPixels(ellipse.center),
             ellipse.semiMajor * spacing(),
             ellipse.semiMinor * spacing(),
             ellipse.rotation };
}

double GridCanvas::spacing() const
{
    const double horizontal = width() / (_grid.columns() - 1 + 2.0 * margin);
    const double vertical = height() / (_grid.rows() - 1 + 2.0 * margin);
    // Never zero, so that toGrid() stays defined for a collapsed window.
    return std::max(1.0, std::min(horizontal, vertical));
}

geometry::Vec2 GridCanvas::origin() const
{
    const double s = spacing();
    return { (width() - (_grid.columns() - 1) * s) / 2.0,
             (height() - (_grid.rows() - 1) * s) / 2.0 };
}

void GridCanvas::drawGrid()
{
    const double diameter = pointFraction * spacing();
    for (int row = 0; row < _grid.rows(); ++row) {
        for (int column = 0; column < _grid.columns(); ++column) {
            const GridIndex index = { column, row };
            drawPoint(toPixels(Grid::positionOf(index)), diameter,
                      _grid.isHighlighted(index) ? highlightColor : idleColor);
        }
    }
}
