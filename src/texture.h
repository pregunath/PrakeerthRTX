#ifndef TEXTURE_H
#define TEXTURE_H

#include "color.h"
#include "vec3.h" 
#include "perlin.h"

/**
 * @author Prakeerth Regunath
 */

class texture {
  public:
    virtual ~texture() = default;
    virtual color value(double u, double v, const point3& p) const = 0;
};

class solid_color : public texture {
  public:
    solid_color(const color& albedo) : albedo(albedo) {}
    solid_color(double red, double green, double blue) : solid_color(color(red, green, blue)) {}

    color value(double u, double v, const point3& p) const override {
        return albedo;
    }

  private:
    color albedo;
};

class noise_texture : public texture {
  public:
    noise_texture(double scale = 1.0) : scale(scale) {}

    color value(double u, double v, const point3& p) const override {
        // Perlin-based turbulence for marble-like appearance
        double n = 0.5 * (1 + std::sin(scale * p.z() + 10 * noise.noise(p)));
        return color(n, n, n);
    }

  private:
    perlin noise;
    double scale;
};

#endif