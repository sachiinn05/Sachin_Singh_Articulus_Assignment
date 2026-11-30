#ifndef Grid_h
#define Grid_h

#include <vector>

#include "Geometry.h"

//! Integer address of a grid point.
struct GridIndex
{
    int column;
    int row;
};

//! A rectangular lattice of points, each of which is either highlighted or not.
//!
//! The grid defines its own logical coordinate system: neighbouring points are exactly one
//! unit apart and the point with index (column, row) is located at (column, row).
//! The grid knows nothing about windows or pixels.
class Grid
{
public:
    //! Create a grid with no highlighted points.
    Grid(int columns, int rows);

    int columns() const { return _columns; }
    int rows() const { return _rows; }

    //! True if the index addresses a point of this grid.
    bool contains(const GridIndex& index) const;
    //! True if the point is highlighted. The index must be inside the grid.
    bool isHighlighted(const GridIndex& index) const;
    //! Highlight or clear a point. Indices outside the grid are ignored.
    void setHighlighted(const GridIndex& index, bool highlighted);
    //! Invert the state of a point. Indices outside the grid are ignored.
    void toggle(const GridIndex& index);
    //! Clear every point.
    void reset();

    //! Logical positions of all highlighted points.
    std::vector<geometry::Vec2> highlightedPositions() const;

    //! Logical position of a grid point.
    static geometry::Vec2 positionOf(const GridIndex& index);
    //! Index of the lattice point closest to a position. The result may be outside the grid.
    static GridIndex nearestIndex(const geometry::Vec2& position);

private:
    std::size_t offsetOf(const GridIndex& index) const;

    int _columns;
    int _rows;
    std::vector<bool> _highlighted;
};

#endif // Grid_h
