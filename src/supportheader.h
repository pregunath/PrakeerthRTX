#ifndef SUPPORTHEADER_H
#define SUPPORTHEADER_H

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <ctime>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <random>

/**
 * @author Prakeerth Regunath
 */


// C++ Std Usings

using std::make_shared;
using std::shared_ptr;


// Constants
const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;


inline void init_random() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
}

inline double random_double() {
    static thread_local std::mt19937 generator(std::random_device{}());
    static thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(generator);
}

inline double random_double(double min, double max) {
    return min + (max-min)*random_double();
}

inline int random_int(int min, int max) {
    static thread_local std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(generator);
}


// Common Headers

#include "interval.h"
#include "ray.h"
#include "vec3.h"


#endif