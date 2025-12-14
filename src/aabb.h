#ifndef AABB_H
#define AABB_H

#include "ray.h"
#include "interval.h"
#include <algorithm>

/**
 * @author Prakeerth Regunath
 */

class aabb {
  public:
    interval x, y, z;

    aabb() {}
    aabb(const interval& ix, const interval& iy, const interval& iz)
      : x(ix), y(iy), z(iz) {}

aabb(const point3& a, const point3& b) {
    x = interval(std::min(a.x(), b.x()), std::max(a.x(), b.x()));
    y = interval(std::min(a.y(), b.y()), std::max(a.y(), b.y()));
    z = interval(std::min(a.z(), b.z()), std::max(a.z(), b.z()));
}

    aabb(const aabb& box0, const aabb& box1) {
        x = interval(box0.x, box1.x);
        y = interval(box0.y, box1.y);
        z = interval(box0.z, box1.z);
    }

    const interval& axis(int n) const {
        if (n == 0) return x;
        if (n == 1) return y;
        return z;
    }

    bool hit(const ray& r, interval ray_t) const {
        for (int a = 0; a < 3; a++) {
            auto invD = 1.0f / r.direction()[a];
            auto orig = r.origin()[a];

            auto t0 = (axis(a).min - orig) * invD;
            auto t1 = (axis(a).max - orig) * invD;

            if (invD < 0.0f) std::swap(t0, t1);

            ray_t.min = t0 > ray_t.min ? t0 : ray_t.min;
            ray_t.max = t1 < ray_t.max ? t1 : ray_t.max;
            if (ray_t.max <= ray_t.min)
                return false;
        }
        return true;
    }
};

#endif
