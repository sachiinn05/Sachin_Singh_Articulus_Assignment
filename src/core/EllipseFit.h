#ifndef EllipseFit_h
#define EllipseFit_h

#include <optional>
#include <vector>

#include "Geometry.h"

//! Least squares fitting of an ellipse to a set of points.
namespace ellipsefit
{
    //! The smallest number of points that determines a general conic.
    const std::size_t minimumPoints = 5;

    //! Direct ellipse specific least squares fit (Fitzgibbon, Pilu and Fisher, 1999, in the
    //! numerically stable partitioned form of Halir and Flusser, 1998).
    //! Returns nothing for fewer than minimumPoints points, for points on a straight line,
    //! or when no usable ellipse exists.
    std::optional<geometry::Ellipse> fit(const std::vector<geometry::Vec2>& points);
}

#endif // EllipseFit_h
