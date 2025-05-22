#ifndef JOB_H
#define JOB_H

#include <ostream> // <-- This is required for std::ostream

struct Point {
    // real and imaginary coordinates, in the form of multiples of scale
    long int r;
    long int i;
    bool operator==(const Point & other) const noexcept {
        return (this->r == other.r)  && (this->i  == other.i);
    }
};
std::ostream& operator<<(std::ostream& os, Point& point);

struct Job {
    Point topLeft;
    // size of one pixel on complex plane
    double scale;
    bool operator==(const Job & other) const noexcept {
        return this->topLeft == other.topLeft && this->scale == other.scale;
    }
};
std::ostream& operator<<(std::ostream& os, const Job& job);

#endif //JOB_H
