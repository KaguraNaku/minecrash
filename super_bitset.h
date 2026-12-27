#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdint.h>
#include <cassert>
#include <vector>
// #include <bitset>

template<std::size_t Bits>
class SuperBoolVector{
    private:
        static_assert(Bits > 0 && Bits <= 64);
        std::vector<bool> data_;
    public:
        explicit SuperBoolVector(std::size_t N): data_(N*Bits, false){}
        std::size_t size() const{
            return data_.size()/Bits;
        }
        uint64_t count (uint64_t value) const{
            uint64_t cnt = 0;
            for(std::size_t i=0; i < size(); i++){
                if (test(i, value)) cnt++;
            }
            return cnt;
        }
        bool test(uint64_t idx, uint64_t value) const{
            return get(idx) == value; 
        }
        // 除2取余
        void set(uint64_t idx, uint64_t value){
            for(std::size_t i=0; i < Bits; i++){
                data_[idx*Bits+i] = (value >> i) &1;
            }
        }
        uint64_t get(uint64_t idx) const{
            uint64_t value = 0;
            for(std::size_t i = 0; i < Bits; i ++){
                value |= static_cast<uint64_t>(data_[idx*Bits+i]) << i;
            }
            return value;
        }
        void reset(){
            std::ranges::fill(data_, false);
        }
};