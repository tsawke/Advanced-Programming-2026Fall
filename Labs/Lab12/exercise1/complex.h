#ifndef COMPLEX_H
#define COMPLEX_H

#include <iostream>

using namespace std;

class Complex{
private:
    double real;
    double imag;

public:
    Complex() : real(1), imag(1){}
    Complex(double re, double im) : real(re), imag(im){}

    Complex operator+(const Complex &rhs) const;
    Complex operator+(double n) const;
    Complex operator-(const Complex &rhs) const;
    Complex operator*(const Complex &rhs) const;
    Complex operator*(double n) const;
    Complex operator~() const;
    bool operator==(const Complex &rhs) const;
    bool operator!=(const Complex &rhs) const;

    friend Complex operator+(double n, const Complex &rhs);
    friend Complex operator*(double n, const Complex &rhs);
    friend ostream &operator<<(ostream &out, const Complex &value);
    friend istream &operator>>(istream &in, Complex &value);
};

#endif
