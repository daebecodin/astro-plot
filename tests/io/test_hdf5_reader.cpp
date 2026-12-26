#include "io/hdf5_reader.h"
#include "io/hdf5_writer.h"
#include "simulation/simulation.h"
#include "ode/ode.h"

#include <gtest/gtest.h>
#include <limits>
#include <random>

namespace
{
    using namespace astro;
    using Id = particle::particle_id;

    template<typename real>
    class ReaderTest : public ::testing::Test
    {
        protected:
            std::filesystem::path file = std::filesystem::temp_directory_path() /
                ("astro-reader-" + std::to_string(std::random_device{}()) + ".h5");
            const std::array<Id, 2> ids{Id{9}, Id{2}};

            void TearDown() override { std::filesystem::remove(file); }

            void manual(std::size_t frames)
            {
                io::hdf5_writer<real> writer(file, {.compression = 1});
                writer.initialize(ids, false);
                ode::state<real> state;
                state.resize(2);
                for (std::size_t i = 0; i < frames; ++i)
                {
                    state.pos.x[0] = i;
                    state.pos.z[1] = 2 * i;
                    writer.append(i, state);
                }
                writer.close();
            }

            auto system()
            {
                particle::particle_batch<real> bodies(units::normalized());
                bodies.add({"A", 0, 1, {1, 0, 0}, {0, 1, 0}});
                bodies.add({"B", 0, 2, {2, 0, 0}, {0, 2, 0}});
                return nbody::make_system(bodies, {.softening = 0.25});
            }
    };

    using Scalars = ::testing::Types<float, double>;
    TYPED_TEST_SUITE(ReaderTest, Scalars);

    TYPED_TEST(ReaderTest, DiagnosticRangesUseSampleIndicesAndPreserveCounts)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.125));
        nbody::recorder<real> capture({.save_every = 10, .diagnostics_every = 2});
        io::hdf5_writer<real> writer(this->file, {.compression = 1});
        sim.record_steps(12, capture, writer);
        writer.close();

        io::hdf5_reader<double> reader(this->file);
        ASSERT_TRUE(reader.has_diagnostics());
        EXPECT_EQ(reader.frame_count(), 3u);
        EXPECT_EQ(reader.diagnostic_count(), 6u);
        const auto samples = reader.diagnostics(4, 2);
        EXPECT_EQ(samples.times, (std::vector<double>{1.25, 1.5}));
        EXPECT_EQ(samples.timesteps, (std::vector<double>{0.125, 0.125}));
        EXPECT_EQ(samples.evaluations, (std::vector<std::size_t>{10, 12}));
        EXPECT_EQ(samples.rejections, (std::vector<std::size_t>{0, 0}));
        EXPECT_TRUE(reader.diagnostics(6, 0).times.empty());
        EXPECT_THROW((void)reader.diagnostics(6, 1), std::out_of_range);
        EXPECT_THROW((void)reader.diagnostics(1, std::numeric_limits<std::size_t>::max()),
                     std::out_of_range);
        EXPECT_TRUE(reader.read(0, 3).diagnostics().times.empty());
        const auto history = reader.read();
        EXPECT_EQ(history.diagnostics().times, reader.diagnostics().times);
        EXPECT_EQ(history.diagnostic_settings().save_every, 2u);
    }

    TYPED_TEST(ReaderTest, RestoresSelectedDiagnosticsWithoutFrames)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.125));
        const auto history = sim.record_steps(8, {
            .save_every = 10, .initial = false, .final = false,
            .diagnostics = {.save_every = 3, .timesteps = false, .rejections = false}
        });
        io::hdf5_writer<real> writer(this->file);
        writer.write(history);
        writer.close();
        io::hdf5_reader<real> reader(this->file);
        EXPECT_EQ(reader.frame_count(), 0u);
        EXPECT_EQ(reader.diagnostic_count(), 2u);
        EXPECT_EQ(reader.diagnostic_settings(), history.diagnostic_settings());
        const auto restored = reader.read();
        EXPECT_EQ(restored.diagnostic_settings(), history.diagnostic_settings());
        EXPECT_EQ(restored.diagnostics().evaluations, history.diagnostics().evaluations);
        EXPECT_TRUE(restored.diagnostics().timesteps.empty());
        EXPECT_TRUE(restored.diagnostics().rejections.empty());
    }

    TYPED_TEST(ReaderTest, MissingDiagnosticsAreDisabled)
    {
        this->manual(1);
        io::hdf5_reader<TypeParam> reader(this->file);
        EXPECT_FALSE(reader.has_diagnostics());
        EXPECT_EQ(reader.diagnostic_count(), 0u);
        EXPECT_EQ(reader.diagnostic_settings().save_every, 0u);
        EXPECT_TRUE(reader.diagnostics().times.empty());
        EXPECT_THROW((void)reader.diagnostics(0, 1), std::out_of_range);
    }

    TYPED_TEST(ReaderTest, ManualDiagnosticsRemainAvailableWithoutRunMetadata)
    {
        using real = TypeParam;
        io::hdf5_writer<real> writer(this->file);
        writer.initialize(this->ids, false);
        writer.append_diagnostic(1, 0.5, {.evaluations = 2}, {.save_every = 2});
        writer.close();
        const auto history = io::hdf5_reader<real>(this->file).read();
        EXPECT_FALSE(history.metadata());
        EXPECT_EQ(history.diagnostic_settings().save_every, 2u);
        EXPECT_EQ(history.diagnostics().times, (std::vector<real>{1}));
    }

    TYPED_TEST(ReaderTest, EnabledDiagnosticsCanHaveZeroSamples)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.125));
        io::hdf5_writer<real> writer(this->file);
        writer.write(sim.record_steps(1, {.diagnostics_every = 10}));
        writer.close();
        io::hdf5_reader<real> reader(this->file);
        EXPECT_TRUE(reader.has_diagnostics());
        EXPECT_EQ(reader.diagnostic_count(), 0u);
        EXPECT_TRUE(reader.diagnostics().times.empty());
        EXPECT_EQ(reader.read().diagnostic_settings().save_every, 10u);
    }

    TYPED_TEST(ReaderTest, RejectsDiagnosticCountInconsistentWithCompletedRun)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.125));
        io::hdf5_writer<real> writer(this->file);
        writer.write(sim.record_steps(12, {.diagnostics_every = 2}));
        writer.close();
        for (std::uint64_t every : {1, 100})
        {
            {
                HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
                file.getGroup("diagnostics").getAttribute("save_every").write(every);
            }
            EXPECT_THROW((void)io::hdf5_reader<real>(this->file), std::invalid_argument);
        }
    }

    TYPED_TEST(ReaderTest, RejectsMalformedDiagnosticValuesOnDemand)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.125));
        auto reject = [&](const char* column, const auto& values) {
            io::hdf5_writer<real> writer(this->file, {.overwrite = true});
            writer.write(sim.record_steps(2, {.diagnostics_every = 1}));
            writer.close();
            {
                HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
                file.getDataSet(column).write(values);
            }
            io::hdf5_reader<real> reader(this->file);
            EXPECT_EQ(reader.diagnostics(1, 1).times.size(), 1u);
            EXPECT_THROW((void)reader.diagnostics(), std::invalid_argument);
            EXPECT_THROW((void)reader.read(), std::invalid_argument);
        };
        reject("diagnostics/evaluations", std::vector<std::uint64_t>{3, 2});
        reject("diagnostics/rejections", std::vector<std::uint64_t>{1, 0});
        reject("diagnostics/timestep", std::vector<real>{0, 1});
        reject("diagnostics/time", std::vector<real>{1, 1});
    }

    TYPED_TEST(ReaderTest, PhysicalTimesAndUnitLabelsRoundTrip)
    {
        using real = TypeParam;
        particle::particle_batch<real> bodies(units::astronomical);
        bodies.add({"Sun", 1});
        const auto source = nbody::make_system(bodies);
        auto sim = nbody::make_simulation<ode::ode_rk4<real>>(source, hours(12));
        nbody::recorder<real> capture({.save_interval = days(1)});
        io::hdf5_writer<real> writer(this->file);
        sim.record(days(1), capture, writer);
        sim.record(days(1), capture, writer);
        writer.close();

        io::hdf5_reader<real> reader(this->file);
        ASSERT_TRUE(reader.metadata());
        const auto& settings = *reader.metadata()->settings;
        EXPECT_EQ(settings.units, (nbody::unit_labels{"AU", "Msun", "yr"}));
        EXPECT_EQ(settings.gravity.G, units::astronomical.G());
        EXPECT_EQ(settings.save_interval, static_cast<real>(1.0 / 365.25));
        EXPECT_EQ(reader.frame_count(), 3u);
    }

    TYPED_TEST(ReaderTest, OwnsSelectionsAcrossChunkBoundary)
    {
        using Reader = io::hdf5_reader<TypeParam>;
        this->manual(4098);
        auto frame = Reader(this->file).frame(4096);
        auto path = Reader(this->file).path(Id{2}, 4095, 3);
        EXPECT_FALSE(frame.velocities);
        EXPECT_EQ(frame.time, 4096);
        EXPECT_EQ(frame.positions.x[0], 4096);
        EXPECT_EQ(path.times, (std::vector<TypeParam>{4095, 4096, 4097}));
        EXPECT_EQ(path.positions.z, (std::vector<TypeParam>{8190, 8192, 8194}));

        Reader reader(this->file);
        EXPECT_FALSE(reader.metadata());
        EXPECT_EQ(reader.position(4097, Id{2}).z, 8194);
        EXPECT_EQ(reader.path(Id{9}).positions.x.back(), 4097);
        auto history = reader.read(1, 4097);
        EXPECT_EQ(history.position(4096, Id{2}).z, 8194);
        ode::state<TypeParam> state;
        state.resize(2);
        history.append(4098, state);
        EXPECT_EQ(history.frame(4097).time, 4098);
    }

    TYPED_TEST(ReaderTest, GravityMethodRoundTripAndLegacyDefaults)
    {
        using real = TypeParam;
        using Reader = io::hdf5_reader<real>;
        particle::particle_batch<real> bodies(units::normalized());
        bodies.add({"A", 1, 0, {}, {}});
        auto system = nbody::make_system(bodies, {.gravity = nbody::gravity_solver::barnes_hut, .opening_angle = 0.375});
        nbody::simulation sim(system, ode::ode_gr15<real>(0.125));
        nbody::recorder<real> recorder;
        io::hdf5_writer<real> writer(this->file);
        sim.record_steps(1, recorder, writer);
        writer.close();

        auto run = Reader(this->file).metadata();
        ASSERT_TRUE(run);
        EXPECT_EQ(run->settings->gravity.gravity, nbody::gravity_solver::barnes_hut);
        EXPECT_EQ(run->settings->gravity.opening_angle, 0.375);
        const auto remove = [&](const char* key)
        {
            HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
            file.getGroup("gravity").deleteAttribute(key);
        };
        remove("solver");
        EXPECT_THROW((void)Reader(this->file), std::invalid_argument);
        remove("opening_angle");
        run = Reader(this->file).metadata();
        ASSERT_TRUE(run);
        EXPECT_EQ(run->settings->gravity.gravity, nbody::gravity_solver::direct);
    }

    TYPED_TEST(ReaderTest, AdaptiveMetadataAndSelectedColumns)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_gr15<real>(0.25));
        nbody::recorder<real> recorder({
            .particles = {Id{1}, Id{0}}, .velocities = true, .initial = false, .final = false,
            .units = {.length = "km", .mass = "kg", .time = "s"}
        }, {0.125, 0.5, 1});
        io::hdf5_writer<real> writer(this->file);
        sim.record(0.5, recorder, writer);
        sim.record(0.5, recorder, writer);
        writer.close();

        io::hdf5_reader<real> reader(this->file);
        ASSERT_TRUE(reader.metadata());
        const auto& run = *reader.metadata();
        EXPECT_EQ(run.samples, 3u);
        EXPECT_EQ(run.counts.accepted, sim.solver().get_nstep());
        EXPECT_EQ(run.counts.evaluations, sim.solver().get_neval());
        EXPECT_EQ(run.end_time, 1);
        const auto& settings = *run.settings;
        ASSERT_TRUE(settings.adaptive);
        EXPECT_EQ(settings.adaptive->controller, "PRS23");
        EXPECT_EQ(settings.units.length, "km");
        EXPECT_EQ(settings.gravity.softening, 0.25);
        EXPECT_EQ(settings.particles[0].name, "B");
        EXPECT_EQ(settings.particles[0].radius, 2);
        EXPECT_EQ(settings.save_times, recorder.save_times());
        EXPECT_FALSE(settings.initial);
        EXPECT_EQ(reader.ids()[0], Id{1});
        EXPECT_EQ(reader.velocity(0, Id{1}).y, 2);
        EXPECT_EQ(reader.frame(1).velocities->y[1], 1);
        auto full = reader.read();
        EXPECT_EQ(full.metadata()->settings, run.settings);
        EXPECT_EQ(full.velocity(1, Id{1}).y, 2);
        auto part = reader.read(1, 1);
        EXPECT_FALSE(part.metadata());
        EXPECT_EQ(part.frame(0).time, 0.5);
        EXPECT_EQ(part.position(0, Id{1}).y, 1);
    }

    TYPED_TEST(ReaderTest, EmptyAndInvalidSelections)
    {
        this->manual(0);
        io::hdf5_reader<TypeParam> reader(this->file);
        EXPECT_EQ(reader.read().frame_count(), 0u);
        EXPECT_TRUE(reader.path(Id{2}).times.empty());
        EXPECT_THROW((void)reader.frame(0), std::out_of_range);
        EXPECT_THROW((void)reader.path(Id{3}), std::out_of_range);
        EXPECT_THROW((void)reader.velocity(0, Id{2}), std::logic_error);
        EXPECT_THROW((void)reader.read(1, 0), std::out_of_range);
        EXPECT_THROW((void)reader.read(0, std::numeric_limits<std::size_t>::max()),
                     std::out_of_range);
    }

    TYPED_TEST(ReaderTest, FixedSettingsAndPrecision)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_euler<real>(0.25));
        nbody::recorder<real> recorder({.save_interval = 0.125});
        io::hdf5_writer<real> writer(this->file);
        writer.write(sim.record_steps(2, recorder));
        writer.close();
        io::hdf5_reader<double> reader(this->file);
        ASSERT_TRUE(reader.metadata());
        EXPECT_FALSE(reader.metadata()->settings->adaptive);
        EXPECT_EQ(reader.metadata()->settings->save_interval, 0.125);
        EXPECT_EQ(reader.read().position(4, Id{1}).y, 1);
        if constexpr (std::same_as<real, double>)
            EXPECT_THROW((void)io::hdf5_reader<float>(this->file), std::invalid_argument);
    }

    TYPED_TEST(ReaderTest, SolverFailurePreservesAcceptedFramesAndCounts)
    {
        using real = TypeParam;
        particle::particle_batch<real> bodies;
        bodies.add({"A", 1, 0, {-1, 0, 0}, {1, 0, 0}});
        bodies.add({"B", 1, 0, {1, 0, 0}, {-1, 0, 0}});
        auto system = nbody::make_system(bodies);
        for (bool continuing : {false, true})
        {
            nbody::simulation sim(system, ode::ode_euler<real>(1));
            nbody::recorder<real> recorder;
            io::hdf5_writer<real> writer(this->file, {.overwrite = true});
            if (continuing)
                sim.record_steps(0, recorder, writer);
            EXPECT_THROW(sim.record_steps(2, recorder, writer), std::domain_error);
            writer.close();

            auto history = io::hdf5_reader<real>(this->file).read();
            ASSERT_TRUE(history.metadata());
            EXPECT_EQ(history.metadata()->samples, 2u);
            EXPECT_EQ(history.metadata()->counts.accepted, 1u);
            EXPECT_EQ(history.metadata()->end_time, 1);
            EXPECT_EQ(history.frame(1).positions.x[0], 0);
        }
    }

    TYPED_TEST(ReaderTest, RejectsInvalidNumericalMetadata)
    {
        using real = TypeParam;
        nbody::simulation sim(this->system(), ode::ode_gr15<real>(0.25));
        nbody::recorder<real> recorder;
        auto history = sim.record_steps(1, recorder);
        auto reject = [&](const char* group, const char* key, auto value)
        {
            io::hdf5_writer<real>(this->file, {.overwrite = true}).write(history);
            {
                HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
                file.getGroup(group).getAttribute(key).write(value);
            }
            EXPECT_THROW((void)io::hdf5_reader<real>(this->file), std::invalid_argument);
        };
        reject("gravity", "G", -1.);
        reject("gravity", "opening_angle", -1.);
        reject("gravity", "solver", std::string("Unknown"));
        reject("recording", "save_every", std::uint64_t{0});
        reject("statistics", "end_time", real{-2});
        reject("statistics", "start_time", std::numeric_limits<real>::quiet_NaN());
        reject("solver", "initial_dt", real{0});
        reject("solver", "rtol", real{-1});
        reject("solver", "min_dt", real{2});
    }

    TYPED_TEST(ReaderTest, RejectsMalformedDimensionsAndSchema)
    {
        this->manual(2);
        {
            HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
            file.getDataSet("trajectory/position/z").resize({1, 2});
        }
        EXPECT_THROW((void)io::hdf5_reader<TypeParam>(this->file), std::invalid_argument);
        {
            HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
            file.getDataSet("trajectory/position/z").resize({2, 2});
            file.getAttribute("schema_version").write(42u);
        }
        EXPECT_THROW((void)io::hdf5_reader<TypeParam>(this->file), std::invalid_argument);
    }

    TYPED_TEST(ReaderTest, RejectsDuplicateTimesAndIds)
    {
        this->manual(4097);
        {
            HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
            const TypeParam duplicate = 4095;
            file.getDataSet("trajectory/time").select({4096}, {1}).write_raw(&duplicate);
        }
        {
            io::hdf5_reader<TypeParam> reader(this->file);
            EXPECT_THROW((void)reader.read(), std::invalid_argument);
            EXPECT_THROW((void)reader.path(Id{9}, 4095, 2), std::invalid_argument);
        }
        {
            HighFive::File file(this->file.string(), HighFive::File::ReadWrite);
            file.getDataSet("particles/id").write(std::vector<std::uint64_t>{9, 9});
        }
        EXPECT_THROW((void)io::hdf5_reader<TypeParam>(this->file), std::invalid_argument);
    }
}
