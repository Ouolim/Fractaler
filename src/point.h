#ifndef POINT_H
#define POINT_H

struct Point {
    // real and imaginary coordinates, in the form of multiples of scale
    long int r;
    long int i;
    bool operator==(const Point & other) const noexcept {
        return (this->r == other.r)  && (this->i  == other.i);
    }
};

std::ostream& operator<<(std::ostream& os, Point& point);

#endif //POINT_H
