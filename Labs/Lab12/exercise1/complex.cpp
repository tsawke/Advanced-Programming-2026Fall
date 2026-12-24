#include "complex.h"
#include <cstdio>

using namespace std;

Complex Complex::operator+(const Complex &rhs) const{
    return Complex(real + rhs.real, imag + rhs.imag);
}

Complex Complex::operator+(double n) const{
    return Complex(real + n, imag);
}

Complex operator+(double n, const Complex &rhs){
    return rhs + n;
}

Complex Complex::operator-(const Complex &rhs) const{
    return Complex(real - rhs.real, imag - rhs.imag);
}

Complex Complex::operator*(const Complex &rhs) const{
    return Complex(real * rhs.real - imag * rhs.imag,
                   real * rhs.imag + imag * rhs.real);
}

Complex Complex::operator*(double n) const{
    return Complex(real * n, imag * n);
}

Complex operator*(double n, const Complex &rhs){
    return rhs * n;
}

Complex Complex::operator~() const{
    return Complex(real, -imag);
}

bool Complex::operator==(const Complex &rhs) const{
    return real == rhs.real && imag == rhs.imag;
}

bool Complex::operator!=(const Complex &rhs) const{
    return !(*this == rhs);
}

ostream &operator<<(ostream &out, const Complex &value){
    double im = value.imag == 0 ? 0 : value.imag;
    return out << value.real << (im >= 0 ? "+" : "") << im << 'i';
}

istream &operator>>(istream &in, Complex &value){
    double re, im;
    if (&in == &cin){
        printf("Enter real part: ");
    }
    if (!(in >> re)){
        return in;
    }
    if (&in == &cin){
        printf("Enter imaginary part: ");
    }
    if (in >> im){
        value = Complex(re, im);
    }
    return in;
}
