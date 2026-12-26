#pragma once

#include "recorder.h"
#include "trajectory.h"
#include "ode/core/ode_fixed.h"
#include "system/system.h"

#include <atomic>
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace astro::nbody
{
    namespace detail
    {
        /** Copies start independent runs. Moves transfer the active recording identity. */
        struct run_identity
        {
            static std::uint64_t next() noexcept
            {
                static std::atomic<std::uint64_t> counter{1};
                return counter.fetch_add(1, std::memory_order_relaxed);
            }

            std::uint64_t value = next();

            run_identity() = default;
            run_identity(const run_identity&) noexcept : run_identity() {}
            run_identity(run_identity&& other) noexcept : value(std::exchange(other.value, 0)) {}

            run_identity& operator=(const run_identity& other) noexcept
            {
                if (this != &other)
                    value = next();
                return *this;
            }

            run_identity& operator=(run_identity&& other) noexcept
            {
                if (this != &other)
                    value = std::exchange(other.value, 0);
                return *this;
            }
        };
    }

    /** Share initial conditions and gravity settings. Each run owns its solver and clock. */
    template<math::floating_point real, typename Solver>
        requires std::derived_from<Solver, ode::ode_base<Solver, real>>
    class simulation
    {
        public:
            /** Start from the system's initial state using the supplied solver settings. */
            simulation(std::shared_ptr<const nbody::system<real>> system, Solver solver,
                       std::type_identity_t<real> t0 = 0);

            void step() { solver_.step(forces_); }
            void step(real dt) { solver_.step(forces_, dt); }
            void step(duration dt) { step(system().time_value(dt)); }
            void solve(duration span) { solve(system().time_value(span)); }
            void solve_steps(std::size_t steps) { solver_.solve_steps(forces_, steps); }
            void solve(real duration) { solver_.solve(forces_, duration); }

            /** Fixed methods can choose how to handle a partial final step. */
            void solve(real duration, ode::endpoint_policy policy)
                requires std::derived_from<Solver, ode::ode_fixed<Solver, real>>
            {
                solver_.solve(forces_, duration, policy);
            }

            void solve(duration span, ode::endpoint_policy policy)
                requires std::derived_from<Solver, ode::ode_fixed<Solver, real>>
            {
                solve(system().time_value(span), policy);
            }

            /** One-shot recordings own their cadence. Segmented output uses a shared recorder. */
            [[nodiscard]] trajectory<real> record(real span, record_options options = {})
            {
                recorder<real> capture(std::move(options));
                return record(span, capture);
            }

            [[nodiscard]] trajectory<real> record_steps(std::size_t steps,
                                                        record_options options = {})
            {
                recorder<real> capture(std::move(options));
                return record_steps(steps, capture);
            }

            [[nodiscard]] trajectory<real> record(duration span, record_options options = {})
            {
                return record(system().time_value(span), std::move(options));
            }

            [[nodiscard]] trajectory<real> record(duration span, recorder<real>& capture)
            {
                return record(system().time_value(span), capture);
            }

            void record(duration span, recorder<real>& capture,
                        recording_storage<real> auto& storage)
            {
                record(system().time_value(span), capture, storage);
            }

            /** Returning a trajectory starts a new recording at the current simulation time. */
            [[nodiscard]] trajectory<real> record(real duration, recorder<real>& recorder);
            [[nodiscard]] trajectory<real> record_steps(std::size_t steps,
                                                        recorder<real>& recorder);

            /** Supplying storage continues the recorder's cadence across calls. */
            void record(real duration, recorder<real>& recorder,
                        recording_storage<real> auto& storage);
            void record_steps(std::size_t steps, recorder<real>& recorder,
                              recording_storage<real> auto& storage);

            /** Restore the starting time, initial timestep and particles, and clear counters. */
            void reset();

            /** Borrow the live solution. Copy it to retain a snapshot across steps. */
            [[nodiscard]] const ode::state<real>& state() const noexcept
            {
                return solver_.get_sol();
            }
            [[nodiscard]] real time() const noexcept { return solver_.get_t(); }
            [[nodiscard]] const nbody::system<real>& system() const noexcept
            {
                return *forces_.system;
            }
            [[nodiscard]] const Solver& solver() const noexcept { return solver_; }

        private:
            /** Each simulation reuses its own tree, including during rejected trial steps. */
            struct force_evaluator
            {
                std::shared_ptr<const nbody::system<real>> system;
                mutable barnes_hut<real> tree{};

                const auto& particles() const { return system->particles(); }
                const auto& config() const { return system->config(); }

                void operator()(real t, const ode::state<real>& state,
                                ode::derivative<real>& out) const
                {
                    (*system)(t, state, out, tree);
                }
            } forces_;

            Solver solver_;
            real initial_time_;
            real initial_dt_;
            detail::run_identity run_id_;

            trajectory<real> start_recording(recorder<real>& recorder) const;
            void record_run(recorder<real>& recorder, recording_storage<real> auto& storage,
                            auto&& run);
    };

    /** Resolve physical steps at construction. Standalone solvers still take numerical steps. */
    template<typename Solver, math::floating_point real>
    auto make_simulation(std::shared_ptr<const system<real>> source, std::type_identity_t<real> dt)
    {
        return simulation(std::move(source), Solver(dt));
    }

    template<typename Solver, math::floating_point real>
    auto make_simulation(std::shared_ptr<const system<real>> source, duration dt)
    {
        if (!source)
            throw std::invalid_argument("Simulation requires a system");
        const real step = source->time_value(dt);
        return make_simulation<Solver>(std::move(source), step);
    }
}

#include "simulation.tpp"
