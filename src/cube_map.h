#ifndef CUBE_MAP_H
#define CUBE_MAP_H

#include "texture.h"
#include <array>
#include <string>


/**
 * @author Prakeerth Regunath
 */

// Placeholder cube map texture using procedural colors per direction.
// Camera still provides (u,v) from lat-long; reconstruct direction to choose face.
class cube_map_texture : public texture {
public:
    cube_map_texture() {
        // Assign simple colors for faces (R,G,B,C,M,Y) for visibility.
        face_colors[0] = color(1,0,0); // +X
        face_colors[1] = color(0,1,0); // -X
        face_colors[2] = color(0,0,1); // +Y
        face_colors[3] = color(0,1,1); // -Y
        face_colors[4] = color(1,0,1); // +Z
        face_colors[5] = color(1,1,0); // -Z
    }

    color value(double u, double v, const point3& p) const override {
        // Convert lat-long (u,v) into direction
        double phi = 2*pi*(u-0.5);
        double theta = pi*(v-0.5); // v in [0,1] maps to [-pi/2,pi/2]
        double x = std::cos(theta)*std::cos(phi);
        double y = std::sin(theta);
        double z = std::cos(theta)*std::sin(phi);
        vec3 d(x,y,z);

        // Determine dominant axis
        double ax = std::fabs(x), ay = std::fabs(y), az = std::fabs(z);
        int face;
        if (ax >= ay && ax >= az) face = x >= 0 ? 0 : 1; // X faces
        else if (ay >= ax && ay >= az) face = y >= 0 ? 2 : 3; // Y faces
        else face = z >= 0 ? 4 : 5; // Z faces

        // Simple gradient within face using direction components
        color base = face_colors[face];
        double g = 0.5 + 0.5*dot(unit_vector(d), vec3(0,1,0));
        return base * 0.3 + color(g,g,g)*0.7; // mix color with sky gradient
    }

private:
    std::array<color,6> face_colors;
};

#endif
