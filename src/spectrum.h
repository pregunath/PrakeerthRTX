#ifndef SPECTRUM_H
#define SPECTRUM_H

#include <array>
#include <algorithm>
#include <cmath>
#include "vec3.h" // for returning RGB as vec3/color


/**
 * @author Prakeerth Regunath
 */

// Simple fixed-sample spectrum representation for future spectral rendering.
// Stores N uniformly spaced samples over [360nm, 720nm].
class Spectrum {
public:
    static constexpr int N = 32; // coarse; can be increased later
    Spectrum(double v = 0.0) { data.fill(v); }

    double& operator[](int i) { return data[i]; }
    double  operator[](int i) const { return data[i]; }

    Spectrum& operator+=(const Spectrum& o){ for(int i=0;i<N;++i) data[i]+=o.data[i]; return *this; }
    Spectrum& operator-=(const Spectrum& o){ for(int i=0;i<N;++i) data[i]-=o.data[i]; return *this; }
    Spectrum& operator*=(const Spectrum& o){ for(int i=0;i<N;++i) data[i]*=o.data[i]; return *this; }
    Spectrum& operator*=(double s){ for(double &v: data) v*=s; return *this; }
    Spectrum& operator/=(double s){ for(double &v: data) v/=s; return *this; }

    friend Spectrum operator+(Spectrum a, const Spectrum& b){ a+=b; return a; }
    friend Spectrum operator-(Spectrum a, const Spectrum& b){ a-=b; return a; }
    friend Spectrum operator*(Spectrum a, const Spectrum& b){ a*=b; return a; }
    friend Spectrum operator*(Spectrum a, double s){ a*=s; return a; }
    friend Spectrum operator*(double s, Spectrum a){ a*=s; return a; }
    friend Spectrum operator/(Spectrum a, double s){ a/=s; return a; }

    bool near_zero() const {
        for (double v : data) if (std::fabs(v) > 1e-8) return false;
        return true;
    }

    double max_component() const {
        double m = 0.0;
        for (double v : data) m = std::max(m, v);
        return m;
    }

    Spectrum sqrt() const {
        Spectrum res;
        for(int i=0; i<N; ++i) res.data[i] = std::sqrt(data[i]);
        return res;
    }

    double luminance() const {
        // Approximate luminance by converting to RGB then Y
        vec3 rgb = toRGB();
        return 0.2126 * rgb.x() + 0.7152 * rgb.y() + 0.0722 * rgb.z();
    }

    bool has_nan() const {
        for(double v : data) if(std::isnan(v)) return true;
        return false;
    }

    bool has_inf() const {
        for(double v : data) if(std::isinf(v)) return true;
        return false;
    }

    Spectrum clamp(double min_v, double max_v) const {
        Spectrum res;
        for(int i=0; i<N; ++i) res.data[i] = std::max(min_v, std::min(max_v, data[i]));
        return res;
    }

    double average() const {
        double sum = 0.0;
        for(double v : data) sum += v;
        return sum / N;
    }

    // Simple RGB to Spectrum upsampling (Smits-like or flat)
    // For now, we use a simple flat approximation or a naive conversion
    // Ideally, this would pick a spectrum that integrates to the RGB color.
    static Spectrum from_rgb(const vec3& rgb) {
        Spectrum s;
        // Very naive: just assign R, G, B to respective wavelength bins?
        // Better: Flat spectrum weighted by RGB? No, that's gray.
        // Let's use a simple heuristic:
        // Low wavelengths (blue) get B
        // Mid wavelengths (green) get G
        // High wavelengths (red) get R
        // Smooth interpolation.
        
        for(int i=0; i<N; ++i) {
            double lambda = 360.0 + (720.0-360.0)*(i+0.5)/N;
            if (lambda < 480) s.data[i] = rgb.z(); // Blue
            else if (lambda < 580) s.data[i] = rgb.y(); // Green
            else s.data[i] = rgb.x(); // Red
            
            // Smooth blend?
            // This is a placeholder. Real spectral rendering requires better upsampling.
        }
        return s;
    }
    
    // Constructor for RGB compatibility
    Spectrum(double r, double g, double b) {
        *this = from_rgb(vec3(r,g,b));
    }

    // Convert to approximate RGB using three broad gaussian basis curves.
    vec3 toRGB() const {
        // Predefined basis center wavelengths (nm)
        static const double R_c = 610, G_c = 545, B_c = 460;
        static const double R_w = 80,  G_w = 70,  B_w = 60;
        double R=0,G=0,B=0;
        for(int i=0;i<N;++i){
            double lambda = 360.0 + (720.0-360.0)*(i+0.5)/N;
            double s = data[i];
            auto gauss = [](double x,double c,double w){ double d=(x-c)/w; return std::exp(-d*d); };
            R += s * gauss(lambda, R_c, R_w);
            G += s * gauss(lambda, G_c, G_w);
            B += s * gauss(lambda, B_c, B_w);
        }
        // Normalize by number of samples to keep intensity in check
        double scale = 3.0 / N; 
        return vec3(R * scale, G * scale, B * scale);
    }

private:
    std::array<double,N> data;
};

// Utility to build a monochromatic spectrum at wavelength (simple narrow gaussian)
inline Spectrum spectrum_from_wavelength(double lambda_nm, double intensity=1.0){
    Spectrum s(0.0);
    for(int i=0;i<Spectrum::N;++i){
        double l = 360.0 + (720.0-360.0)*(i+0.5)/Spectrum::N;
        double d = (l - lambda_nm)/5.0; // 5nm width
        s[i] = intensity * std::exp(-d*d);
    }
    return s;
}

#endif
