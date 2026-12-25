#pragma once

#include "simulation.h"

#include <stdexcept>
#include <utility>

namespace nbody
{
    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    Simulation<real, Solver>::Simulation(std::shared_ptr<const System<real>> system, Solver solver,
                                         std::type_identity_t<real> t0)
        : forces_{std::move(system)}, solver_(std::move(solver)),
          initial_time_(t0), initial_dt_(solver_.get_dt())
    {
        if (!forces_.system)
            throw std::invalid_argument("Simulation requires a system");
        solver_.initialize(initial_time_, forces_.system->initial_state());
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    void Simulation<real, Solver>::reset()
    {
        solver_.reset(initial_time_, forces_.system->initial_state());
        solver_.set_dt(initial_dt_);
        run_id_ = detail::RunId{};
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    Trajectory<real> Simulation<real, Solver>::start_recording(Recorder<real>& recorder) const
    {
        recorder.reset();
        const auto& options = recorder.options();
        const auto ids = options.particles.empty() ? system().particles().ids() : recorder.ids();
        return Trajectory<real>(ids, options.velocities);
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    Trajectory<real> Simulation<real, Solver>::record(real duration, Recorder<real>& recorder)
    {
        ode::detail::target_time(time(), duration);
        auto history = start_recording(recorder);
        record(duration, recorder, history);
        return history;
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    Trajectory<real> Simulation<real, Solver>::record_steps(std::size_t steps,
                                                           Recorder<real>& recorder)
    {
        auto history = start_recording(recorder);
        record_steps(steps, recorder, history);
        return history;
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    void Simulation<real, Solver>::record(real duration, Recorder<real>& recorder,
                                          RecordingStorage<real> auto& storage)
    {
        ode::detail::target_time(time(), duration);
        record_run(recorder, storage, [&](auto& accepted)
        {
            solver_.solve(forces_, duration, accepted);
        });
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    void Simulation<real, Solver>::record_steps(std::size_t steps, Recorder<real>& recorder,
                                                RecordingStorage<real> auto& storage)
    {
        record_run(recorder, storage, [&](auto& accepted)
        {
            solver_.solve_steps(forces_, steps, accepted);
        });
    }

    template<math::Real real, typename Solver>
        requires std::derived_from<Solver, ode::OdeBase<Solver, real>>
    void Simulation<real, Solver>::record_run(Recorder<real>& recorder,
                                              RecordingStorage<real> auto& storage, auto&& run)
    {
        recorder.begin_run(forces_.system, solver_, run_id_.value);
        recorder.initial(time(), state(), storage);
        auto accepted = [&] { recorder.sample(time(), state(), storage); };
        try
        {
            run(accepted);
            recorder.final(time(), state(), storage);
        }
        catch (...)
        {
            /* Keep accepted samples, without publishing a failed step as a final frame. */
            try { recorder.end_run(solver_, storage); }
            catch (...) { /* Preserve the original solver or storage exception. */ }
            throw;
        }
        recorder.end_run(solver_, storage);
    }
}
