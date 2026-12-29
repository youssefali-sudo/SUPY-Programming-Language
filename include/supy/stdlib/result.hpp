#pragma once
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
namespace supy::stdlib {
template<class T> class Result {
 struct Failure { std::string message; };
 std::variant<T,Failure> data_;
 explicit Result(T v):data_(std::move(v)){}
 explicit Result(Failure e):data_(std::move(e)){}
public:
 static Result ok(T v){return Result(std::move(v));}
 static Result err(std::string e){return Result(Failure{std::move(e)});}
 bool has_value()const noexcept{return std::holds_alternative<T>(data_);}
 const T& value()const{if(!has_value())throw std::runtime_error("Result has error");return std::get<T>(data_);}
 const std::string& error()const{if(has_value())throw std::runtime_error("Result has value");return std::get<Failure>(data_).message;}
};
}