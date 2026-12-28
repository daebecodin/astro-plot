/** @file
 * Validate custom tick positions, labels and numeric formatting.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "defaults.h"

#include <algorithm>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace plots
{
enum class format
{
    general,
    fixed,
    scientific
};

namespace detail
{
struct tick_set
{
    std::vector<double> values;
    std::vector<std::string> labels;
    bool keep;
    std::vector<const char *> names{};

    // Populate after moving into final shared storage. Labels never mutate.
    /// Cache native string pointers after the owned labels reach their final storage.
    void index_labels()
    {
        for (const auto &label : labels)
        {
            names.push_back(label.c_str());
        }
    }
    /// Return native tick labels or a null pointer for automatic numbers.
    [[nodiscard]] auto strings() const
    {
        return names.empty() ? nullptr : names.data();
    }

    /// Validate ordered positions and optional labels for the current axis domain.
    void validate(bool log) const
    {
        throw_if(values.empty() || !std::in_range<int>(values.size()) ||
                 (!labels.empty() && labels.size() != values.size()),
                 "Expected ticks with matching labels");
        const auto invalid = [](const auto &label) { return label.contains('\0'); };
        throw_if(!increasing(values) || (log && values.front() <= 0) || std::ranges::any_of(labels, invalid),
                 "Expected ordered finite ticks and valid labels");
    }
};

struct tick_format
{
    format mode{format::general};
    int precision{default_digits::axis};

    /** Enough digits to print any double and read back the same value. */
    static constexpr int max_precision = std::numeric_limits<double>::max_digits10;

    /// Check precision against the decimal round-trip limit for double values.
    void validate() const
    {
        if (precision < 0 || precision > max_precision)
        {
            throw std::invalid_argument(std::format("Expected precision between 0 and {}", max_precision));
        }
    }
    /// Return the numeric conversion character corresponding to the requested notation.
    [[nodiscard]] char specifier() const noexcept
    {
        if (mode == format::fixed)
        {
            return 'f';
        }
        if (mode == format::scientific)
        {
            return 'e';
        }
        return 'g';
    }
};
} // namespace detail
} // namespace plots
