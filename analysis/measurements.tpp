#pragma once

#include "measurements.h"

namespace astro::analysis::detail
{
    /** A single borrowed frame. Only velocity-dependent measurements request velocities. */
    template<math::floating_point real>
    struct sample_view
    {
        real time;
        std::span<const real> masses;
        vec3_soa_view<real> positions;
        std::optional<vec3_soa_view<real>> velocities;
        const nbody::system_config<real>& config;

        constexpr const auto& velocity() const
        {
            if (!velocities)
                throw std::invalid_argument("This measurement requires recorded velocities");
            return *velocities;
        }

        constexpr real kinetic_energy() const
        {
            return math::mech::kinetic_energy(masses, velocity());
        }

        constexpr real potential_energy() const
        {
            return math::grav::gravitational_potential_energy(
                masses, positions, config.softening, config.G);
        }

        constexpr real total_energy() const
        {
            const real kinetic = kinetic_energy();
            return math::mech::total_energy(kinetic, potential_energy());
        }

        constexpr vec3<real> linear_momentum() const
        {
            return math::mech::linear_momentum(masses, velocity());
        }

        constexpr vec3<real> angular_momentum() const
        {
            return math::mech::angular_momentum(masses, positions, velocity());
        }

        constexpr vec3<real> center_of_mass() const
        {
            return math::mech::center_of_mass(masses, positions);
        }

        constexpr vec3<real> center_of_mass_velocity() const
        {
            return math::mech::center_of_mass_velocity(masses, velocity());
        }

        constexpr measurements<real> measure() const
        {
            return {.time = time, .kinetic = kinetic_energy(), .potential = potential_energy(),
                    .momentum = linear_momentum(), .angular_momentum = angular_momentum(),
                    .center = center_of_mass(), .center_velocity = center_of_mass_velocity()};
        }
    };

    template<math::floating_point real>
    constexpr vec3_soa_view<real> view(const vec3_soa<real>& field)
    {
        return field.view(0, field.size());
    }

    template<math::floating_point real>
    constexpr vec3_soa_view<real> view(vec3_soa_view<real> field) { return field; }

    template<math::floating_point real, typename Solver>
    sample_view<real> sample(const nbody::simulation<real, Solver>& sim)
    {
        const auto& [pos, vel] = sim.state();
        const auto& system = sim.system();
        return {sim.time(), system.particles().masses(), view(pos), view(vel), system.config()};
    }

    /** Resolve the mass order once per series, including reordered full selections. */
    template<math::floating_point real>
    class recorded_system
    {
        const nbody::trajectory<real>& history_;
        std::vector<real> masses_;

        public:
            explicit recorded_system(const nbody::trajectory<real>& history) : history_(history)
            {
                const auto& run = history.metadata();
                if (!run || !run->settings)
                    throw std::invalid_argument("System measurements require run metadata");

                const auto& settings = *run->settings;
                const auto id = &nbody::recorded_particle<real>::id;
                const bool complete = settings.system_size == history.particle_count() &&
                    std::ranges::equal(settings.particles, history.ids(), {}, id);
                if (!complete)
                    throw std::invalid_argument("System measurements require all particles");

                masses_.reserve(settings.system_size);
                for (const auto& particle : settings.particles)
                    masses_.push_back(particle.mass);
            }

            sample_view<real> at(std::size_t index) const
            {
                const auto [time, positions, velocities] = history_.frame(index);
                return {time, masses_, positions, velocities,
                        history_.metadata()->settings->gravity};
            }
    };

    /** Project one quantity per frame and preserve irregular recording times. */
    template<typename Source, math::floating_point real, typename Evaluate, typename... Args>
    auto make_series(const nbody::trajectory<real>& history, Evaluate evaluate, Args... args)
    {
        using Frame = decltype(std::declval<const Source&>().at(0));
        using Value = std::invoke_result_t<Evaluate, const Frame&>;
        time_series<real, Value> result;
        const auto count = history.frame_count();
        if (!count)
            return result;

        const Source source(history, args...);
        result.times.reserve(count);
        result.values.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto frame = source.at(i);
            result.times.push_back(frame.time);
            result.values.push_back(evaluate(frame));
        }
        return result;
    }

    template<typename Evaluate>
    template<math::floating_point real, typename Solver>
    auto
    measurement_function<Evaluate>::operator()(const nbody::simulation<real, Solver>& sim) const
    {
        return evaluate(sample(sim));
    }

    template<typename Evaluate>
    template<math::floating_point real>
    auto measurement_function<Evaluate>::operator()(const nbody::trajectory<real>& history,
                                        std::size_t index) const
    {
        const recorded_system system(history);
        return evaluate(system.at(index));
    }

    template<typename Evaluate>
    template<math::floating_point real>
    auto measurement_function<Evaluate>::operator()(const nbody::trajectory<real>& history) const
    {
        return make_series<recorded_system<real>>(history, evaluate);
    }
}

namespace astro::analysis
{
    /** Exact system energy includes every massive pair, even for Barnes–Hut runs. */
    template<math::floating_point real, typename Field>
        requires (std::same_as<Field, vec3_soa<real>> || std::same_as<Field, vec3_soa_view<real>>)
    [[nodiscard]] constexpr measurements<real> measure(
        real time, std::span<const std::type_identity_t<real>> masses,
        const Field& positions, const Field& velocities, const nbody::system_config<real>& config)
    {
        const detail::sample_view<real> frame{time, masses, detail::view(positions),
                                         detail::view(velocities), config};
        return frame.measure();
    }

    template<math::floating_point real, typename Solver>
    [[nodiscard]] measurements<real> measure(const nbody::simulation<real, Solver>& sim)
    {
        return detail::sample(sim).measure();
    }

    template<math::floating_point real>
    [[nodiscard]] measurements<real> measure(
        const nbody::trajectory<real>& history, std::size_t index)
    {
        const detail::recorded_system system(history);
        return system.at(index).measure();
    }
}
