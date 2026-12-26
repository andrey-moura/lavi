#pragma once

#include <cmath>

class circle
{
public:
    circle(double radius) : radius(radius) {}

    double area() const
    {
        return M_PI * std::pow(radius, 2);
    }

private:
    double radius;
};
