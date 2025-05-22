#include "job.h"

std::ostream& operator<<(std::ostream& os, Point& point) {
    return os << "Point: real:" << point.r<< " imag:" << point.i;
}

std::ostream& operator<<(std::ostream& os, const Job& job){
    return os << "Job: real:" << job.topLeft.r << " imag:" <<
         job.topLeft.i << ", scale:" << job.scale;
}

