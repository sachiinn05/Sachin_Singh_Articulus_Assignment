#include "Grid.h"

#include <algorithm>
#include <cmath>

Grid::Grid(int columns, int rows)
: _columns(columns)
, _rows(rows)
, _highlighted(static_cast<std::size_t>(columns) * rows, false)
{
}

bool Grid::contains(const GridIndex& index) const
{
    return index.column >= 0 && index.column < _columns && index.row >= 0 && index.row < _rows;
}

bool Grid::isHighlighted(const GridIndex& index) const
{
    return _highlighted[offsetOf(index)];
}

void Grid::setHighlighted(const GridIndex& index, bool highlighted)
{
    if (contains(index)) {
        _highlighted[offsetOf(index)] = highlighted;
    }
}

void Grid::toggle(const GridIndex& index)
{
    if (contains(index)) {
        setHighlighted(index, !isHighlighted(index));
    }
}

void Grid::reset()
{
    std::fill(_highlighted.begin(), _highlighted.end(), false);
}

std::vector<geometry::Vec2> Grid::highlightedPositions() const
{
    std::vector<geometry::Vec2> positions;
    for (int row = 0; row < _rows; ++row) {
        for (int column = 0; column < _columns; ++column) {
            if (isHighlighted({ column, row })) {
                positions.push_back(positionOf({ column, row }));
            }
        }
    }
    return positions;
}

geometry::Vec2 Grid::positionOf(const GridIndex& index)
{
    return { static_cast<double>(index.column), static_cast<double>(index.row) };
}

GridIndex Grid::nearestIndex(const geometry::Vec2& position)
{
    return { static_cast<int>(std::lround(position.x)), static_cast<int>(std::lround(position.y)) };
}

std::size_t Grid::offsetOf(const GridIndex& index) const
{
    return static_cast<std::size_t>(index.row) * _columns + index.column;
}
