#ifndef TRIANGLE_H
#define TRIANGLE_H

#include "hittable.h"
#include "vec3.h"
#include "ray.h"
#include "interval.h"
#include "supportheader.h"
#include "aabb.h"

/**
 * @author Prakeerth Regunath
 */

class triangle : public hittable {
  public:
        // Simple triangle with flat normal (no per-vertex UVs/normals)
        triangle(const point3& v0, const point3& v1, const point3& v2, 
                         shared_ptr<material> mat)
            : v0(v0), v1(v1), v2(v2), mat(mat), has_uvs(false), has_vertex_normals(false) {
                normal = unit_vector(cross(v1 - v0, v2 - v0));
        
                // Calculate bounding box
                bbox = aabb(v0, v1);
                bbox = aabb(bbox, aabb(v2, v2));
        }

        // Triangle with per-vertex UVs and/or per-vertex normals. Pass uvZ as (u,v,0).
        triangle(const point3& v0, const point3& v1, const point3& v2,
                         const vec3& uv0, const vec3& uv1, const vec3& uv2,
                         const vec3& n0, const vec3& n1, const vec3& n2,
                         shared_ptr<material> mat)
            : v0(v0), v1(v1), v2(v2), uv0(uv0), uv1(uv1), uv2(uv2),
                n0(n0), n1(n1), n2(n2), mat(mat), has_uvs(true), has_vertex_normals(true) {
                // If vertex normals are degenerate, fallback to geometric normal
                normal = unit_vector(cross(v1 - v0, v2 - v0));

                // Calculate bounding box
                bbox = aabb(v0, v1);
                bbox = aabb(bbox, aabb(v2, v2));
        }

    bool hit(const ray& r, interval ray_t, hit_record& rec) const override {
        // Möller–Trumbore intersection algorithm
        vec3 edge1 = v1 - v0;
        vec3 edge2 = v2 - v0;
        vec3 h = cross(r.direction(), edge2);
        double a = dot(edge1, h);
        
        if (a > -1e-8 && a < 1e-8)
            return false;    // Ray is parallel to triangle
            
        double f = 1.0 / a;
        vec3 s = r.origin() - v0;
        double bu = f * dot(s, h);
        
        if (bu < 0.0 || bu > 1.0)
            return false;
            
        vec3 q = cross(s, edge1);
        double bv = f * dot(r.direction(), q);
        
        if (bv < 0.0 || bu + bv > 1.0)
            return false;
            
        double t = f * dot(edge2, q);
        
        if (!ray_t.surrounds(t))
            return false;
            
        rec.t = t;
        rec.p = r.at(t);
        rec.mat_ptr = mat;

        // Interpolate texture coordinates (if present). Otherwise store barycentric coords.
        if (has_uvs) {
            double w0 = 1.0 - bu - bv;
            double tu = w0 * uv0.x() + bu * uv1.x() + bv * uv2.x();
            double tv = w0 * uv0.y() + bu * uv1.y() + bv * uv2.y();
            rec.u = tu;
            rec.v = tv;
        } else {
            rec.u = bu;
            rec.v = bv;
        }

        // Interpolate normals if per-vertex normals are available, otherwise use geometric normal
        if (has_vertex_normals) {
            double w0 = 1.0 - bu - bv;
            vec3 interp = unit_vector(w0 * n0 + bu * n1 + bv * n2);
            rec.set_face_normal(r, interp);
        } else {
            rec.set_face_normal(r, normal);
        }
        
        return true;
    }

    aabb bounding_box() const override {
        return bbox;
    }

  private:
    point3 v0, v1, v2;
    vec3 normal;
    shared_ptr<material> mat;
    aabb bbox;
        // Attributes (optional)
        bool has_uvs = false;
        bool has_vertex_normals = false;
        vec3 uv0{0,0,0}, uv1{0,0,0}, uv2{0,0,0};
        vec3 n0{0,0,1}, n1{0,0,1}, n2{0,0,1};
};

#endif