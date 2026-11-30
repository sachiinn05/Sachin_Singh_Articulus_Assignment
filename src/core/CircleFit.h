#ifndef CircleFit_h
#define CircleFit_h

#include <optional>
#include <vector>

#include "Geometry.h"

//! Least squares fitting of a circle to a set of points.
namespace circlefit
{
    //! The smallest number of points that determines a circle.
    const std::size_t minimumPoints = 3;

    //! Closed form algebraic fit (Taubin's method). Returns nothing for fewer than
    //! minimumPoints points or for points on a straight line.
    std::optional<geometry::Circle> fitAlgebraic(const std::vector<geometry::Vec2>& points);

    //! Starting from "initial", minimise the sum of squared distances from the points to the
    //! circle with the Levenberg-Marquardt method. The result is never worse than "initial".
    geometry::Circle refineGeometric(const std::vector<geometry::Vec2>& points,
                                     const geometry::Circle& initial);

    //! The best fit circle: an algebraic estimate followed by geometric refinement.
    std::optional<geometry::Circle> fit(const std::vector<geometry::Vec2>& points);

    //! Sum of squared distances from the points to the circle.
    double squaredError(const std::vector<geometry::Vec2>& points, const geometry::Circle& circle);
}

#endif // CircleFit_h
