#include "PointSet.h"

#include <cmath>

namespace pointset
{
    Normalized normalize(const std::vector<geometry::Vec2>& points)
    {
        Normalized result{ {}, { 0.0, 0.0 }, 1.0 };
        for (const geometry::Vec2& p : points) {
            result.centroid = result.centroid + p;
        }
        result.centroid = result.centroid * (1.0 / points.size());

        double meanSquare = 0.0;
        for (const geometry::Vec2& p : points) {
            const geometry::Vec2 d = p - result.centroid;
            meanSquare += d.x * d.x + d.y * d.y;
        }
        meanSquare /= points.size();
        if (meanSquare > 0.0) {
            result.scale = std::sqrt(meanSquare);
        }

        result.points.reserve(points.size());
        for (const geometry::Vec2& p : points) {
            result.points.push_back((p - result.centroid) * (1.0 / result.scale));
        }
        return result;
    }

    bool isCollinear(const Normalized& set)
    {
        // The smaller eigenvalue of the 2x2 covariance matrix is the mean squared distance
        // to the best line. determinant = product of the eigenvalues, and their sum is one
        // after normalization, so a vanishing determinant means the points are on a line.
        static const double tolerance = 1e-10;
        if (set.points.size() < 3) {
            return true;
        }
        double xx = 0.0;
        double xy = 0.0;
        double yy = 0.0;
        for (const geometry::Vec2& p : set.points) {
            xx += p.x * p.x;
            xy += p.x * p.y;
            yy += p.y * p.y;
        }
        const double n = static_cast<double>(set.points.size());
        return (xx * yy - xy * xy) / (n * n) < tolerance;
    }
}
