#pragma once
#include <cmath>

namespace gamedev {

// Описание: Двумерный вектор / точка на игровой карте
class Vec2 {
    double x_;
    double y_;

public:
    Vec2(double x = 0, double y = 0) : x_(x), y_(y) {}
    double x() const { return x_; }
    double y() const { return y_; }
    double distanceTo(const Vec2& o) const {
        return std::sqrt((x_ - o.x_) * (x_ - o.x_) + (y_ - o.y_) * (y_ - o.y_));
    }
    Vec2 plus(const Vec2& o) const { return Vec2(x_ + o.x_, y_ + o.y_); }
    Vec2 scaled(double k) const { return Vec2(x_ * k, y_ * k); }
    double lengthSquared() const { return x_ * x_ + y_ * y_; }
    bool equals(const Vec2& o, double eps = 1e-9) const {
        return std::fabs(x_ - o.x_) < eps && std::fabs(y_ - o.y_) < eps;
    }
};

}  // namespace gamedev
