#include "shape.h"
#include <cstdio>

using namespace std;

const double PI = 3.141592653589793;

int CStereoShape::numberOfObject = 0;

CStereoShape::CStereoShape(){
    ++numberOfObject;
}

CStereoShape::CStereoShape(const CStereoShape &) : CStereoShape(){}

double CStereoShape::GetArea() const{
    printf("CStereoShape::GetArea()\n");
    return 0.0;
}

double CStereoShape::GetVolume() const{
    printf("CStereoShape::GetVolume()\n");
    return 0.0;
}

void CStereoShape::Show() const{
    printf("CStereoShape::Show()\n");
}

int CStereoShape::GetNumOfObject(){
    return numberOfObject;
}

CCube::CCube() : CCube(1.0, 1.0, 1.0){}

CCube::CCube(double length, double width, double height)
    : length(length), width(width), height(height){}

double CCube::GetArea() const{
    return 2 * (length * width + length * height + width * height);
}

double CCube::GetVolume() const{
    return length * width * height;
}

void CCube::Show() const{
    printf("Cube: Length = %.2f, Width = %.2f, Height = %.2f\n", length, width, height);
    printf("Area = %.2f, Volume = %.2f\n", GetArea(), GetVolume());
}

CSphere::CSphere() : CSphere(1.0){}

CSphere::CSphere(double radius) : radius(radius){}

double CSphere::GetArea() const{
    return 4 * PI * radius * radius;
}

double CSphere::GetVolume() const{
    return 4.0 / 3.0 * PI * radius * radius * radius;
}

void CSphere::Show() const{
    printf("Sphere: Radius = %.2f\n", radius);
    printf("Area = %.2f, Volume = %.2f\n", GetArea(), GetVolume());
}
