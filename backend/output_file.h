/** @file
 * Check the options of an exported plot in the same way for every backend.
 */
#pragma once

#include "config/output.h"
#include "detail/throw_if.h"
#include "detail/validation.h"

#include <filesystem>
#include <format>
#include <stdexcept>
#include <string_view>

namespace plots::detail
{
inline constexpr std::string_view picture_ending = ".png", page_ending = ".html";

/// Return the plain filename. Without an ending, it is a picture.
inline std::filesystem::path output_name(const output &options)
{
    auto name = options.file.path;
    throw_if(name.empty() || name.has_parent_path() || name == "." || name == "..",
             "Pass a filename in .file and the directory in .folder");
    if (!name.has_extension())
    {
        name += picture_ending;
    }
    if (name.extension() != picture_ending && name.extension() != page_ending)
    {
        throw std::invalid_argument(std::format("Expected a filename that ends in {} or {}, but got {}",
                                                picture_ending, page_ending, name.string()));
    }
    return name;
}

inline void check_picture(const output &options)
{
    throw_if(options.width <= 0 || options.height <= 0, "Expected positive image dimensions");
    throw_if(!unit_interval(options.fraction), "Playback fraction must be in [0,1]");
}

/// Create the folder if it is missing and return the path of the file.
inline std::filesystem::path prepare_folder(const output &options, const std::filesystem::path &name)
{
    if (!options.folder.empty())
    {
        std::filesystem::create_directories(options.folder);
    }
    return options.folder / name;
}
} // namespace plots::detail
