#ifndef JOB_H
#define JOB_H

#include <iostream>

class Point {
private:
    long int r;
    long int i;
public:
    constexpr Point(long int r = 0, long int i = 0) : r(r), i(i) {}

    [[nodiscard]] constexpr long int getR() const noexcept { return r; }
    [[nodiscard]] constexpr long int getI() const noexcept { return i; }

    constexpr void setR(long int val) noexcept { r = val; }
    constexpr void setI(long int val) noexcept { i = val; }

    constexpr bool operator==(const Point& other) const noexcept {
        return r == other.r && i == other.i;
    }

    friend std::ostream& operator<<(std::ostream& os, const Point& point);
};


class Job {
private:
    Point topLeft;
    double scale;

public:
    explicit Job(const Point& topLeft = {}, double scale = 1.0)
        : topLeft(topLeft), scale(scale) {}

    Job(long int r, long int i, double scale) : topLeft(r, i), scale(scale) {};

    [[nodiscard]] Point getTopLeft() const noexcept { return topLeft; }
    [[nodiscard]] double getScale() const noexcept { return scale; }

    void setTopLeft(const Point& pt) noexcept { topLeft = pt; }
    void setScale(double s) noexcept { scale = s; }

    bool operator==(const Job& other) const noexcept {
        return topLeft == other.topLeft && scale == other.scale;
    }

    friend std::ostream& operator<<(std::ostream& os, const Job& job);
};


#endif //JOB_H
