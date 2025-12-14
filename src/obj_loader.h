#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include "hittable.h"
#include "triangle.h"
#include "material.h"
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

/**
 * @author Prakeerth Regunath
 */

class obj_loader {
public:
    static shared_ptr<hittable_list> load(const std::string& filename, shared_ptr<material> mat, double scale = 1.0, point3 offset = point3(0,0,0)) {
        auto objects = make_shared<hittable_list>();
        std::vector<point3> vertices;
        std::vector<vec3> uvs;
        std::vector<vec3> normals;

        std::ifstream in(filename);
        if (!in.is_open()) {
            std::cerr << "Failed to open OBJ file: " << filename << std::endl;
            return objects;
        }

        std::string line;
        while (std::getline(in, line)) {
            if (line.substr(0, 2) == "v ") {
                std::istringstream s(line.substr(2));
                double x, y, z;
                s >> x >> y >> z;
                vertices.push_back(point3(x * scale, y * scale, z * scale) + offset);
            } else if (line.substr(0, 3) == "vt ") {
                std::istringstream s(line.substr(3));
                double u, v;
                s >> u >> v;
                uvs.push_back(vec3(u, v, 0));
            } else if (line.substr(0, 3) == "vn ") {
                std::istringstream s(line.substr(3));
                double x, y, z;
                s >> x >> y >> z;
                normals.push_back(vec3(x, y, z));
            } else if (line.substr(0, 2) == "f ") {
                std::string vertex_string;
                std::istringstream s(line.substr(2));
                std::vector<int> v_indices, uv_indices, n_indices;

                while (s >> vertex_string) {
                    std::istringstream vs(vertex_string);
                    std::string segment;
                    std::vector<std::string> indices;
                    while (std::getline(vs, segment, '/')) {
                        indices.push_back(segment);
                    }

                    if (indices.size() > 0 && !indices[0].empty()) v_indices.push_back(std::stoi(indices[0]) - 1);
                    if (indices.size() > 1 && !indices[1].empty()) uv_indices.push_back(std::stoi(indices[1]) - 1);
                    if (indices.size() > 2 && !indices[2].empty()) n_indices.push_back(std::stoi(indices[2]) - 1);
                }

                // Triangulate polygon
                for (size_t i = 1; i < v_indices.size() - 1; ++i) {
                    if (uv_indices.size() > 0 && n_indices.size() > 0) {
                         objects->add(make_shared<triangle>(
                            vertices[v_indices[0]], vertices[v_indices[i]], vertices[v_indices[i+1]],
                            uvs[uv_indices[0]], uvs[uv_indices[i]], uvs[uv_indices[i+1]],
                            normals[n_indices[0]], normals[n_indices[i]], normals[n_indices[i+1]],
                            mat
                        ));
                    } else {
                        objects->add(make_shared<triangle>(
                            vertices[v_indices[0]], vertices[v_indices[i]], vertices[v_indices[i+1]],
                            mat
                        ));
                    }
                }
            }
        }
        return objects;
    }
};

#endif
