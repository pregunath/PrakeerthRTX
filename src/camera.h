#ifndef PKRTX_CAMERA_HELPERS
#define PKRTX_CAMERA_HELPERS
inline double degrees_to_radians(double degrees) {
    const double pi = 3.14159265358979323846;
    return degrees * pi / 180.0;
}
#endif
#ifndef CAMERA_H
#define CAMERA_H
#include "hittable.h"
#include "material.h"
#include "color.h"
#include "texture.h"
#include <thread>
#include <vector>
#include <fstream>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <limits>
#include "path_tracing.h"


/**
 * @author Prakeerth Regunath
 */


class camera {
  public:
    double aspect_ratio      = 1.0;
    int    image_width       = 100;
    int    samples_per_pixel = 10;
    int    max_depth         = 10;

    double vfov     = 90;
    point3 lookfrom = point3(0,0,0);
    point3 lookat   = point3(0,0,-1);
    vec3   vup      = vec3(0,1,0);

    double defocus_angle = 0;
    double focus_dist = 10;
    // Motion blur shutter interval [time0,time1]
    double time0 = 0.0;
    double time1 = 1.0;

    // Environment map (optional). If set, used when a ray misses the scene.
    shared_ptr<texture> environment_tex = nullptr;

    bool hdr_output = false;  // New: HDR output flag
    int num_threads = std::thread::hardware_concurrency();  // New: Parallel rendering
    // Adaptive sampling (optional)
    bool enable_adaptive_sampling = false;
    int min_samples_for_adaptive = 16;
    double adaptive_threshold = 0.01; // standard error threshold across RGB
    // Clamp very bright sample contributions to reduce firefly artifacts.
    // Set <= 0 to disable. Value is max luminance allowed per sample (linear).
    double firefly_clamp = 4.0;
    // Image smoothing (post-process)
    bool   enable_smoothing = false;
    int    smoothing_radius = 1;     // 1 => 3x3, 2 => 5x5
    double smoothing_sigma  = 1.0;   // Gaussian sigma

    void render(const hittable& world) {
        initialize();

        if (hdr_output) {
            render_hdr(world);
        } else {
            render_ppm(world);
        }
    }

    // New: render into an 8-bit RGB buffer for on-screen display (e.g., OpenGL texture)
    // - out_rgb will be resized to width*height*3
    // - out_w/out_h return the actual image dimensions used
    void render_to_rgb8(const hittable& world, std::vector<unsigned char>& out_rgb, int& out_w, int& out_h) {
        initialize();

    std::vector<color> framebuffer(image_width * image_height);

        std::atomic<int> rows_processed{0};
        std::vector<std::thread> threads;

        int num_threads_to_use = (num_threads > 0) ? num_threads : 1;

        for (int t = 0; t < num_threads_to_use; t++) {
            threads.emplace_back([&, t]() {
                for (int j = t; j < image_height; j += num_threads_to_use) {
                    for (int i = 0; i < image_width; i++) {
                        if (enable_adaptive_sampling) {
                            color sum(0,0,0);
                            color sum_sq(0,0,0);
                            int s = 0;
                            for (; s < samples_per_pixel; ++s) {
                                ray r = get_ray(i, j);
                                color c = clamp_fireflies(ray_color(r, max_depth, world));
                                sum += c;
                                sum_sq += c*c;
                                if (s+1 >= min_samples_for_adaptive) {
                                    color mean = sum / double(s+1);
                                    color var = (sum_sq / double(s+1)) - mean*mean;
                                    // Use average variance across spectrum as error metric
                                    double err = std::sqrt(std::max(0.0, var.average())) / std::sqrt(double(s+1));
                                    if (err < adaptive_threshold) break;
                                }
                            }
                            // Average using the actual number of samples taken (s is 0-based index)
                            int n = s + 1;
                            framebuffer[j * image_width + i] = sum / double(std::max(1, n));
                        } else {
                            color pixel_color(0,0,0);
                            for (int sample = 0; sample < samples_per_pixel; sample++) {
                                ray r = get_ray(i, j);
                                pixel_color += clamp_fireflies(ray_color(r, max_depth, world));
                            }
                            framebuffer[j * image_width + i] = pixel_samples_scale * pixel_color;
                        }
                    }
                    rows_processed++;
                    std::clog << "\rScanlines remaining: " << (image_height - rows_processed) << ' ' << std::flush;
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        // Optional post-process smoothing to reduce noise
        if (enable_smoothing && smoothing_radius > 0) {
            apply_gaussian_smoothing(framebuffer, image_width, image_height, smoothing_radius, smoothing_sigma);
        }

        out_w = image_width;
        out_h = image_height;
        out_rgb.resize(out_w * out_h * 3);

        // Convert to gamma-corrected 8-bit RGB. Keep scanline order as generated
        // (j from 0..H-1). The viewer can flip vertically if needed.
        static const interval intensity(0.000, 0.999);
        auto to_byte = [&](double c) -> unsigned char {
            c = linear_to_gamma(c);
            return static_cast<unsigned char>(int(256 * intensity.clamp(c)));
        };

        for (int j = 0; j < out_h; ++j) {
            for (int i = 0; i < out_w; ++i) {
                const color& px = framebuffer[j * out_w + i];
                vec3 rgb = px.toRGB();
                size_t idx = static_cast<size_t>(j * out_w + i) * 3;
                out_rgb[idx + 0] = to_byte(rgb.x());
                out_rgb[idx + 1] = to_byte(rgb.y());
                out_rgb[idx + 2] = to_byte(rgb.z());
            }
        }

        std::clog << "\rDone.                 \n";
    }

    // render and save to a PPM file for offline reference
    void render_to_ppm_file(const hittable& world, const std::string& filename) {
        initialize();
        std::vector<color> framebuffer(image_width * image_height);

        std::atomic<int> rows_processed{0};
        std::vector<std::thread> threads;
        int num_threads_to_use = (num_threads > 0) ? num_threads : 1;

        for (int t = 0; t < num_threads_to_use; t++) {
            threads.emplace_back([&, t]() {
                for (int j = t; j < image_height; j += num_threads_to_use) {
                    for (int i = 0; i < image_width; i++) {
                        color pixel_color(0,0,0);
                        for (int sample = 0; sample < samples_per_pixel; sample++) {
                            ray r = get_ray(i, j);
                            pixel_color += clamp_fireflies(ray_color(r, max_depth, world));
                        }
                        framebuffer[j * image_width + i] = pixel_samples_scale * pixel_color;
                    }
                    rows_processed++;
                    std::clog << "\rPPM scanlines remaining: " << (image_height - rows_processed) << ' ' << std::flush;
                }
            });
        }
        for (auto& thread : threads) thread.join();

        // Optional post-process smoothing to reduce noise
        if (enable_smoothing && smoothing_radius > 0) {
            apply_gaussian_smoothing(framebuffer, image_width, image_height, smoothing_radius, smoothing_sigma);
        }

        std::ofstream ofs(filename, std::ios::out | std::ios::binary);
        ofs << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (int j = image_height - 1; j >= 0; --j) {
            for (int i = 0; i < image_width; ++i) {
                write_color(ofs, framebuffer[j * image_width + i]);
            }
        }
        ofs.close();
        std::clog << "\rPPM saved to '" << filename << "'.            \n";
    }

  private:
    int    image_height;
    double pixel_samples_scale;
    point3 center;
    point3 pixel00_loc;
    vec3   pixel_delta_u;
    vec3   pixel_delta_v;
    vec3   u, v, w;
    vec3   defocus_disk_u;
    vec3   defocus_disk_v;

    void render_ppm(const hittable& world) {
        std::vector<color> framebuffer(image_width * image_height);

        std::atomic<int> rows_processed{0};
        std::vector<std::thread> threads;

        int num_threads_to_use = (num_threads > 0) ? num_threads : 1;

        for (int t = 0; t < num_threads_to_use; t++) {
            threads.emplace_back([&, t]() {
                for (int j = t; j < image_height; j += num_threads_to_use) {
                    for (int i = 0; i < image_width; i++) {
                        color pixel_color(0,0,0);
                        for (int sample = 0; sample < samples_per_pixel; sample++) {
                            ray r = get_ray(i, j);
                            pixel_color += clamp_fireflies(ray_color(r, max_depth, world));
                        }
                        framebuffer[j * image_width + i] = pixel_samples_scale * pixel_color;
                    }
                    rows_processed++;
                    std::clog << "\rScanlines remaining: " << (image_height - rows_processed) << ' ' << std::flush;
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        // Optional post-process smoothing to reduce noise
        if (enable_smoothing && smoothing_radius > 0) {
            apply_gaussian_smoothing(framebuffer, image_width, image_height, smoothing_radius, smoothing_sigma);
        }

        // Output PPM
        std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (const auto& pixel_color : framebuffer) {
            write_color(std::cout, pixel_color);
        }

        std::clog << "\rDone.                 \n";
    }

    void render_hdr(const hittable& world) {
        std::vector<color> framebuffer(image_width * image_height);

        std::atomic<int> rows_processed{0};
        std::vector<std::thread> threads;

        int num_threads_to_use = (num_threads > 0) ? num_threads : 1;

        for (int t = 0; t < num_threads_to_use; t++) {
            threads.emplace_back([&, t]() {
                for (int j = t; j < image_height; j += num_threads_to_use) {
                    for (int i = 0; i < image_width; i++) {
                        color pixel_color(0,0,0);
                        for (int sample = 0; sample < samples_per_pixel; sample++) {
                            ray r = get_ray(i, j);
                            pixel_color += clamp_fireflies(ray_color(r, max_depth, world));
                        }
                        framebuffer[j * image_width + i] = pixel_samples_scale * pixel_color;
                    }
                    rows_processed++;
                    std::clog << "\rScanlines remaining: " << (image_height - rows_processed) << ' ' << std::flush;
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }

        // Optional post-process smoothing to reduce noise
        if (enable_smoothing && smoothing_radius > 0) {
            apply_gaussian_smoothing(framebuffer, image_width, image_height, smoothing_radius, smoothing_sigma);
        }

        // Output HDR (PFM format)
        std::cout << "PF\n" << image_width << ' ' << image_height << "\n-1.0\n";
        for (int j = image_height - 1; j >= 0; j--) {
            for (int i = 0; i < image_width; i++) {
                const color& pixel = framebuffer[j * image_width + i];
                vec3 rgb = pixel.toRGB();
                std::cout << rgb.x() << ' ' << rgb.y() << ' ' << rgb.z() << ' ';
            }
        }

        std::clog << "\rDone.                 \n";
    }

    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        pixel_samples_scale = 1.0 / samples_per_pixel;

        center = lookfrom;

        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta/2);
        auto viewport_height = 2 * h * focus_dist;
        auto viewport_width = viewport_height * (double(image_width)/image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        vec3 viewport_u = viewport_width * u;
        vec3 viewport_v = viewport_height * -v;

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        auto viewport_upper_left = center - (focus_dist * w) - viewport_u/2 - viewport_v/2;
        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int i, int j) const {
        auto offset = sample_square();
        auto pixel_sample = pixel00_loc
                          + ((i + offset.x()) * pixel_delta_u)
                          + ((j + offset.y()) * pixel_delta_v);

        auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        auto ray_direction = pixel_sample - ray_origin;

        // Sample time for motion blur
        double tm = random_double(time0, time1);
        return ray(ray_origin, ray_direction, tm);
    }

    vec3 sample_square() const {
        // Low-discrepancy jitter (R2 sequence) for reduced variance
        static thread_local unsigned long long seq = 0ULL;
        const double a = 0.6180339887498948482; // golden ratio conjugate
        const double b = 0.3275911000000000000; // another irrational (approx)
        double u = std::fmod(0.5 + a * double(seq), 1.0);
        double v = std::fmod(0.5 + b * double(seq), 1.0);
        seq++;
        return vec3(u - 0.5, v - 0.5, 0);
    }

    point3 defocus_disk_sample() const {
        auto p = random_in_unit_disk();
        return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    color ray_color(const ray& r, int depth, const hittable& world) const {
        // If we've exceeded the ray bounce limit, no more light is gathered.
        if (depth <= 0)
            return color(0,0,0);

        hit_record rec;
        // Use a larger interval to avoid self-intersection issues and trace farther.
        if (!world.hit(r, interval(0.001, infinity), rec)) {
            if (environment_tex) {
                vec3 d = unit_vector(r.direction());
                double u = 0.5 + std::atan2(d.z(), d.x()) / (2 * pi);
                double v = 0.5 - std::asin(d.y()) / pi;
                return environment_tex->value(u, v, point3(0,0,0));
            }
            return color(0,0,0); // Black background for indoor scenes
        }

        ray scattered;
        color attenuation;
        color color_from_emission = rec.mat_ptr->emitted(rec.u, rec.v, rec.p);

        if (!rec.mat_ptr->scatter(r, rec, attenuation, scattered))
            return color_from_emission;

        double pdf = rec.mat_ptr->scattering_pdf(r, rec, scattered);
        
        color color_from_scatter;
        if (pdf > 0.0) {
            // Importance sampling for non-delta materials (e.g. Lambertian)
            // The pdf cancels out if the scatter direction was generated using the same pdf
            // But we keep the formula general for potential Multiple Importance Sampling later
            color_from_scatter = (attenuation * pdf * ray_color(scattered, depth - 1, world)) / pdf;
        } else {
            // Delta material (Metal, Dielectric) - PDF is effectively infinite/Dirac delta
            // We just multiply by attenuation
            color_from_scatter = attenuation * ray_color(scattered, depth - 1, world);
        }

        // Russian Roulette
        if (depth < max_depth - 3) { // Start RR after a few bounces
            double p = std::max(color_from_scatter.max_component(), 0.05);
            if (random_double() > p)
                return color_from_emission; // Terminate
            color_from_scatter = color_from_scatter / p;
        }

        // Firefly clamping
        if (firefly_clamp > 0.0) {
             color_from_scatter = suppress_fireflies(color_from_scatter, firefly_clamp);
        }

        return color_from_emission + color_from_scatter;
    }

    
inline color clamp_fireflies(const color& c) const {
    return suppress_fireflies(c, firefly_clamp);
}

    // Gaussian smoothing (separable) to reduce high-frequency noise
    void apply_gaussian_smoothing(std::vector<color>& fb, int w, int h, int radius, double sigma) const {
        if (radius <= 0 || sigma <= 0.0) return;
        const int ksize = 2 * radius + 1;
        std::vector<double> kernel(ksize);
        const double inv2sigma2 = 1.0 / (2.0 * sigma * sigma);
        double sumw = 0.0;
        for (int i = -radius; i <= radius; ++i) {
            double wgt = std::exp(-(double)(i * i) * inv2sigma2);
            kernel[i + radius] = wgt;
            sumw += wgt;
        }
        for (int i = 0; i < ksize; ++i) kernel[i] /= sumw;

        // Horizontal pass
        std::vector<color> temp(w * h);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                color acc(0,0,0);
                for (int k = -radius; k <= radius; ++k) {
                    int sx = x + k;
                    if (sx < 0) sx = 0; else if (sx >= w) sx = w - 1;
                    acc += fb[y * w + sx] * kernel[k + radius];
                }
                temp[y * w + x] = acc;
            }
        }
        // Vertical pass
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                color acc(0,0,0);
                for (int k = -radius; k <= radius; ++k) {
                    int sy = y + k;
                    if (sy < 0) sy = 0; else if (sy >= h) sy = h - 1;
                    acc += temp[sy * w + x] * kernel[k + radius];
                }
                fb[y * w + x] = acc;
            }
        }
    }
};


#endif