#pragma once
#include <array>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
namespace supy::stdlib {
template<class T,std::size_t Capacity>
class RingBuffer {
    static_assert(Capacity>0,"RingBuffer capacity must be positive");
public:
    [[nodiscard]] constexpr std::size_t size() const noexcept { return size_; }
    [[nodiscard]] static constexpr std::size_t capacity() noexcept { return Capacity; }
    [[nodiscard]] constexpr bool empty() const noexcept { return size_==0; }
    [[nodiscard]] constexpr bool full() const noexcept { return size_==Capacity; }
    bool push(T value) {
        if(full()) return false;
        data_[(head_+size_)%Capacity]=std::move(value); ++size_; return true;
    }
    std::optional<T> pop() {
        if(empty()) return std::nullopt;
        std::optional<T> value(std::move(data_[head_]));
        head_=(head_+1)%Capacity; --size_; return value;
    }
    const T& front() const {
        if(empty()) throw std::out_of_range("RingBuffer is empty");
        return data_[head_];
    }
    void clear() noexcept { head_=0; size_=0; }
private:
    std::array<T,Capacity> data_{};
    std::size_t head_{0},size_{0};
};
}
