#pragma once

#include "numerical.h"
#include "vec2_soa.h"
#include "vec3_soa.h"

#include <concepts>
#include <ranges>
#include <stdexcept>

namespace math
{
    template<typename Field>
    using Coordinate = typename decltype(Field::x)::value_type;

    /** Live fields and borrowed frames share the same component access. */
    template<typename Field>
    concept SoA = Real<Coordinate<Field>> &&
        (std::same_as<Field, Vec2SoA<Coordinate<Field>>> ||
         std::same_as<Field, Vec3SoA<Coordinate<Field>>> ||
         std::same_as<Field, Vec3SoAView<Coordinate<Field>>>);

    namespace detail
    {
        /** Check every component once before accessing it by particle index. */
        constexpr void check_size(std::size_t count, std::size_t size)
        {
            if (!numeric::matching_sizes(count, size))
                throw std::invalid_argument("Mass and coordinate counts must match");
        }

        /** Assemble one vector on demand. The returned range borrows the component arrays. */
        template<SoA Field>
        constexpr auto vectors(const Field& field)
        {
            using real = Coordinate<Field>;
            check_size(field.x.size(), field.y.size());
            if constexpr (requires { field.z; })
                check_size(field.x.size(), field.z.size());

            return std::views::iota(std::size_t{0}, field.x.size())
                 | std::views::transform([&field](std::size_t i)
            {
                if constexpr (requires { field.z; })
                    return Vec3<real>{field.x[i], field.y[i], field.z[i]};
                else
                    return Vec2<real>{field.x[i], field.y[i]};
            });
        }
    }
}
