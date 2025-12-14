#ifndef MATERIAL_H
#define MATERIAL_H
#include "hittable.h"
#include "texture.h"
#include "image_texture.h"

/**
 * @author Prakeerth Regunath
 */

class material {
  public:
    virtual ~material() = default;

    virtual bool scatter(
        const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered
    ) const {
        return false;
    }

    virtual color emitted(double u, double v, const point3& p) const {
        return color(0,0,0);
    }

    // New: For more advanced lighting models
    virtual double scattering_pdf(const ray& r_in, const hit_record& rec, const ray& scattered) const {
        return 0.0;
    }
};

class lambertian : public material {
  public:
    lambertian(const color& albedo) : albedo(make_shared<solid_color>(albedo)) {}
    lambertian(shared_ptr<texture> albedo) : albedo(albedo) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        // Cosine-weighted hemisphere sampling around the normal (simple importance sampling)
        vec3 scatter_dir = rec.normal + random_unit_vector();
        if (scatter_dir.near_zero()) scatter_dir = rec.normal;
        scattered = ray(rec.p, scatter_dir, r_in.time());
        attenuation = albedo->value(rec.u, rec.v, rec.p);
        return true;
    }

    double scattering_pdf(const ray& r_in, const hit_record& rec, const ray& scattered) const override {
        auto cosine = dot(rec.normal, unit_vector(scattered.direction()));
        return cosine < 0 ? 0 : cosine/pi;
    }

  private:
    shared_ptr<texture> albedo;
};

// Add a more advanced metal material with better reflections
class advanced_metal : public material {
  public:
    advanced_metal(const color& albedo, double fuzz, double roughness = 0.1) 
      : albedo(make_shared<solid_color>(albedo)), fuzz(fuzz < 1 ? fuzz : 1), roughness(roughness) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        vec3 reflected = reflect(unit_vector(r_in.direction()), rec.normal);
        
        // Use roughness to control the reflection quality
        vec3 scattered_dir = reflected + (fuzz * roughness * random_unit_vector());
  scattered = ray(rec.p, scattered_dir, r_in.time());
        attenuation = albedo->value(rec.u, rec.v, rec.p);
        
        return (dot(scattered.direction(), rec.normal) > 0);
    }

  private:
    shared_ptr<texture> albedo;
    double fuzz;
    double roughness;
};

// Add a microfacet material for better specular highlights
class microfacet : public material {
  public:
    microfacet(const color& albedo, double roughness) 
      : albedo(make_shared<solid_color>(albedo)), roughness(roughness) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        vec3 reflected = reflect(unit_vector(r_in.direction()), rec.normal);
        
        // GGX distribution for microfacet model
        vec3 half_vector = unit_vector(reflected + random_unit_vector());
        double ndoth = dot(rec.normal, half_vector);
        double d = (roughness * roughness) / (pi * pow(ndoth * ndoth * (roughness * roughness - 1) + 1, 2));
        
        if (random_double() < d) {
            scattered = ray(rec.p, reflected);
            attenuation = albedo->value(rec.u, rec.v, rec.p);
            return true;
        }
        
        return false;
    }

  private:
    shared_ptr<texture> albedo;
    double roughness;
};

class metal : public material {
  public:
    metal(const color& albedo, double fuzz) 
      : albedo(make_shared<solid_color>(albedo)), fuzz(fuzz < 1 ? fuzz : 1) {}
    metal(shared_ptr<texture> albedo, double fuzz) : albedo(albedo), fuzz(fuzz < 1 ? fuzz : 1) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        vec3 reflected = reflect(r_in.direction(), rec.normal);
        reflected = unit_vector(reflected) + (fuzz * random_unit_vector());
  scattered = ray(rec.p, reflected, r_in.time());
        attenuation = albedo->value(rec.u, rec.v, rec.p);
        return (dot(scattered.direction(), rec.normal) > 0);
    }

  private:
    shared_ptr<texture> albedo;
    double fuzz;
};

class diffuse_light : public material {
  public:
    diffuse_light(shared_ptr<texture> emit) : emit(emit) {}
    diffuse_light(const color& albedo) : emit(make_shared<solid_color>(albedo)) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        return false;
    }

    color emitted(double u, double v, const point3& p) const {
        return emit->value(u, v, p);
    }

  private:
    shared_ptr<texture> emit;
};


class dielectric : public material {
  public:
    dielectric(double refraction_index) : refraction_index(refraction_index) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered)
    const override {
        attenuation = color(1.0, 1.0, 1.0);
        double ri = rec.front_face ? (1.0/refraction_index) : refraction_index;

        vec3 unit_direction = unit_vector(r_in.direction());
        double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta*cos_theta);

        bool cannot_refract = ri * sin_theta > 1.0;
        vec3 direction;

        if (cannot_refract || reflectance(cos_theta, ri) > random_double())
            direction = reflect(unit_direction, rec.normal);
        else
            direction = refract(unit_direction, rec.normal, ri);

    scattered = ray(rec.p, direction, r_in.time());
        return true;
    }

  private:
    // Refractive index in vacuum or air, or the ratio of the material's refractive index over
    // the refractive index of the enclosing media
    double refraction_index;

    static double reflectance(double cosine, double refraction_index) {
        // Use Schlick's approximation for reflectance.
        auto r0 = (1 - refraction_index) / (1 + refraction_index);
        r0 = r0*r0;
        return r0 + (1-r0)*std::pow((1 - cosine),5);
    }
};

// Cook-Torrance microfacet BRDF (simplified / isotropic GGX, no Fresnel tinting of diffuse term)
class cook_torrance : public material {
  public:
    cook_torrance(const color& base_color, double roughness, double metallic = 0.0, double ior = 1.5)
      : albedo(make_shared<solid_color>(base_color)), alpha(std::max(0.001, roughness)), metallic(metallic), ior(ior) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const override {
        vec3 V = unit_vector(-r_in.direction());
        if (V.near_zero()) V = rec.normal;
        // Sample half-vector H from GGX using naive cosine-weight placeholder (full importance sampling omitted for brevity)
        vec3 H = unit_vector(rec.normal + alpha * random_unit_vector());
        if (dot(H, rec.normal) < 0) H = -H;
        vec3 L = reflect(-V, H); // reflection direction
        if (dot(L, rec.normal) <= 0) {
            return false;
        }

        // Fresnel (Schlick) approximation
        double VoH = std::max(0.0, dot(V, H));
        color F0 = mix(color(0.04,0.04,0.04), albedo->value(rec.u, rec.v, rec.p), metallic);
        color F = F0 + (color(1,1,1)-F0)*std::pow(1.0 - VoH, 5.0);

        attenuation = F; // Use specular only for now; diffuse term omitted for simplicity
        scattered = ray(rec.p, L, r_in.time());
        return true;
    }

  private:
    shared_ptr<texture> albedo;
    double alpha; // roughness
    double metallic;
    double ior;

    static color mix(const color& a, const color& b, double t){ return a*(1.0-t) + b*t; }
};

// Simple subsurface scattering (BSSRDF stub). Treat as diffuse with exponential color softening.
class subsurface_diffuse : public material {
  public:
    subsurface_diffuse(const color& surface_color, double scatter_length)
      : base(surface_color), scatter_length(std::max(0.0001, scatter_length)) {}

    bool scatter(const ray& r_in, const hit_record& rec, color& attenuation, ray& scattered) const override {
        // Approximate: random diffuse direction, attenuate by exp(-1/scatter_length)
        vec3 dir = rec.normal + random_unit_vector();
        if (dir.near_zero()) dir = rec.normal;
        scattered = ray(rec.p, dir, r_in.time());
        double att = std::exp(-1.0 / scatter_length);
        attenuation = base * att;
        return true;
    }

  private:
    color base;
    double scatter_length;
};


#endif