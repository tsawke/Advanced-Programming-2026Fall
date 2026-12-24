#ifndef RECTANGLE_H
#define RECTANGLE_H

class Rectangle{
private:
    double width;
    double height;
    static int countOfObject;

public:
    Rectangle();
    Rectangle(double width, double height);
    Rectangle(const Rectangle &other);
    Rectangle &operator=(const Rectangle &other) = default;
    ~Rectangle();

    double getWidth() const;
    double getHeight() const;
    void setWidth(double width);
    void setHeight(double height);
    double getArea() const;
    double getPerimeter() const;
    void display() const;
    static int getCount();
};

#endif
