#ifndef QUAD_H
#define QUAD_H

#include "hittable.h"
#include "vec3.h"
#include "aabb.h"
#include <memory>

/**
 * @author Prakeerth Regunath
 */

class quad : public hittable {
public:
    quad() {}

    quad(const point3& _Q, const vec3& _u, const vec3& _v, shared_ptr<material> m)
        : Q(_Q), u(_u), v(_v), mat(m) 
    {
        auto n = cross(u, v);
        normal = unit_vector(n);
        D = dot(normal, Q);
        w = n / dot(n, n);

        set_bounding_box();
    }

    virtual bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        // Solve plane intersection: dot(n, r(t)) = D
        auto denom = dot(normal, r.direction());
        if (fabs(denom) < 1e-8)
            return false;

        auto t = (D - dot(normal, r.origin())) / denom;
        if (!ray_t.contains(t))
            return false;

        point3 p = r.at(t);
        vec3 planar_hit = p - Q;
        auto alpha = dot(w, cross(planar_hit, v));
        auto beta  = dot(w, cross(u, planar_hit));

        if (!is_interior(alpha, beta, rec))
            return false;

        rec.t = t;
        rec.p = p;
        rec.mat_ptr = mat;
        rec.set_face_normal(r, normal);
        return true;
    }

    virtual aabb bounding_box() const override {
        return bbox;
    }

private:
    point3 Q;                   // corner point
    vec3 u, v;                  // edge vectors
    vec3 normal;                // plane normal
    double D;                   // plane constant
    vec3 w;                     // helper for barycentric
    std::shared_ptr<material> mat;
    aabb bbox;

    void set_bounding_box() {
        auto p1 = Q;
        auto p2 = Q + u;
        auto p3 = Q + v;
        auto p4 = Q + u + v;

        bbox = aabb(p1, p2);
        bbox = aabb(bbox, aabb(p3, p4));
    }

    bool is_interior(double a, double b, hit_record& rec) const {
        if (a < 0 || a > 1 || b < 0 || b > 1)
            return false;
        rec.u = a;
        rec.v = b;
        return true;
    }
};

#endif
