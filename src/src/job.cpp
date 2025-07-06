#include "job.h"

std::ostream &operator<<(std::ostream &os, const Point &point) {
  return os << "(" << point.getR() << ", " << point.getI() << ")";
}

std::ostream &operator<<(std::ostream &os, const Job &job) {
  return os << "Job(topLeft=" << job.getTopLeft()
            << ", scale=" << job.getScale() << ")";
}