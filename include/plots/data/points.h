/** @file
 * Validate optional per-point overrides and convert scalar values to marker radii.
 */
#pragma once
#include "../config/defaults.h"
#include "../detail/throw_if.h"
#include "mapping.h"

namespace plots
{
/** One entry per sample for each supplied channel. Empty channels inherit the series style. */
struct point_style
{
    std::vector<rgb> colors{}, fills{}, edges{};
    std::vector<float> sizes{}, opacity{};

    /// Check channel lengths, positive marker radii and opacity bounds.
    void validate(std::size_t count) const
    {
        const auto valid = [count](const auto &field) { return field.empty() || field.size() == count; };
        detail::throw_if(!valid(colors) || !valid(fills) || !valid(edges) || !valid(sizes) || !valid(opacity),
                         "Expected one point style per sample");
        for (float radius : sizes)
        {
            detail::throw_if(!detail::positive(radius), "Expected finite positive marker sizes");
        }
        for (float alpha : opacity)
        {
            detail::throw_if(!detail::unit_interval(alpha), "Expected opacity in [0, 1]");
        }
    }
};

/** The marker radii in pixels for the smallest and the largest value passed to size_by(). */
struct radius_range
{
    float small{2}, large{8};
};

namespace detail
{
/** Copies of an independent dataset share immutable point overrides. */
class item_appearance : public style
{
  public:
    /// Initialize the per-item layer with optional reusable styling.
    item_appearance() = default;
    /// Initialize the per-item layer with optional reusable styling.
    item_appearance(const style &base) : style(base)
    {
        base.validate();
    }

    /// Borrow optional per-sample marker overrides.
    [[nodiscard]] const point_style *points() const noexcept
    {
        return points_.get();
    }

    /// Borrow the auxiliary values shown by the nearest-point overlay.
    [[nodiscard]] const series *tooltip() const noexcept
    {
        return tooltip_.get();
    }
    /// Attach a named auxiliary series matching the sample count.
    void tooltip(const series &field, std::size_t count)
    {
        throw_if(field.size() != count || field.name().empty(), "Expected a named tooltip value per point");
        tooltip_ = std::make_shared<const series>(field);
    }

    /// Store validated sample overrides in immutable shared storage.
    void points(point_style values, std::size_t count)
    {
        values.validate(count);
        points_ = std::make_shared<const point_style>(std::move(values));
    }

    /// Map a scalar field to marker radii in pixels.
    void size_by(const series &field, std::size_t count, radius_range radius)
    {
        const auto [small, large] = radius;
        throw_if(field.size() != count || !(small > 0 && small <= large && std::isfinite(large)),
                 "Expected matching samples and positive ordered radii");
        const auto values = field.values();
        const auto [lo, hi] = std::ranges::minmax(values);
        auto next = points_ ? *points_ : point_style{};
        auto &sizes = next.sizes;
        sizes.resize(count);
        std::ranges::transform(values, sizes.begin(), [&](double value) {
            throw_if(!std::isfinite(value), "Expected finite size samples");
            return std::lerp(small, large, lo == hi ? .5f : normalize(value, {lo, hi}));
        });
        points(std::move(next), count);
    }

  private:
    std::shared_ptr<const point_style> points_;
    std::shared_ptr<const series> tooltip_;
};
} // namespace detail
} // namespace plots
