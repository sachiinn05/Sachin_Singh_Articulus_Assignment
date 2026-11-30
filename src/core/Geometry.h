#ifndef Geometry_h
#define Geometry_h

#include <cmath>

//! Basic geometric types. Nothing in this namespace depends on pixels or on GLUT:
//! all values are expressed in whatever coordinate system the caller uses.
namespace geometry
{
    //! The constant pi.
    const double pi = std::acos(-1.0);

    //! A point or vector in the plane.
    struct Vec2
    {
        double x;
        double y;
    };

    inline Vec2 operator+(const Vec2& a, const Vec2& b) { return { a.x + b.x, a.y + b.y }; }
    inline Vec2 operator-(const Vec2& a, const Vec2& b) { return { a.x - b.x, a.y - b.y }; }
    inline Vec2 operator*(const Vec2& v, double s) { return { v.x * s, v.y * s }; }

    //! Euclidean distance between two points.
    inline double distance(const Vec2& a, const Vec2& b)
    {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    //! A circle given by its centre and radius.
    struct Circle
    {
        Vec2 center;
        double radius;
    };

    //! An ellipse given by its centre, semi-axis lengths and orientation.
    struct Ellipse
    {
        Vec2 center;
        double semiMajor;
        double semiMinor;
        double rotation; //!< Angle in radians from the X axis to the major axis.
    };
}

#endif // Geometry_h
