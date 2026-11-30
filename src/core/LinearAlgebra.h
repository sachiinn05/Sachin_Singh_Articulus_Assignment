#ifndef LinearAlgebra_h
#define LinearAlgebra_h

#include <array>
#include <optional>
#include <vector>

//! The small amount of 3x3 linear algebra needed by the curve fitters.
namespace linalg
{
    using Vector3 = std::array<double, 3>;
    //! Row major: m[row][column].
    using Matrix3 = std::array<Vector3, 3>;

    Matrix3 transpose(const Matrix3& m);
    Matrix3 multiply(const Matrix3& a, const Matrix3& b);
    Vector3 multiply(const Matrix3& m, const Vector3& v);
    double dot(const Vector3& a, const Vector3& b);
    Vector3 cross(const Vector3& a, const Vector3& b);

    //! Solve m * x = rhs by Gaussian elimination with partial pivoting.
    //! Returns nothing if m is singular to working precision.
    std::optional<Vector3> solve(Matrix3 m, Vector3 rhs);

    //! Eigenvalues and unit eigenvectors; vectors[i] belongs to values[i].
    struct EigenSystem
    {
        Vector3 values;
        std::array<Vector3, 3> vectors;
    };

    //! Eigen decomposition of a symmetric matrix by Jacobi rotations.
    //! The results are sorted by increasing eigenvalue.
    EigenSystem symmetricEigen(Matrix3 m);

    //! Real eigenvalues of a general 3x3 matrix (roots of its characteristic cubic).
    std::vector<double> realEigenvalues(const Matrix3& m);

    //! A unit vector v with (m - value * I) v = 0, or nothing if no single direction
    //! can be determined.
    std::optional<Vector3> eigenvector(const Matrix3& m, double value);
}

#endif // LinearAlgebra_h
