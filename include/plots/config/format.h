/** @file
 * Validate custom tick positions, labels and numeric formatting.
 */
#pragma once

#include "../detail/range_views.h"
#include "../detail/throw_if.h"
#include "../detail/validation.h"
#include "defaults.h"

#include <algorithm>
#include <format>
#include <limits>
#include <optional>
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
using enum format;

/** How numbers are written. Without `digits`, axes and color bars choose a number that suits them. */
struct number_options
{
    plots::format format{general};
    std::optional<int> digits{};
};

/** Ticks at chosen positions. */
struct tick_options
{
    std::vector<double> at{};          /**< In increasing order. */
    std::vector<std::string> labels{}; /**< One per position, or none to write the numbers. */
    bool keep{};                       /**< Keep the automatic ticks as well. */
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
        names = to_vector(labels, [](const std::string &label) { return label.c_str(); });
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

/// Fill in the usual number of digits and check the result.
inline tick_format checked_format(number_options options, int usual_digits)
{
    const tick_format result{options.format, options.digits.value_or(usual_digits)};
    result.validate();
    return result;
}
} // namespace detail
} // namespace plots
