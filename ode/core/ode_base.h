#pragma once

#include "math/concepts.h"
#include "ode_state.h"
#include "math/numerical.h"

#include <string>
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace ode
{
    /** @brief Common base for ODE solvers. The template parameter identifies the concrete solver for static dispatch. */
    template<typename Derived, math::Real real = double>
        class OdeBase
        {

            public:
                void initialize(real t, const State<real>& initial_state);

                void reset(real t, const State<real>& initial_state);

                [[nodiscard]] const std::string& get_name() const noexcept { return name_; }

                [[nodiscard]] const std::string& get_method() const noexcept { return method_; }

                [[nodiscard]] real get_t() const noexcept { return t_; }

                [[nodiscard]] real get_dt() const noexcept { return dt_; }

                [[nodiscard]] const State<real>& get_sol() const noexcept { return sol_; }

                [[nodiscard]] std::size_t get_size() const noexcept { return sol_.size(); }

                [[nodiscard]] std::size_t get_nstep() const noexcept { return nstep_; }

                [[nodiscard]] std::size_t get_neval() const noexcept { return neval_; }

                [[nodiscard]] std::size_t get_icheck() const noexcept { return icheck_; }

                [[nodiscard]] bool is_initialized() const noexcept { return initialized_; }

                void set_name(std::string name) { name_ = std::move(name); }

                void set_dt(real dt) 
                {
                    const bool dt_valid = math::numeric::positive_finite(dt);
                    if (!(dt_valid))
                    {
                        throw std::invalid_argument("Timestep must be positive and finite");
                    }
                    dt_ = dt; 
                }

                void set_icheck(std::size_t icheck) noexcept
                { 
                    icheck_ = icheck; 
                }

            protected:
                std::string name_;
                std::string method_;
                real t_ {};
                real dt_ {};
                State<real> sol_;
                std::size_t nstep_ {};
                std::size_t neval_ {};
                std::size_t icheck_ {100};
                bool initialized_ {false};

                OdeBase(std::string name, std::string method, real dt);

                [[nodiscard]] bool should_check_integrity() const noexcept;

                void check_sol_integrity() const;

                void check_pre_solve(real duration) const;

        };
}

#include "ode_base.tpp"
