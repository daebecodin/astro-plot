#pragma once

#include "ode/core/ode_state.h"
#include "ode/core/ode_validation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace nbody::detail
{
    /** Evaluate the cubic matching both positions and velocities at the step boundaries.
     * With u = (t - t0) / h, x(u) = x0 + h u [v0 + u (b + u c)].
     */
    template<math::Real real>
    struct HermiteStep
    {
        real h;
        real u;

        constexpr std::pair<real, real> evaluate(real x0, real v0, real x1, real v1) const
        {
            const real slope = (x1 - x0) / h;
            const real b = 3 * slope - 2 * v0 - v1;
            const real c = v0 + v1 - 2 * slope;
            const real x = x0 + h * u * (v0 + u * (b + u * c));
            const real v = v0 + u * (2 * b + 3 * u * c);
            return {x, v};
        }

        void axis(const auto& x0, const auto& v0, const auto& x1, const auto& v1,
                  auto& x, auto& v) const
        {
            for (std::size_t i = 0; i < x.size(); ++i)
            {
                const auto [position, velocity] = evaluate(x0[i], v0[i], x1[i], v1[i]);
                x[i] = position;
                v[i] = velocity;
            }
        }

        void interpolate(const ode::State<real>& start, const ode::State<real>& end,
                         ode::State<real>& out) const
        {
            const auto& [p, v] = start;
            const auto& [q, w] = end;
            axis(p.x, v.x, q.x, w.x, out.pos.x, out.vel.x);
            axis(p.y, v.y, q.y, w.y, out.pos.y, out.vel.y);
            axis(p.z, v.z, q.z, w.z, out.pos.z, out.vel.z);
        }
    };

    /** Sample between accepted states without changing solver steps or evaluating forces. */
    template<math::Real real>
    class TimeSampler
    {
        public:
            explicit TimeSampler(real interval) : interval_(interval) {}

            /** Explicit targets use absolute simulation time in the solver's precision. */
            explicit TimeSampler(std::vector<real> times) : times_(std::move(times))
            {
                if (times_.empty())
                    throw std::invalid_argument("Empty recording schedule");
                for (std::size_t i = 0; i < times_.size(); ++i)
                {
                    const bool ordered = i == 0 || times_[i] > times_[i - 1];
                    if (!ordered || !math::numeric::finite(times_[i]))
                        throw std::invalid_argument("Expected finite, increasing times");
                }
            }

            [[nodiscard]] const auto& times() const noexcept { return times_; }

            /** Keep the schedule but discard the interpolation history. */
            void reset() noexcept { previous_ = {}; }

            /** A gap skips past requests. Report a requested start even if initial is off. */
            bool begin(real time, const ode::State<real>& state)
            {
                const bool restart = previous_.size() == 0 || time != start_;
                if (restart)
                    start_schedule(time);
                start_ = time;
                previous_ = state;
                return !times_.empty() && tick_ > 0 &&
                       math::numeric::equal_to(times_[tick_ - 1], time);
            }

            void sample(real time, const ode::State<real>& state, auto&& emit)
            {
                if (!ode::time_advances(start_, time) || !previous_.size())
                    throw std::invalid_argument("Time sampling needs increasing accepted states");
                while (next_ <= time || at_endpoint(time))
                {
                    emit_sample(time, state, emit);
                    advance_grid();
                }
                previous_ = state;
                start_ = time;
            }

        private:
            std::vector<real> times_;
            real interval_{}, origin_{}, start_{}, next_{};
            std::size_t tick_{};
            ode::State<real> previous_, interpolated_;

            void start_schedule(real time)
            {
                if (!times_.empty())
                    return seek(time);
                origin_ = time;
                tick_ = 1;
                next_ = ode::detail::next_time(time, interval_);
            }

            /** The first target after the current time may belong to a later call. */
            void seek(real time)
            {
                const auto next = std::ranges::upper_bound(times_, time);
                tick_ = static_cast<std::size_t>(next - times_.begin());
                next_ = target_time();
            }

            real target_time() const
            {
                if (times_.empty())
                    return std::fma(static_cast<real>(tick_), interval_, origin_);
                if (tick_ == times_.size())
                    return std::numeric_limits<real>::infinity();
                return times_[tick_];
            }

            /** Merge roundoff-sized gaps without merging distinct grid points. */
            bool at_endpoint(real time) const
            {
                /* Preserve distinct explicit targets even one representable value apart. */
                if (!times_.empty())
                    return math::numeric::equal_to(time, next_);
                const real scale = std::max(std::abs(time), std::abs(next_));
                const real tolerance = 4 * std::numeric_limits<real>::epsilon() * scale;
                return std::abs(next_ - time) <= std::min(tolerance, interval_ / 4);
            }

            void emit_sample(real time, const ode::State<real>& state, auto& emit)
            {
                if (at_endpoint(time))
                    return emit(time, state);
                const real h = time - start_;
                const HermiteStep<real> step{h, (next_ - start_) / h};
                interpolated_.resize(state.size());
                step.interpolate(previous_, state, interpolated_);
                emit(next_, interpolated_);
            }

            /** Derive each target from the origin to avoid cumulative addition error. */
            void advance_grid()
            {
                ++tick_;
                const real target = target_time();
                if (target <= next_)
                    throw std::range_error("Recording interval no longer advances time");
                next_ = target;
            }
    };
}
