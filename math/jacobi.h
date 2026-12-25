/**
 * @file jacobi.h
 * @brief Mass-weighted Jacobi coordinates for hierarchical N-body systems.
 */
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

namespace math::orbit
{
    /**
     * @brief Convert positions or velocities in place using a fixed body ordering.
     * @tparam real Floating-point coordinate and mass type.
     *
     * Body zero is the primary. Order the other bodies from inner to outer.
     * With \f$M_i=\sum_{j=0}^i m_j\f$ and interior barycenter \f$R_i\f$,
     * Jacobi slot zero stores the system barycenter and
     * \f$q_i=r_i-R_{i-1}\f$ for \f$i>0\f$. The same linear map applies to velocities.
     * Rebuild the transform after changing masses, their order or G.
     */
    template<Real real>
    class JacobiTransform
    {
        public:
            /**
             * @brief Precompute mass fractions and Kepler parameters without retaining the input span.
             * @param masses Positive primary mass followed by nonnegative masses, including tracers.
             * @param G Positive gravitational constant in the simulation's units.
             * @throws std::invalid_argument If masses, G or derived parameters are invalid.
             */
            explicit JacobiTransform(std::span<const real> masses, grav::constant_type<real> G)
            {
                const bool valid_primary = !masses.empty() && physical::valid_primary_mass(masses[0]);
                if (!valid_primary || !physical::valid_gravitational_constant(G))
                {
                    throw std::invalid_argument("Jacobi coordinates require a positive primary mass and G");
                }

                entries_.reserve(masses.size());
                real total{};
                for (const real mass : masses)
                {
                    total += mass;
                    append_mass(mass, total, G);
                }
            }

            /** @brief Return \f$\mu_i=G M_i\f$ for a relative orbit. Slot zero drifts freely. */
            [[nodiscard]] real gravitational_parameter(std::size_t i) const
            {
                if (i == 0)
                {
                    throw std::out_of_range("The barycenter has no relative orbit");
                }
                return entries_.at(i).mu;
            }

            /** @brief Replace inertial coordinates with Jacobi coordinates. */
            void to_jacobi(Vec3SoA<real>& values) const
            {
                validate(values);
                auto& [x, y, z] = values;
                for (auto* axis : {&x, &y, &z})
                {
                    real center = (*axis)[0];
                    for (std::size_t i = 1; i < entries_.size(); ++i)
                    {
                        (*axis)[i] -= center;
                        center += entries_[i].fraction * (*axis)[i];
                    }
                    (*axis)[0] = center;
                }
            }

            /** @brief Undo the mass-weighted center updates in reverse body order. */
            void to_inertial(Vec3SoA<real>& values) const
            {
                validate(values);
                auto& [x, y, z] = values;
                for (auto* axis : {&x, &y, &z})
                {
                    real center = (*axis)[0];
                    for (std::size_t i = entries_.size() - 1; i > 0; --i)
                    {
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
                    throw std::invalid_argument("Invalid mass or cumulative gravitational parameter");
                }
                entries_.push_back({mass / total, mu});
            }

            struct Entry
            {
                real fraction;
                real mu;
            };
            std::vector<Entry> entries_;

            void validate(const Vec3SoA<real>& values) const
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
