#ifndef MATRIX_H
#define MATRIX_H

#include <memory>

using namespace std;

class Matrix{
private:
    int rows;
    int cols;
    shared_ptr<float> data;
    size_t index(int row, int col) const;

public:
    Matrix(int rows, int cols);
    Matrix(const Matrix &other) = default;
    Matrix &operator=(const Matrix &other) = default;
    float &operator()(int row, int col);
    const float &operator()(int row, int col) const;
    Matrix operator+(const Matrix &other) const;
    void display() const;
};

#endif
