#ifndef PATH_TRACING_H
#define PATH_TRACING_H

#include "color.h"
#include "vec3.h"
#include "supportheader.h"
#include <algorithm>

/**
 * @author Prakeerth Regunath
 */

// Russian Roulette with energy-based termination
inline bool russian_roulette_continue(const color& throughput, double& survival_prob) {
    // Continue with probability proportional to luminance
    double lum = throughput.luminance();
    
    // Clamp probability to avoid extremely low probabilities
    survival_prob = std::min(0.95, std::max(0.05, lum));
    
    return random_double() < survival_prob;
}

// Safe color operations that clamp NaNs and Infs
inline color safe_color(const color& c) {
    // Check for NaN
    if (c.has_nan()) {
        return color(0,0,0);
    }
    
    // Check for infinity
    if (c.has_inf()) {
        return color(0,0,0);
    }
    
    // Clamp to reasonable values
    return c.clamp(0.0, 1e6);
}

// Combined firefly suppression
inline color suppress_fireflies(const color& c, double max_luminance = 10.0) {
    color safe_c = safe_color(c);
    
    double lum = safe_c.luminance();
    if (lum <= max_luminance) {
        return safe_c;
    }
    
    double scale = max_luminance / (lum + 1e-10);
    return safe_c * scale;
}

#endif