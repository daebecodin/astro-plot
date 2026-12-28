/** @file
 * Check the filename of an exported plot in the same way for every backend.
 */
#pragma once

#include "detail/throw_if.h"

#include <filesystem>
#include <format>
#include <stdexcept>
#include <string_view>

namespace plots::detail
{
/// Accept a plain filename. Add the extension if it is missing, and reject any other one.
inline std::filesystem::path output_name(std::filesystem::path name, std::string_view extension)
{
    throw_if(name.empty() || name.has_parent_path() || name == "." || name == "..",
             "Pass a filename and a separate output directory");
    if (!name.has_extension())
    {
        name += extension;
    }
    if (name.extension() != extension)
    {
        throw std::invalid_argument(std::format("Expected a filename that ends in {}", extension));
    }
    return name;
}
} // namespace plots::detail
