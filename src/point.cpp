#include <iostream>
#include <cstdint>
#include "point.h"

std::ostream& operator<<(std::ostream& os, Point& point) {
    auto* rbits = reinterpret_cast<uint64_t*>(&point.r);
    auto* ibits = reinterpret_cast<uint64_t*>(&point.i);

    // Print each bit of the 64-bit representation of the double
    auto bit_r(*rbits);
    auto bit_i(*ibits);
    return os << "Point: real:" << point.r<< " imag:" << point.i << std::endl;
}