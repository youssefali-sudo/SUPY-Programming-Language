#pragma once
#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
namespace supy::stdlib::matrix {
template<std::size_t Rows,std::size_t Cols,class T=double>
struct Matrix {
    std::array<T,Rows*Cols> data{};
    T& at(std::size_t row,std::size_t col) { if(row>=Rows||col>=Cols) throw std::out_of_range("matrix index"); return data[row*Cols+col]; }
    const T& at(std::size_t row,std::size_t col) const { if(row>=Rows||col>=Cols) throw std::out_of_range("matrix index"); return data[row*Cols+col]; }
    static Matrix zero() { return {}; }
};
template<std::size_t R,std::size_t C,std::size_t K,class T>
Matrix<R,K,T> multiply(const Matrix<R,C,T>& a,const Matrix<C,K,T>& b) {
    Matrix<R,K,T> out{};
    for(std::size_t r=0;r<R;++r) for(std::size_t k=0;k<K;++k)
        for(std::size_t c=0;c<C;++c) out.at(r,k)+=a.at(r,c)*b.at(c,k);
    return out;
}
inline std::optional<double> determinant(const Matrix<2,2,double>& m) {
    return m.at(0,0)*m.at(1,1)-m.at(0,1)*m.at(1,0);
}
}
