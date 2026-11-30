#ifndef GridCanvas_h
#define GridCanvas_h

#include "Canvas.h"
#include "Grid.h"

//! A canvas showing a grid of points. It is the only place where the grid's logical
//! coordinates are converted to pixels and back, so that everything else can work purely
//! in grid units. The same scale is used on both axes, so circles stay circular when the
//! window is resized, and shapes stored in grid units follow the window.
class GridCanvas : public Canvas
{
public:
    //! Clear the window, draw the grid, then the overlay of the derived class.
    void display() override;

protected:
    GridCanvas();

    Grid& grid() { return _grid; }

    //! Draw shapes on top of the grid. Called once per frame.
    virtual void drawOverlay() = 0;

    geometry::Vec2 toGrid(int x, int y) const;
    geometry::Vec2 toPixels(const geometry::Vec2& gridPosition) const;
    geometry::Circle toPixels(const geometry::Circle& circle) const;
    geometry::Ellipse toPixels(const geometry::Ellipse& ellipse) const;

private:
    //! Length of one grid unit in pixels.
    double spacing() const;
    //! Pixel position of the grid point (0, 0).
    geometry::Vec2 origin() const;
    void drawGrid();

    Grid _grid;
};

#endif // GridCanvas_h
