/** @file */
#pragma once

#include "physical_validation.h"
#include "grav.h"

#include "concepts.h"
#include "numerical.h"
#include "vec3_soa.h"

#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

namespace astro::math::orbit
{
    /**
     * Order bodies from the primary outward. Slot zero stores the system barycenter.
     * For i > 0, qᵢ = rᵢ − Rᵢ₋₁ relative to the interior barycenter. Velocities use the same map.
     * Rebuild after changing masses, body order or G.
     */
    template<floating_point real>
    class jacobi_transform
    {
        public:
            /**
             * Precompute from positive G and a positive primary mass. Later masses may be zero.
             * The transform retains no reference to the input span.
             */
            explicit jacobi_transform(std::span<const real> masses, grav::constant_type<real> G)
            {
                const bool valid_primary =
                    !masses.empty() && physical::valid_primary_mass(masses[0]);
                if (!valid_primary || !physical::valid_gravitational_constant(G))
                {
                    throw std::invalid_argument(
                        "Jacobi coordinates require a positive primary mass and G");
                }

                entries_.reserve(masses.size());
                real total{};
                for (const real mass : masses)
                {
                    total += mass;
                    append_mass(mass, total, G);
                }
            }

            /** μᵢ = G times the cumulative mass through i. Slot zero has no relative orbit. */
            [[nodiscard]] real gravitational_parameter(std::size_t i) const
            {
                if (i == 0)
                {
                    throw std::out_of_range("The barycenter has no relative orbit");
                }
                return entries_.at(i).mu;
            }

            /** Convert inertial positions or velocities to Jacobi coordinates in place. */
            void to_jacobi(vec3_soa<real>& values) const
            {
                validate(values);
                auto& [x, y, z] = values;
                for (auto* axis : {&x, &y, &z})
                {
                    real center = (*axis)[0];
                    for (std::size_t i = 1; i < entries_.size(); ++i)
                    {
                        /* Subtract the interior barycenter before including body i in the running center. */
                        (*axis)[i] -= center;
                        center += entries_[i].fraction * (*axis)[i];
                    }
                    (*axis)[0] = center;
                }
            }

            /** Undo the barycenter updates in reverse order. */
            void to_inertial(vec3_soa<real>& values) const
            {
                validate(values);
                auto& [x, y, z] = values;
                for (auto* axis : {&x, &y, &z})
                {
                    real center = (*axis)[0];
                    for (std::size_t i = entries_.size() - 1; i > 0; --i)
                    {
                        /* Recover the interior barycenter before restoring the inertial coordinate. */
                        center -= entries_[i].fraction * (*axis)[i];
                        (*axis)[i] += center;
                    }
                    (*axis)[0] = center;
                }
            }

        private:
            void append_mass(real mass, real total, grav::constant_type<real> G)
            {
                const real mu = grav::gravitational_parameter(total, G);
                const bool valid = physical::valid_mass(mass) && numeric::positive_finite(mu);
                if (!valid)
                {
                    throw std::invalid_argument(
                        "Invalid mass or cumulative gravitational parameter");
                }
                entries_.push_back({mass / total, mu});
            }

            struct entry_type
            {
                real fraction;
                real mu;
            };
            std::vector<entry_type> entries_;

            void validate(const vec3_soa<real>& values) const
            {
                const bool compatible = !entries_.empty() && equal_dimensions(values)
                                     && values.size() == entries_.size();
                if (!compatible)
                {
                    throw std::invalid_argument("Jacobi transform requires one vector per mass");
                }
            }
    };
}
