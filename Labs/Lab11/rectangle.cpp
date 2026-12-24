#include "rectangle.h"
#include <cstdio>

using namespace std;

int Rectangle::countOfObject = 0;

Rectangle::Rectangle() : Rectangle(1, 1){}

Rectangle::Rectangle(double width, double height) : width(width), height(height){
    ++countOfObject;
}

Rectangle::Rectangle(const Rectangle &other) : Rectangle(other.width, other.height){}

Rectangle::~Rectangle(){
    --countOfObject;
}

double Rectangle::getWidth() const{
    return width;
}

double Rectangle::getHeight() const{
    return height;
}

void Rectangle::setWidth(double width){
    this->width = width;
}

void Rectangle::setHeight(double height){
    this->height = height;
}

double Rectangle::getArea() const{
    return width * height;
}

double Rectangle::getPerimeter() const{
    return 2 * (width + height);
}

void Rectangle::display() const{
    printf("%-11s%5g\n", "Width:", getWidth());
    printf("%-11s%5g\n", "Height:", getHeight());
    printf("%-11s%5g\n", "Area:", getArea());
    printf("%-11s%5g\n", "Perimeter:", getPerimeter());
}

int Rectangle::getCount(){
    return countOfObject;
}
