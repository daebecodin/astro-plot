#pragma once

#include "math/concepts.h"

#include <array>
#include <cstddef>

namespace astro::ode::coefficients
{
    /** Left Radau nodes on [0, 1] and the Newton corrections for acceleration. */
    template<math::floating_point real>
    struct gr15
    {
        /** 7! aligns PRS23 with the seventh coefficient for circular orbits. */
        static constexpr real prs23_scale = 5040;

        static constexpr std::array<real, 8> nodes {
            0, real{0.0562625605369221464656521910318L}, real{0.180240691736892364987579942780L},
            real{0.352624717113169637373907769648L}, real{0.547153626330555383001448554766L},
            real{0.734210177215410531523210605558L}, real{0.885320946839095768090359771030L},
            real{0.977520613561287501891174488626L}
        };

        /** Row i adds a unit correction at node i and zero at every earlier node.
         * Expand the product of (s - c_j)/(c_i - c_j) for j < i. The constant is zero.
         */
        static constexpr auto correction = [] {
            std::array<std::array<real, 7>, 8> rows{};
            for (std::size_t i = 1; i < nodes.size(); ++i)
            {
                auto& row = rows[i];
                row[0] = 1 / nodes[i];
                for (std::size_t j = 1; j < i; ++j)
                {
                    const real gap = nodes[i] - nodes[j];
                    for (std::size_t k = j; k > 0; --k)
                        row[k] = (row[k-1] - nodes[j] * row[k]) / gap;
                    row[0] *= -nodes[j] / gap;
                }
            }
            return rows;
        }();

        /** Binomial factors for translating the polynomial to the next step. */
        static constexpr auto binomial = [] {
            std::array<std::array<unsigned, 8>, 8> rows{};
            for (std::size_t i = 0; i < rows.size(); ++i)
            {
                rows[i][0] = rows[i][i] = 1;
                for (std::size_t j = 1; j < i; ++j)
                    rows[i][j] = rows[i-1][j-1] + rows[i-1][j];
            }
            return rows;
        }();
    };
}
