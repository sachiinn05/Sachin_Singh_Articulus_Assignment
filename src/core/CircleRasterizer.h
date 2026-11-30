#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <optional>
#include <vector>

#include "Geometry.h"
#include "Grid.h"

//! Selection of the grid points that represent a circle. All values are in grid units.
namespace rasterizer
{
    //! What it means for a grid point to "nearest represent" a circle.
    enum class Mode
    {
        //! For every grid line crossed by the circle, the point on that line closest to the
        //! crossing. Produces a thin, connected outline.
        Thin,
        //! Every point whose distance to the circle is at most bandHalfWidth.
        //! Produces a thicker outline, like the example figure of the assignment.
        Band
    };

    //! Half width of the annulus used by Mode::Band, in grid units.
    const double bandHalfWidth = 0.6;

    //! Grid points representing the circle, without duplicates. Only points inside the grid
    //! are returned.
    std::vector<GridIndex> rasterize(const geometry::Circle& circle, const Grid& grid, Mode mode);

    //! The smallest and largest distance from a centre to a set of points.
    struct RadiusRange
    {
        double inner;
        double outer;
    };

    //! Radii of the tightest annulus around "center" containing every given point,
    //! or nothing if there are no points.
    std::optional<RadiusRange> enclosingRadii(const geometry::Vec2& center,
                                              const std::vector<GridIndex>& points);
}

#endif // CircleRasterizer_h
