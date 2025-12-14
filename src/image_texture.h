#ifndef IMAGE_TEXTURE_H
#define IMAGE_TEXTURE_H

#include "stb_image.h"
#include "texture.h"
#include "color.h"
#include "vec3.h"  // For point3
#include <string>
#include <iostream>
#include <memory>
#include <algorithm>

/**
 * @author Prakeerth Regunath
 */



class image_texture : public texture {
public:
    image_texture() : data(nullptr), width(0), height(0), channels(0) {}
    
    image_texture(const std::string& filename) : data(nullptr), width(0), height(0), channels(0) {
        load_texture(filename);
    }
    
    ~image_texture() {
        if (data) {
            stbi_image_free(data);
        }
    }
    
    virtual color value(double u, double v, const point3& p) const override {
        // If no image data, return a default color
        if (!data) {
            return color(1, 0, 1); // Magenta for missing texture
        }
        
        // Clamp texture coordinates to [0,1] x [0,1]
        u = std::clamp(u, 0.0, 1.0);
        v = 1.0 - std::clamp(v, 0.0, 1.0);  // Flip V to image coordinates
        
        // Bilinear Interpolation
        double px = u * (width - 1);
        double py = v * (height - 1);
        
        int x0 = static_cast<int>(px);
        int y0 = static_cast<int>(py);
        int x1 = std::min(x0 + 1, width - 1);
        int y1 = std::min(y0 + 1, height - 1);
        
        double dx = px - x0;
        double dy = py - y0;
        
        auto get_col = [&](int x, int y) {
            int idx = (y * width + x) * channels;
            if (channels >= 3) 
                return color(data[idx]/255.0, data[idx+1]/255.0, data[idx+2]/255.0);
            else if (channels == 1)
                return color(data[idx]/255.0, data[idx]/255.0, data[idx]/255.0);
            return color(0,0,0);
        };
        
        color c00 = get_col(x0, y0);
        color c10 = get_col(x1, y0);
        color c01 = get_col(x0, y1);
        color c11 = get_col(x1, y1);
        
        color c_bot = c00 * (1.0 - dx) + c10 * dx;
        color c_top = c01 * (1.0 - dx) + c11 * dx;
        
        return c_bot * (1.0 - dy) + c_top * dy;
    }

    bool is_loaded() const { return data != nullptr; }
    int get_width() const { return width; }
    int get_height() const { return height; }

private:
    unsigned char* data;
    int width, height, channels;
    
    void load_texture(const std::string& filename) {
        // Load the image
        data = stbi_load(filename.c_str(), &width, &height, &channels, 0);
        
        if (data) {
            std::clog << "Loaded texture: " << filename 
                      << " (" << width << "x" << height 
                      << ", channels: " << channels << ")\n";
        } else {
            std::cerr << "ERROR: Could not load texture file: " << filename << std::endl;
            std::cerr << "STB Reason: " << stbi_failure_reason() << std::endl;
        }
    }
};

#endif