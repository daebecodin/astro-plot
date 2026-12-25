#include <gtest/gtest.h>
#include <highfive/highfive.hpp>

#include <array>
#include <filesystem>
#include <random>
#include <string>

namespace
{
    /** Exercise the same contiguous axis buffers and partial reads used for frame storage. */
    TEST(HighFiveTest, AppendAndReadCompressedFrames)
    {
        const auto name = "astro-plot-" + std::to_string(std::random_device{}()) + ".h5";
        const auto path = std::filesystem::temp_directory_path() / name;
        const std::array<double, 4> x{1, 2, 3, 4};
        {
            using HighFive::File;
            File file(path.string(), File::OpenOrCreate | File::Excl);
            HighFive::DataSetCreateProps props;
            props.add(HighFive::Chunking({2, 2}));
            props.add(HighFive::Deflate(1));
            HighFive::DataSpace space({0, 2}, {HighFive::DataSpace::UNLIMITED, 2});
            auto axis = file.createDataSet<double>("x", space, props);
            axis.resize({2, 2});
            axis.write_raw(x.data());
        }

        std::array<double, 2> frame{};
        {
            HighFive::File file(path.string(), HighFive::File::ReadOnly);
            file.getDataSet("x").select({1, 0}, {1, 2}).read_raw(frame.data());
        }
        EXPECT_TRUE(std::filesystem::remove(path));
        EXPECT_EQ(frame, (std::array<double, 2>{3, 4}));
    }
}
