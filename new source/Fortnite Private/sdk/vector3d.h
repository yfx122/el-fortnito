#pragma once

#include <algorithm>
#include <cmath>
#include <vector>



struct Vector3d {
    double x = 0, y = 0, z = 0;

    Vector3d() = default;
    Vector3d(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    Vector3d operator+(const Vector3d& o) const { return { x + o.x, y + o.y, z + o.z }; }
    Vector3d operator-(const Vector3d& o) const { return { x - o.x, y - o.y, z - o.z }; }
    Vector3d operator*(double s) const { return { x * s, y * s, z * s }; }
    Vector3d operator/(double s) const { return { x / s, y / s, z / s }; }
    Vector3d& operator+=(const Vector3d& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vector3d& operator-=(const Vector3d& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }

    double dot(const Vector3d& o) const { return x * o.x + y * o.y + z * o.z; }
    Vector3d cross(const Vector3d& o) const {
        return { y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x };
    }
    double length() const { return std::sqrt(x * x + y * y + z * z); }
    double length_squared() const { return x * x + y * y + z * z; }
    double distance(const Vector3d& o) const { return (*this - o).length(); }
    Vector3d normalized() const {
        const double len = length();
        return len > 0.0 ? (*this) / len : Vector3d{};
    }
    bool is_finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

inline Vector3d operator*(double s, const Vector3d& v) { return v * s; }
inline Vector3d lerp(const Vector3d& a, const Vector3d& b, double t) { return a + (b - a) * t; }



struct ChineseHat {
    Vector3d apex;
    Vector3d rim_center;
    std::vector<Vector3d> rim; 
    std::vector<Vector3d> mid; 
};

inline ChineseHat make_chinese_hat(const Vector3d& head,
                                   double rim_radius = 22.0,
                                   double apex_height = 11.0,
                                   double rim_lift = 11.0,
                                   int segments = 24,
                                   double spin_phase = 0.0)
{
    ChineseHat hat;
    hat.rim_center = { head.x, head.y, head.z + rim_lift };
    hat.apex = { head.x, head.y, head.z + rim_lift + apex_height };
    hat.rim.reserve(static_cast<size_t>(segments));
    hat.mid.reserve(static_cast<size_t>(segments));
    for (int i = 0; i < segments; ++i) {
        const double ang = spin_phase + 6.283185307179586 * static_cast<double>(i) / static_cast<double>(segments);
        const double c = std::cos(ang), s = std::sin(ang);
        hat.rim.push_back({ hat.rim_center.x + c * rim_radius,
                            hat.rim_center.y + s * rim_radius,
                            hat.rim_center.z });
        hat.mid.push_back({ hat.rim_center.x + c * rim_radius * 0.5,
                            hat.rim_center.y + s * rim_radius * 0.5,
                            hat.rim_center.z + apex_height * 0.5 });
    }
    return hat;
}
