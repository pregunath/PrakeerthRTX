#ifndef MOVING_SPHERE_H
#define MOVING_SPHERE_H

#include "hittable.h"
#include "vec3.h"
#include "aabb.h"

/**
 * @author Prakeerth Regunath
 */

class moving_sphere : public hittable {
  public:
    moving_sphere() {}
    moving_sphere(point3 center0, point3 center1, double time0, double time1, double r, shared_ptr<material> m)
      : center0(center0), center1(center1), time0(time0), time1(time1), radius(r), mat_ptr(m) {}

    point3 center(double time) const {
        if (time1 == time0) return center0;
        return center0 + ((time - time0) / (time1 - time0)) * (center1 - center0);
    }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        vec3 oc = r.origin() - center(r.time());
        auto a = r.direction().length_squared();
        auto half_b = dot(oc, r.direction());
        auto c = oc.length_squared() - radius*radius;

        auto discriminant = half_b*half_b - a*c;
        if (discriminant < 0) return false;
        auto sqrtd = std::sqrt(discriminant);

        // Find the nearest root in the acceptable range.
        auto root = (-half_b - sqrtd) / a;
        if (!ray_t.surrounds(root)) {
            root = (-half_b + sqrtd) / a;
            if (!ray_t.surrounds(root))
                return false;
        }

        rec.t = root;
        rec.p = r.at(rec.t);
        vec3 outward_normal = (rec.p - center(r.time())) / radius;
        rec.set_face_normal(r, outward_normal);
        rec.mat_ptr = mat_ptr;

        return true;
    }

    aabb bounding_box() const override {
        aabb box0(center0 - vec3(radius, radius, radius), center0 + vec3(radius, radius, radius));
        aabb box1(center1 - vec3(radius, radius, radius), center1 + vec3(radius, radius, radius));
        return aabb(box0, box1);
    }

  private:
    point3 center0, center1;
    double time0, time1;
    double radius;
    shared_ptr<material> mat_ptr;
};

#endif
