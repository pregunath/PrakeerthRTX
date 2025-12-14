#ifndef QUADRIC_H
#define QUADRIC_H

#include "hittable.h"
#include "supportheader.h"
#include <cmath>

/**
 * @author Prakeerth Regunath
 */

// General quadric surface defined by:
// A x^2 + B y^2 + C z^2 + D x y + E x z + F y z + G x + H y + I z + J = 0
// User supplies a finite axis-aligned bounding box for acceleration & culling.
class quadric_surface : public hittable {
public:
    quadric_surface(double A, double B, double C,
                    double D, double E, double F,
                    double G, double H, double I, double J,
                    const aabb& bounds,
                    shared_ptr<material> mat)
        : A(A), B(B), C(C), D(D), E(E), F(F), G(G), H(H), I(I), J(J), box(bounds), mat_ptr(mat) {}

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        // Ray origin & direction
        auto ox = r.origin().x();
        auto oy = r.origin().y();
        auto oz = r.origin().z();
        auto dx = r.direction().x();
        auto dy = r.direction().y();
        auto dz = r.direction().z();

        // Coefficients for quadratic a2 t^2 + a1 t + a0 = 0
        double a2 = A*dx*dx + B*dy*dy + C*dz*dz + D*dx*dy + E*dx*dz + F*dy*dz;
        double a1 = 2*A*ox*dx + 2*B*oy*dy + 2*C*oz*dz
                  + D*(ox*dy + oy*dx) + E*(ox*dz + oz*dx) + F*(oy*dz + oz*dy)
                  + G*dx + H*dy + I*dz;
        double a0 = A*ox*ox + B*oy*oy + C*oz*oz + D*ox*oy + E*ox*oz + F*oy*oz + G*ox + H*oy + I*oz + J;

        // Handle degeneracy: if a2 ~ 0 treat as linear
        const double eps = 1e-12;
        double t_candidate = infinity;
        if (std::fabs(a2) < eps) {
            if (std::fabs(a1) < eps) return false; // No intersection
            double t = -a0 / a1;
            if (!ray_t.surrounds(t)) return false;
            t_candidate = t;
        } else {
            double disc = a1*a1 - 4*a2*a0;
            if (disc < 0) return false;
            double sqrt_disc = std::sqrt(disc);
            double t0 = (-a1 - sqrt_disc) / (2*a2);
            double t1 = (-a1 + sqrt_disc) / (2*a2);
            if (t0 > t1) std::swap(t0, t1);
            // Pick nearest valid t in interval
            if (ray_t.surrounds(t0)) t_candidate = t0; else if (ray_t.surrounds(t1)) t_candidate = t1; else return false;
        }

        point3 p = r.at(t_candidate);
        if (!point_in_box(p)) return false; // Outside user-supplied bounds

        rec.t = t_candidate;
        rec.p = p;
        rec.mat_ptr = mat_ptr;

        // Gradient (normal) of quadric at point
        double nx = 2*A*p.x() + D*p.y() + E*p.z() + G;
        double ny = 2*B*p.y() + D*p.x() + F*p.z() + H;
        double nz = 2*C*p.z() + E*p.x() + F*p.y() + I;
        vec3 outward_normal(nx, ny, nz);
        if (outward_normal.near_zero()) outward_normal = vec3(0,1,0);
        rec.set_face_normal(r, unit_vector(outward_normal));

        // Simple UV mapping: project to bounding box
        rec.u = (p.x() - box.x.min) / (box.x.max - box.x.min);
        rec.v = (p.y() - box.y.min) / (box.y.max - box.y.min);
        return true;
    }

    aabb bounding_box() const override { return box; }

private:
    double A,B,C,D,E,F,G,H,I,J;
    aabb box;
    shared_ptr<material> mat_ptr;

    bool point_in_box(const point3& p) const {
        return p.x() >= box.x.min && p.x() <= box.x.max &&
               p.y() >= box.y.min && p.y() <= box.y.max &&
               p.z() >= box.z.min && p.z() <= box.z.max;
    }
};

// Convenience factory for an axis-aligned ellipsoid centered at c with radii rx, ry, rz:
// (x-cx)^2/rx^2 + (y-cy)^2/ry^2 + (z-cz)^2/rz^2 - 1 = 0
// Expands to A=1/rx^2 etc. Bounding box tightly fits the ellipsoid.
inline shared_ptr<quadric_surface> make_ellipsoid(const point3& c, double rx, double ry, double rz, shared_ptr<material> m) {
    double A = 1.0/(rx*rx);
    double B = 1.0/(ry*ry);
    double C = 1.0/(rz*rz);
    double D=0, E=0, F=0; // no cross terms
    double G = -2*A*c.x();
    double H = -2*B*c.y();
    double I = -2*C*c.z();
    double J = A*c.x()*c.x() + B*c.y()*c.y() + C*c.z()*c.z() - 1.0;
    aabb bounds(point3(c.x()-rx, c.y()-ry, c.z()-rz), point3(c.x()+rx, c.y()+ry, c.z()+rz));
    return make_shared<quadric_surface>(A,B,C,D,E,F,G,H,I,J,bounds,m);
}

#endif
