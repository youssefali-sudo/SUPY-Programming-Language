#pragma once
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <functional>
#include <vector>
namespace supy::stdlib::algorithms {
template<class Range,class Compare=std::less<>>
auto sorted_copy(const Range& range,Compare compare={}) {
    using T=typename Range::value_type;
    std::vector<T> out(std::begin(range),std::end(range));
    std::stable_sort(out.begin(),out.end(),compare);
    return out;
}
template<class Range,class Compare=std::less<>>
auto sorted_unique(const Range& range,Compare compare={}) {
    auto out=sorted_copy(range,compare);
    out.erase(std::unique(out.begin(),out.end()),out.end());
    return out;
}
template<class Range,class Predicate>
std::size_t count_if(const Range& range,Predicate predicate) {
    return static_cast<std::size_t>(std::count_if(std::begin(range),std::end(range),predicate));
}
}
