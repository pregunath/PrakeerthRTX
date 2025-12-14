#ifndef CYLINDER_H
#define CYLINDER_H

#include "hittable.h"
#include "vec3.h"


/**
 * @author Prakeerth Regunath
 */


 

class cylinder : public hittable {
  public:
    cylinder(point3 center, double radius, double y_min, double y_max, shared_ptr<material> mat)
      : center(center), radius(radius), y_min(y_min), y_max(y_max), mat(mat) {}

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        vec3 oc = r.origin() - center;
        double a = r.direction().x() * r.direction().x() + r.direction().z() * r.direction().z();
        double b = 2.0 * (oc.x() * r.direction().x() + oc.z() * r.direction().z());
        double c = oc.x() * oc.x() + oc.z() * oc.z() - radius * radius;
        double disc = b*b - 4.0*a*c;

        if (disc < 0) return false;
        double sqrtd = sqrt(disc);

        // Find the nearest root that lies in the acceptable range.
        double root = (-b - sqrtd) / (2.0 * a);
        if (!ray_t.surrounds(root)) {
            root = (-b + sqrtd) / (2.0 * a);
            if (!ray_t.surrounds(root))
                return false;
        }

        // Check height
        double y = r.origin().y() + root * r.direction().y();
        if (y < y_min || y > y_max) {
            // Check the second root if the first one missed in height
             root = (-b + sqrtd) / (2.0 * a);
             if (!ray_t.surrounds(root)) return false;
             y = r.origin().y() + root * r.direction().y();
             if (y < y_min || y > y_max) return false;
        }

        rec.t = root;
        rec.p = r.at(rec.t);
        
        // Normal
        rec.normal = vec3(rec.p.x() - center.x(), 0, rec.p.z() - center.z());
        rec.normal = unit_vector(rec.normal);
        
        rec.set_face_normal(r, rec.normal);
        rec.mat_ptr = mat;
        
        // UVs (cylindrical)
        double phi = atan2(rec.normal.z(), rec.normal.x());
        rec.u = (phi + pi) / (2*pi);
        rec.v = (rec.p.y() - y_min) / (y_max - y_min);

        return true;
    }

    aabb bounding_box() const override {
        return aabb(center - vec3(radius, 0, radius), center + vec3(radius, y_max - y_min, radius));
    }

  private:
    point3 center;
    double radius;
    double y_min;
    double y_max;
    shared_ptr<material> mat;
};

#endif
