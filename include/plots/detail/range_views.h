/** @file
 * Loop views and range helpers that every supported compiler can build.
 * This header needs only the standard library.
 */
#pragma once

#include <algorithm>
#include <cstddef>
#include <ranges>
#include <utility>
#include <vector>
#include <version>

namespace plots::detail
{
/**
 * Visit each element together with its position, counted from zero.
 *
 *     for (const auto &[i, id] : enumerate(ids))
 *
 * `id` refers to the element itself, so nothing is copied and a mutable range can be changed
 * through it. Use it when a loop needs the position as well as the element.
 *
 * Two reasons to prefer it over std::views::enumerate:
 *
 * - Clang 22 and Apple Clang 17 do not have the standard view yet. This one needs only
 *   std::views::zip, so all compilers run the same code.
 * - The position is a std::size_t, like every other index here. The standard view counts with a
 *   signed type, which needs a cast wherever the position is stored.
 */
template <std::ranges::viewable_range Range> constexpr auto enumerate(Range &&range)
{
    return std::views::zip(std::views::iota(0uz), std::forward<Range>(range));
}

/**
 * The indices first, first + step, first + 2 step, ... that lie below end.
 *
 *     for (const auto i : strided_indices(offset, count, every))
 *
 * The range is empty when `first` is not below `end`, and its size() is the number of indices.
 * `step` must be positive.
 *
 * It uses std::views::stride where the standard library has it. Clang 22 and Apple Clang 17 do
 * not, so there it computes the same indices from their count.
 */
constexpr auto strided_indices(std::size_t first, std::size_t end, std::size_t step)
{
    /* iota() requires ordered bounds, but a marker offset may lie beyond the last sample. */
    const auto start = std::min(first, end);
#if defined(__cpp_lib_ranges_stride)
    const auto indices = std::views::iota(start, end);
    return indices | std::views::stride(static_cast<std::ranges::range_difference_t<decltype(indices)>>(step));
#else
    const auto remaining = end - start;
    /* Round up without adding to `remaining`, which could overflow. */
    const auto count = remaining / step + (remaining % step != 0);
    return std::views::iota(0uz, count) | std::views::transform([=](std::size_t k) { return start + k * step; });
#endif
}

/**
 * Make a vector with the result of `change` for each element, in the same order.
 *
 *     const auto names = to_vector(labels, [](const std::string &label) { return label.c_str(); });
 *
 * Use it when a loop would only convert elements and append them. Keep the loop when it also skips
 * elements, fills a second list or appends to something that is not a vector.
 */
template <std::ranges::viewable_range Range, class Change> constexpr auto to_vector(Range &&range, Change change)
{
    return std::forward<Range>(range) | std::views::transform(std::move(change)) | std::ranges::to<std::vector>();
}
} // namespace plots::detail
