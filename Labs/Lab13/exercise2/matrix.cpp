#include "matrix.h"
#include <cstdio>
#include <stdexcept>

using namespace std;

Matrix::Matrix(int rows, int cols) : rows(rows), cols(cols){
    if (rows <= 0 || cols <= 0){
        throw invalid_argument("Matrix dimensions must be positive.");
    }
    size_t count = static_cast<size_t>(rows) * cols;
    data.reset(new float[count](), default_delete<float[]>());
}

size_t Matrix::index(int row, int col) const{
    if (row < 0 || row >= rows || col < 0 || col >= cols){
        throw out_of_range("Matrix index out of range.");
    }
    return static_cast<size_t>(row) * cols + col;
}

float &Matrix::operator()(int row, int col){
    return data.get()[index(row, col)];
}

const float &Matrix::operator()(int row, int col) const{
    return data.get()[index(row, col)];
}

Matrix Matrix::operator+(const Matrix &other) const{
    if (rows != other.rows || cols != other.cols){
        throw invalid_argument("Matrix dimensions must match for addition.");
    }
    Matrix result(rows, cols);
    for (int i = 0; i < rows; ++i){
        for (int j = 0; j < cols; ++j){
            result(i, j) = (*this)(i, j) + other(i, j);
        }
    }
    return result;
}

void Matrix::display() const{
    for (int i = 0; i < rows; ++i){
        for (int j = 0; j < cols; ++j){
            printf("%g%c", (*this)(i, j), j == cols - 1 ? '\n' : ' ');
        }
    }
}
