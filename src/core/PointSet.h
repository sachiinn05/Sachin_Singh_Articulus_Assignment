#ifndef PointSet_h
#define PointSet_h

#include <vector>

#include "Geometry.h"

//! Operations on sets of points shared by the curve fitters.
namespace pointset
{
    //! Points translated to their centroid and scaled to a root mean square distance of
    //! one from it. Fitting in this frame keeps the matrices well conditioned.
    struct Normalized
    {
        std::vector<geometry::Vec2> points;
        geometry::Vec2 centroid;
        double scale;

        //! Map a position from the normalized frame back to the original one.
        geometry::Vec2 toOriginal(const geometry::Vec2& p) const { return p * scale + centroid; }
    };

    //! Normalize a non-empty set. If all points coincide the scale is left at one.
    Normalized normalize(const std::vector<geometry::Vec2>& points);

    //! True if the points lie on one straight line (or there are fewer than three).
    bool isCollinear(const Normalized& set);
}

#endif // PointSet_h
