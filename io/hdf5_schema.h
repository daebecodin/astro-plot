#pragma once

#include <highfive/highfive.hpp>
#include <array>
#include <optional>

namespace io::schema
{
    inline constexpr unsigned version = 1;
    inline constexpr auto version_key = "schema_version";
    inline constexpr auto particles = "particles";
    inline constexpr auto ids = "particles/id";
    inline constexpr auto time = "trajectory/time";
    inline constexpr auto velocity = "trajectory/velocity";
    inline constexpr std::array positions{
        "trajectory/position/x", "trajectory/position/y", "trajectory/position/z"};
    inline constexpr std::array velocities{
        "trajectory/velocity/x", "trajectory/velocity/y", "trajectory/velocity/z"};

    inline constexpr auto solver = "solver";
    inline constexpr auto gravity = "gravity";
    inline constexpr auto units = "units";
    inline constexpr auto recording = "recording";
    inline constexpr auto save_times = "save_times";
    inline constexpr auto statistics = "statistics";
}

namespace io::detail
{
    using Axes = std::array<HighFive::DataSet, 3>;

    /** Reader and writer keep handles in the same component order. */
    struct Datasets
    {
        HighFive::DataSet times;
        Axes positions;
        std::optional<Axes> velocities;
    };

    inline Axes axes(const std::array<const char*, 3>& paths, auto&& dataset)
    {
        return {dataset(paths[0]), dataset(paths[1]), dataset(paths[2])};
    }
}
