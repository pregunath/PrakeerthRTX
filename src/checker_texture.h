#ifndef CHECKER_TEXTURE_H
#define CHECKER_TEXTURE_H

#include <memory>
#include <cmath>
#include "texture.h"
#include "color.h"

/**
 * @author Prakeerth Regunath
 */

class checker_texture : public texture {
public:
    checker_texture() {}
    
    checker_texture(std::shared_ptr<texture> _even, std::shared_ptr<texture> _odd, double scale = 1.0)
        : even(_even), odd(_odd), scale(scale) {}

    checker_texture(const color& c1, const color& c2, double scale = 1.0)
        : even(std::make_shared<solid_color>(c1)),
          odd(std::make_shared<solid_color>(c2)),
          scale(scale) {}

    virtual color value(double u, double v, const point3& p) const override {
        auto sines = sin(scale*p.x()) * sin(scale*p.y()) * sin(scale*p.z());
        if (sines < 0)
            return odd->value(u, v, p);
        else
            return even->value(u, v, p);
    }

private:
    std::shared_ptr<texture> even;
    std::shared_ptr<texture> odd;
    double scale;
};

#endif
