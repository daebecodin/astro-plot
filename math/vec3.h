/*
 * Structure of Array Implementation
 */

#include <array>

template<typename real>
struct Vec3 
{
    std::array<real, 3> x;
    std::array<real, 3> y;
    std::array<real, 3> z;
};
