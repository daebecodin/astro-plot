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

namespace nbody
{
    namespace detail
    {
        /** Copies start independent runs. Moves transfer the active recording identity. */
        struct RunId
        {
            static std::uint64_t next() noexcept
            {
                static std::atomic<std::uint64_t> counter{1};
                return counter.fetch_add(1, std::memory_order_relaxed);
            }

            std::uint64_t value = next();

            RunId() = default;
            RunId(const RunId&) noexcept : RunId() {}
            RunId(RunId&& other) noexcept : value(std::exchange(other.value, 0)) {}

            RunId& operator=(const RunId& other) noexcept
            {
                if (this != &other)
                    value = next();
                return *this;
            }

            RunId& operator=(RunId&& other) noexcept
            {
                if (this != &other)
                    value = std::exchange(other.value, 0);
                return *this;
            }
        };
    }

    /** Share initial conditions and gravity settings. Each run owns its solver and clock. */
    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    class Simulation
    {
        public:
            /** Start from the system's initial state using the supplied solver settings. */
            Simulation(std::shared_ptr<const System<real>> system, Solver solver,
                       std::type_identity_t<real> t0 = 0);

            void step() { solver_.step(forces_); }
            void step(real dt) { solver_.step(forces_, dt); }
            void solve_steps(std::size_t steps) { solver_.solve_steps(forces_, steps); }
            void solve(real duration) { solver_.solve(forces_, duration); }

            /** Fixed methods can choose how to handle a partial final step. */
            void solve(real duration, ode::EndpointPolicy policy)
                requires std::derived_from<Solver, ode::OdeFixed<Solver, real>>
            {
                solver_.solve(forces_, duration, policy);
            }

            /** Returning a trajectory starts a new recording at the current simulation time. */
            [[nodiscard]] Trajectory<real> record(real duration, Recorder<real>& recorder);
            [[nodiscard]] Trajectory<real> record_steps(std::size_t steps,
                                                        Recorder<real>& recorder);

            /** Supplying storage continues the recorder's cadence across calls. */
            void record(real duration, Recorder<real>& recorder,
                        RecordingStorage<real> auto& storage);
            void record_steps(std::size_t steps, Recorder<real>& recorder,
                              RecordingStorage<real> auto& storage);

            /** Restore the starting time, initial timestep and particles, and clear counters. */
            void reset();

            /** Borrow the live solution. Copy it to retain a snapshot across steps. */
            [[nodiscard]] const ode::State<real>& state() const noexcept
            {
                return solver_.get_sol();
            }
            [[nodiscard]] real time() const noexcept { return solver_.get_t(); }
            [[nodiscard]] const System<real>& system() const noexcept { return *forces_.system; }
            [[nodiscard]] const Solver& solver() const noexcept { return solver_; }

        private:
            /** Each simulation reuses its own tree, including during rejected trial steps. */
            struct Forces
            {
                std::shared_ptr<const System<real>> system;
                mutable BarnesHut<real> tree{};

                const auto& particles() const { return system->particles(); }
                const auto& config() const { return system->config(); }

                void operator()(real t, const ode::State<real>& state,
                                ode::Derivative<real>& out) const
                {
                    (*system)(t, state, out, tree);
                }
            } forces_;

            Solver solver_;
            real initial_time_;
            real initial_dt_;
            detail::RunId run_id_;

            Trajectory<real> start_recording(Recorder<real>& recorder) const;
            void record_run(Recorder<real>& recorder, RecordingStorage<real> auto& storage,
                            auto&& run);
    };
}

#include "simulation.tpp"
