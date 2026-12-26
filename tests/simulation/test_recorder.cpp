#include "simulation/simulation.h"
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <array>
#include <limits>
#include <utility>

namespace
{
    using namespace astro;
    using Id = particle::particle_id;

    /** An append-only consumer needs no dependency on trajectory storage. */
    template<math::floating_point real>
    struct Sink
    {
        std::vector<real> times;
        const ode::state<real>* source{};
        bool fail{};

        void append(real time, const ode::state<real>& state)
        {
            if (fail)
                throw std::runtime_error("Write failed");
            times.push_back(time);
            source = &state;
        }
    };

    static_assert(nbody::recording_storage<Sink<double>, double>);
    static_assert(!nbody::recording_storage<Sink<double>, float>);

    template<math::floating_point real>
    class RecorderTest : public ::testing::Test
    {
        protected:
            std::shared_ptr<const nbody::system<real>> system;

            void SetUp() override
            {
                particle::particle_batch<real> bodies;
                bodies.add({"A", 0, 0, {1, 0, 0}, {0, 1, 0}});
                const auto removed = bodies.add({"B", 0, 0, {2, 0, 0}, {0, 2, 0}});
                bodies.add({"C", 0, 0, {3, 0, 0}, {0, 3, 0}});
                bodies.add({"D", 0, 0, {4, 0, 0}, {0, 4, 0}});
                bodies.erase(removed);
                system = nbody::make_system(bodies);
            }

            auto fixed() const
            {
                return nbody::simulation(system, ode::ode_euler<real>(0.25));
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(RecorderTest, Scalars);

    TYPED_TEST(RecorderTest, SelectedParticlesKeepRequestedOrderAndVelocities)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({
            .save_every = 2, .particles = {Id{3}, Id{0}}, .velocities = true
        });
        auto data = sim.record_steps(3, recorder);
        ASSERT_EQ(data.frame_count(), 3u);
        EXPECT_EQ(data.frame(1).time, 0.5);
        EXPECT_EQ(data.frame(2).time, 0.75);
        EXPECT_EQ(data.frame(2).positions.y[0], 3);
        EXPECT_EQ(data.velocity(1, Id{0}).y, 1);
        EXPECT_EQ(data.ids()[0], Id{3});
        EXPECT_EQ(data.particle_count(), 2u);
    }

    TYPED_TEST(RecorderTest, ContinuationKeepsCadenceWithoutBoundaryDuplicates)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.save_every = 3});
        auto data = sim.record(0.5, recorder);
        sim.record_steps(4, recorder, data);
        const std::array expected{0., 0.5, 0.75, 1.5};
        ASSERT_EQ(data.frame_count(), expected.size());
        EXPECT_EQ(recorder.sample_count(), expected.size());
        for (std::size_t i = 0; i < expected.size(); ++i)
            EXPECT_EQ(data.frame(i).time, expected[i]);
        EXPECT_FALSE(data.has_velocities());
    }

    TYPED_TEST(RecorderTest, InitializesStorageOnceBeforeAnyFrames)
    {
        struct Destination : Sink<TypeParam>
        {
            std::size_t starts{};
            void initialize(std::span<const Id> ids, bool velocities)
            {
                EXPECT_TRUE(this->times.empty());
                ASSERT_EQ(ids.size(), 2u);
                EXPECT_EQ(ids[0], Id{3});
                EXPECT_EQ(ids[1], Id{0});
                EXPECT_TRUE(velocities);
                ++starts;
            }
        };

        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({
            .particles = {Id{3}, Id{0}}, .velocities = true, .initial = false, .final = false
        });
        Destination sink;
        sim.record_steps(0, recorder, sink);
        EXPECT_EQ(sink.starts, 1u);
        sim.record_steps(2, recorder, sink);
        EXPECT_EQ(sink.starts, 1u);
        EXPECT_EQ(sink.times.size(), 2u);
    }

    TYPED_TEST(RecorderTest, DisabledBoundariesAndBorrowedState)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.save_every = 2, .initial = false, .final = false});
        Sink<TypeParam> sink;
        sim.record_steps(1, recorder, sink);
        EXPECT_TRUE(sink.times.empty());
        sim.record(0.5, recorder, sink);
        EXPECT_EQ(sink.times, std::vector<TypeParam>{0.5});
        EXPECT_EQ(sink.source, &sim.state());
    }

    TYPED_TEST(RecorderTest, ZeroStepsAndFreshTrajectories)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder;
        auto first = sim.record_steps(0, recorder);
        EXPECT_EQ(first.frame_count(), 1u);
        auto second = sim.record(0.1, recorder);
        EXPECT_EQ(second.frame_count(), 1u);
        EXPECT_EQ(sim.time(), 0);
        EXPECT_EQ(recorder.sample_count(), 1u);
    }

    TYPED_TEST(RecorderTest, InvalidOptionsAndMissingIds)
    {
        using recorder_type = nbody::recorder<TypeParam>;
        EXPECT_THROW((void)recorder_type({.save_every = 0}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({.particles = {Id{2}, Id{2}}}), std::invalid_argument);
        auto sim = this->fixed();
        recorder_type recorder({.particles = {Id{1}}});
        EXPECT_THROW((void)sim.record(1, recorder), std::out_of_range);
        EXPECT_EQ(sim.time(), 0);
    }

    TYPED_TEST(RecorderTest, RejectsIncompatibleStorageBeforeStepping)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder;
        const std::array ids{Id{3}, Id{2}, Id{0}};
        nbody::trajectory<TypeParam> wrong_order(ids);
        nbody::trajectory<TypeParam> wrong_fields(sim.system().particles().ids(), true);
        EXPECT_THROW(sim.record(1, recorder, wrong_order), std::invalid_argument);
        EXPECT_THROW(sim.record(1, recorder, wrong_fields), std::invalid_argument);
        EXPECT_THROW(sim.record(0, recorder, wrong_order), std::invalid_argument);
        EXPECT_EQ(recorder.sample_count(), 0u);
        EXPECT_EQ(sim.time(), 0);
    }

    TYPED_TEST(RecorderTest, CleanupFailurePreservesOriginalException)
    {
        struct BrokenSink : Sink<TypeParam>
        {
            void set_metadata(const nbody::run_metadata<TypeParam>&)
            {
                throw std::logic_error("Metadata unavailable");
            }
        };
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.initial = false});
        BrokenSink sink;
        sink.fail = true;
        EXPECT_THROW(sim.record_steps(1, recorder, sink), std::runtime_error);
        EXPECT_EQ(recorder.metadata()->counts.accepted, 1u);
        EXPECT_EQ(recorder.metadata()->samples, 0u);
    }

    TYPED_TEST(RecorderTest, FailedWriteDoesNotPublishSample)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.initial = false});
        Sink<TypeParam> sink;
        sink.fail = true;
        EXPECT_THROW(sim.record_steps(1, recorder, sink), std::runtime_error);
        EXPECT_EQ(recorder.sample_count(), 0u);
        EXPECT_EQ(sim.time(), 0.25);
        sink.fail = false;
        recorder.final(sim.time(), sim.state(), sink);
        EXPECT_EQ(recorder.sample_count(), 1u);
    }

    TYPED_TEST(RecorderTest, ResetStartsIndependentSamplingSchedule)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.save_every = 3, .final = false});
        auto first = sim.record_steps(4, recorder);
        sim.reset();
        EXPECT_THROW(sim.record_steps(1, recorder, first), std::invalid_argument);
        recorder.reset();
        EXPECT_EQ(recorder.sample_count(), 0u);
        Sink<TypeParam> sink;
        sim.record_steps(2, recorder, sink);
        EXPECT_EQ(sink.times, std::vector<TypeParam>{0});
    }

    TYPED_TEST(RecorderTest, AdaptiveFinalRemainderCanBeBelowMinimum)
    {
        ode::ode_gr15<TypeParam> solver(1);
        solver.set_dt_bounds(1, 2);
        nbody::simulation run(this->system, solver, 3);
        nbody::recorder<TypeParam> recorder;
        auto history = run.record(1.25, recorder);
        ASSERT_EQ(history.frame_count(), 3u);
        EXPECT_EQ(history.frame(1).time, 4);
        EXPECT_EQ(history.frame(2).time, 4.25);
        EXPECT_EQ(run.solver().get_dt(), 1);
    }

    TYPED_TEST(RecorderTest, ManualSamplingRequiresInitializationAndValidTimes)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder;
        Sink<TypeParam> sink;
        EXPECT_THROW(recorder.sample(0, sim.state(), sink), std::logic_error);
        recorder.initialize(sim.system());
        const auto invalid = std::numeric_limits<TypeParam>::quiet_NaN();
        EXPECT_THROW(recorder.initial(invalid, sim.state(), sink), std::invalid_argument);
        EXPECT_THROW(recorder.sample(1, {}, sink), std::invalid_argument);
        EXPECT_EQ(recorder.sample_count(), 0u);
    }

    TYPED_TEST(RecorderTest, MultipleTimeSamplesPerStepAndOrderedSelection)
    {
        auto sim = this->fixed();
        sim.step();
        nbody::recorder<TypeParam> recorder({
            .save_interval = 0.0625, .particles = {Id{3}, Id{0}}, .velocities = true
        });
        auto data = sim.record_steps(2, recorder);
        ASSERT_EQ(data.frame_count(), 9u);
        for (std::size_t i = 0; i < data.frame_count(); ++i)
        {
            const auto frame = data.frame(i);
            EXPECT_EQ(frame.time, 0.25 + i * 0.0625);
            EXPECT_EQ(frame.positions.y[0], 4 * frame.time);
            EXPECT_EQ(frame.positions.y[1], frame.time);
            EXPECT_EQ(frame.velocities->y[0], 4);
        }
        EXPECT_EQ(sim.solver().get_nstep(), 3u);
    }

    TYPED_TEST(RecorderTest, GridPersistsAcrossOffGridFinalFrames)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({.save_interval = 0.375});
        auto data = sim.record_steps(2, recorder);
        sim.record_steps(4, recorder, data);
        const std::array expected{0., 0.375, 0.5, 0.75, 1.125, 1.5};
        ASSERT_EQ(data.frame_count(), expected.size());
        for (std::size_t i = 0; i < expected.size(); ++i)
            EXPECT_EQ(data.frame(i).time, expected[i]);
    }

    TYPED_TEST(RecorderTest, SparseGridDetectsResetEvenBeforeFirstWrite)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder({
            .save_interval = 1.0, .initial = false, .final = false
        });
        auto data = sim.record_steps(2, recorder);
        ASSERT_EQ(data.frame_count(), 0u);
        sim.reset();
        EXPECT_THROW(sim.record_steps(1, recorder, data), std::invalid_argument);
        EXPECT_EQ(sim.time(), 0);
    }

    TYPED_TEST(RecorderTest, InvalidOrUnrepresentableIntervalsFailBeforeStepping)
    {
        using recorder_type = nbody::recorder<TypeParam>;
        const auto nan = std::numeric_limits<double>::quiet_NaN();
        EXPECT_THROW((void)recorder_type({.save_interval = nan}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({.save_interval = 0}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({.save_every = 3, .save_interval = 1}), std::invalid_argument);
        auto sim = this->fixed();
        sim.step();
        recorder_type tiny({.save_interval = std::numeric_limits<TypeParam>::min()});
        EXPECT_THROW((void)sim.record_steps(1, tiny), std::range_error);
        EXPECT_EQ(sim.time(), 0.25);
    }

    TYPED_TEST(RecorderTest, MetadataFollowsSelectedColumnsAndOnlyCountsRecordedWork)
    {
        auto sim = this->fixed();
        sim.step();
        nbody::recorder<TypeParam> recorder({
            .save_interval = 0.125, .particles = {Id{3}, Id{0}},
            .units = {.length = "km", .mass = "kg", .time = "s"}
        });
        auto data = sim.record_steps(2, recorder);
        sim.step();
        sim.record_steps(1, recorder, data);
        recorder.reset();
        ASSERT_TRUE(data.metadata());
        const auto& run = *data.metadata();
        EXPECT_EQ(run.start_time, 0.25);
        EXPECT_EQ(run.end_time, 1.25);
        EXPECT_EQ(run.counts.accepted, 3u);
        EXPECT_EQ(run.counts.evaluations, 3u);
        EXPECT_EQ(run.samples, data.frame_count());
        EXPECT_EQ(run.settings->system_size, 3u);
        EXPECT_EQ(run.settings->units.length, "km");
        EXPECT_EQ(run.settings->initial_dt, 0.25);
        EXPECT_EQ(run.settings->save_interval, 0.125);
        EXPECT_FALSE(run.settings->adaptive);
        ASSERT_EQ(run.settings->particles.size(), 2u);
        EXPECT_EQ(run.settings->particles[0].name, "D");
        EXPECT_EQ(run.settings->particles[1].id, Id{0});
    }

    TYPED_TEST(RecorderTest, AdaptiveTimeGridPreservesAcceptedStepsAndCounters)
    {
        nbody::simulation sim(this->system, ode::ode_gr15<TypeParam>(0.25), 2);
        auto reference = sim;
        nbody::recorder<TypeParam> recorder({.save_interval = 0.1});
        auto data = sim.record(1, recorder);
        reference.solve(1);
        ASSERT_EQ(data.frame_count(), 11u);
        EXPECT_EQ(data.frame(10).time, sim.time());
        EXPECT_EQ(sim.solver().get_dt(), reference.solver().get_dt());
        EXPECT_EQ(sim.state().pos.y, reference.state().pos.y);
        ASSERT_TRUE(data.metadata()->settings->adaptive);
        EXPECT_EQ(data.metadata()->settings->adaptive->controller, "PRS23");
        EXPECT_EQ(data.metadata()->counts.evaluations, reference.solver().get_neval());
        EXPECT_EQ(data.metadata()->counts.accepted, reference.solver().get_nstep());
    }

    TYPED_TEST(RecorderTest, IndependentRunsCannotContinueAtMatchingTime)
    {
        auto original = this->fixed();
        nbody::recorder<TypeParam> recorder;
        auto data = original.record_steps(1, recorder);
        nbody::simulation other(this->system, ode::ode_euler<TypeParam>(0.25), 0.25);
        EXPECT_THROW(other.record(1, recorder, data), std::invalid_argument);
        EXPECT_EQ(other.time(), 0.25);
        EXPECT_EQ(other.solver().get_nstep(), 0u);
        EXPECT_EQ(data.frame_count(), 2u);
        original.record_steps(1, recorder, data);
        EXPECT_EQ(data.frame_count(), 3u);
    }

    TYPED_TEST(RecorderTest, CopiesStartNewRunsAndMovesTransferRecording)
    {
        auto original = this->fixed();
        nbody::recorder<TypeParam> recorder;
        auto data = original.record_steps(1, recorder);
        auto copy = original;
        EXPECT_THROW(copy.record_steps(1, recorder, data), std::invalid_argument);
        auto assigned = this->fixed();
        assigned = original;
        EXPECT_THROW(assigned.record_steps(1, recorder, data), std::invalid_argument);

        auto moved = std::move(original);
        moved.record_steps(1, recorder, data);
        assigned = std::move(moved);
        assigned.record(0.25, recorder, data);
        EXPECT_EQ(assigned.time(), 0.75);
        EXPECT_EQ(data.frame_count(), 4u);
        EXPECT_EQ(data.metadata()->counts.accepted, 3u);
    }

    TYPED_TEST(RecorderTest, ResetAtSameTimeRequiresFreshRecording)
    {
        auto sim = this->fixed();
        nbody::recorder<TypeParam> recorder;
        auto history = sim.record_steps(0, recorder);
        sim.reset();
        EXPECT_THROW(sim.record_steps(1, recorder, history), std::invalid_argument);
        EXPECT_EQ(sim.time(), 0);
        recorder.reset();
        Sink<TypeParam> sink;
        sim.record_steps(1, recorder, sink);
        EXPECT_EQ(sink.times, (std::vector<TypeParam>{0, 0.25}));
    }

    TYPED_TEST(RecorderTest, RefusesDifferentSystemWithMatchingIds)
    {
        auto original = this->fixed();
        nbody::recorder<TypeParam> recorder;
        auto history = original.record_steps(1, recorder);
        auto other = std::make_shared<const nbody::system<TypeParam>>(original.system());
        nbody::simulation run(other, ode::ode_euler<TypeParam>(0.25), 1);
        EXPECT_THROW(run.record_steps(1, recorder, history), std::invalid_argument);
        EXPECT_EQ(run.time(), 1);
    }

    TYPED_TEST(RecorderTest, ExplicitTimesContinueAcrossCalls)
    {
        auto sim = this->fixed();
        const std::vector<TypeParam> times{-1, 0, 0.0625, 0.125, 0.5, 0.875, 1};
        nbody::recorder<TypeParam> recorder({
            .particles = {Id{3}, Id{0}}, .velocities = true, .initial = false, .final = false
        }, times);
        auto data = sim.record_steps(2, recorder);
        ASSERT_EQ(data.frame_count(), 4u);
        sim.record(0.75, recorder, data);
        ASSERT_EQ(data.frame_count(), 6u);
        EXPECT_EQ(data.metadata()->settings->save_times, times);
        for (std::size_t i = 0; i < data.frame_count(); ++i)
        {
            const auto frame = data.frame(i);
            EXPECT_EQ(frame.time, times[i + 1]);
            EXPECT_EQ(frame.positions.y[0], 4 * frame.time);
            EXPECT_EQ(frame.velocities->y[0], 4);
        }
        sim.reset();
        EXPECT_EQ(sim.record_steps(1, recorder).frame_count(), 3u);
    }

    TYPED_TEST(RecorderTest, ExplicitTimesSkipGapsAndKeepDistinctTargets)
    {
        auto sim = this->fixed();
        const auto after = std::nextafter(TypeParam{0.5}, TypeParam{1});
        nbody::recorder<TypeParam> recorder({}, {0.25, 0.375, 0.5, after});
        Sink<TypeParam> sink;
        sim.record_steps(1, recorder, sink);
        sim.step();
        sim.record_steps(1, recorder, sink);
        EXPECT_EQ(sink.times, (std::vector<TypeParam>{0, 0.25, 0.5, after, 0.75}));
    }

    TYPED_TEST(RecorderTest, RejectsInvalidOrConflictingTimes)
    {
        using recorder_type = nbody::recorder<TypeParam>;
        const auto invalid = std::numeric_limits<TypeParam>::quiet_NaN();
        EXPECT_THROW((void)recorder_type({}, {}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({}, {invalid}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({}, {1, 1}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({}, {2, 1}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({.save_every = 2}, {1}), std::invalid_argument);
        EXPECT_THROW((void)recorder_type({.save_interval = 1}, {1}), std::invalid_argument);
    }

    TEST(TimeSamplerTest, CubicMotionAndDerivativeInsideOneStep)
    {
        ode::state<double> state;
        state.resize(1);
        nbody::detail::time_sampler<double> sampler(0.25);
        sampler.begin(0, state);
        state.pos.z[0] = 1;
        state.vel.z[0] = 3;
        std::size_t samples = 0;
        sampler.sample(1, state, [&](double t, const auto& sample)
        {
            EXPECT_EQ(sample.pos.z[0], t*t*t);
            EXPECT_EQ(sample.vel.z[0], 3*t*t);
            ++samples;
        });
        EXPECT_EQ(samples, 4u);
    }

    TEST(TimeSamplerTest, BinaryOrbitSamplingKeepsAdaptiveSolution)
    {
        particle::particle_batch<double> bodies(units::normalized());
        bodies.add({"A", 0.5, 0, {-0.5, 0, 0}, {0, -0.5, 0}});
        bodies.add({"B", 0.5, 0, {0.5, 0, 0}, {0, 0.5, 0}});
        auto system = nbody::make_system(bodies);
        ode::ode_rkf45<double> solver(1);
        solver.set_tolerances(1e-11, 1e-11);
        nbody::simulation simulation(system, solver);
        auto reference = simulation;
        auto irregular = simulation;
        nbody::recorder<double> recorder({.save_interval = 0.01, .velocities = true});
        auto data = simulation.record(1, recorder);
        reference.solve(1);
        nbody::recorder<double> requested({.initial = false, .final = false}, {0.013, 0.64});
        auto samples = irregular.record(1, requested);
        ASSERT_EQ(samples.frame_count(), 2u);
        EXPECT_EQ(samples.frame(0).time, 0.013);
        EXPECT_NEAR(samples.frame(1).positions.x[1], 0.5 * std::cos(0.64), 2e-8);
        EXPECT_EQ(irregular.solver().get_neval(), reference.solver().get_neval());
        EXPECT_EQ(irregular.state().pos.x, reference.state().pos.x);
        EXPECT_GT(data.metadata()->counts.rejected, 0u);
        EXPECT_EQ(simulation.solver().get_neval(), reference.solver().get_neval());
        EXPECT_EQ(simulation.state().pos.x, reference.state().pos.x);
        ASSERT_EQ(data.frame_count(), 101u);
        for (std::size_t i = 0; i < data.frame_count(); ++i)
        {
            const auto frame = data.frame(i);
            EXPECT_NEAR(frame.time, i * 0.01, 1e-15);
            EXPECT_NEAR(frame.positions.x[1], 0.5 * std::cos(frame.time), 2e-8);
            EXPECT_NEAR(frame.velocities->x[1], -0.5 * std::sin(frame.time), 2e-6);
        }
    }

    TYPED_TEST(RecorderTest, DiagnosticCadenceContinuesAcrossRecordedSegments)
    {
        auto sim = this->fixed();
        EXPECT_EQ(sim.solver().get_last_dt(), 0);
        sim.step();
        nbody::recorder<TypeParam> capture({.save_every = 5, .diagnostics_every = 2});
        auto history = sim.record_steps(3, capture);
        sim.solve_steps(2);
        sim.record_steps(3, capture, history);

        const auto& data = history.diagnostics();
        EXPECT_EQ(data.times, (std::vector<TypeParam>{0.75, 1.75, 2.25}));
        EXPECT_EQ(data.timesteps, (std::vector<TypeParam>{0.25, 0.25, 0.25}));
        EXPECT_EQ(data.evaluations, (std::vector<std::size_t>{2, 4, 6}));
        EXPECT_EQ(data.rejections, (std::vector<std::size_t>{0, 0, 0}));
        EXPECT_EQ(history.metadata()->counts.evaluations, 6u);
        sim.reset();
        EXPECT_EQ(sim.solver().get_last_dt(), 0);
        const auto short_run = sim.record_steps(1, capture);
        EXPECT_TRUE(short_run.diagnostics().times.empty());
        EXPECT_EQ(short_run.diagnostic_settings(), nbody::diagnostic_options{.save_every = 2});
        const auto disabled = sim.record_steps(3);
        EXPECT_TRUE(disabled.diagnostics().times.empty());
        EXPECT_EQ(disabled.diagnostic_settings().save_every, 0u);
    }

    TYPED_TEST(RecorderTest, DiagnosticSelectionIgnoresInterpolatedFrameTimes)
    {
        auto sim = this->fixed();
        const auto history = sim.record(1, {
            .save_interval = 0.125,
            .diagnostics = {.save_every = 2, .timesteps = false, .rejections = false}
        });
        EXPECT_EQ(history.frame_count(), 9u);
        EXPECT_EQ(history.diagnostic_settings(),
                  (nbody::diagnostic_options{.save_every = 2, .timesteps = false,
                                             .rejections = false}));
        const auto& data = history.diagnostics();
        EXPECT_EQ(data.times, (std::vector<TypeParam>{0.5, 1}));
        EXPECT_EQ(data.evaluations, (std::vector<std::size_t>{2, 4}));
        EXPECT_TRUE(data.timesteps.empty());
        EXPECT_TRUE(data.rejections.empty());
    }

    TYPED_TEST(RecorderTest, StorageReceivesResolvedDiagnosticSettings)
    {
        struct DiagnosticSink : Sink<TypeParam>
        {
            nbody::diagnostic_options received;

            void append_diagnostic(TypeParam, TypeParam, nbody::run_counts,
                                   const nbody::diagnostic_options& options)
            {
                received = options;
            }
        } sink;

        auto sim = this->fixed();
        nbody::recorder<TypeParam> capture({
            .diagnostics_every = 2, .diagnostics = {.evaluations = false}
        });
        sim.record_steps(2, capture, sink);
        EXPECT_EQ(sink.received.save_every, 2u);
        EXPECT_FALSE(sink.received.evaluations);
        EXPECT_EQ(sink.received, capture.metadata()->settings->diagnostics);
    }

    TYPED_TEST(RecorderTest, InvalidDiagnosticsFailBeforeIntegration)
    {
        auto sim = this->fixed();
        EXPECT_THROW((void)sim.record_steps(1, {
            .diagnostics_every = 1, .diagnostics = {.save_every = 2}
        }), std::invalid_argument);
        EXPECT_THROW((void)sim.record_steps(1, {
            .diagnostics = {.save_every = 1, .timesteps = false,
                            .evaluations = false, .rejections = false}
        }), std::invalid_argument);
        Sink<TypeParam> sink;
        nbody::recorder<TypeParam> capture({.diagnostics_every = 1});
        EXPECT_THROW(sim.record_steps(1, capture, sink), std::invalid_argument);
        EXPECT_TRUE(sink.times.empty());
        EXPECT_EQ(sim.time(), 0);
    }

    TYPED_TEST(RecorderTest, AdaptiveRetriesNeverProduceSamples)
    {
        particle::particle_batch<TypeParam> bodies(units::normalized());
        bodies.add({"A", 0.5, 0, {-0.5, 0, 0}, {0, -0.5, 0}});
        bodies.add({"B", 0.5, 0, {0.5, 0, 0}, {0, 0.5, 0}});
        auto system = nbody::make_system(bodies);
        nbody::simulation sim(system, ode::ode_rkf45<TypeParam>(1));
        auto reference = sim;
        nbody::recorder<TypeParam> recorder({.diagnostics_every = 1});
        auto data = sim.record(1, recorder);
        reference.solve(1);
        EXPECT_GT(sim.solver().get_nreject(), 0u);
        const auto& diagnostics = data.diagnostics();
        ASSERT_EQ(diagnostics.times.size(), sim.solver().get_nstep());
        EXPECT_EQ(diagnostics.rejections.back(), sim.solver().get_nreject());
        EXPECT_EQ(diagnostics.evaluations.back(), sim.solver().get_neval());
        EXPECT_EQ(diagnostics.timesteps.back(), sim.solver().get_last_dt());
        for (std::size_t i = 0; i < diagnostics.times.size(); ++i)
        {
            EXPECT_EQ(diagnostics.times[i], data.frame(i + 1).time);
            const auto elapsed = diagnostics.times[i] - data.frame(i).time;
            EXPECT_NEAR(diagnostics.timesteps[i], elapsed, std::numeric_limits<TypeParam>::epsilon());
        }
        EXPECT_EQ(data.metadata()->counts.rejected, sim.solver().get_nreject());
        EXPECT_EQ(data.frame_count(), sim.solver().get_nstep() + 1);
        EXPECT_EQ(data.frame(data.frame_count() - 1).time, sim.time());
        EXPECT_EQ(sim.state().pos.x, reference.state().pos.x);
        EXPECT_EQ(sim.solver().get_neval(), reference.solver().get_neval());
    }
}
