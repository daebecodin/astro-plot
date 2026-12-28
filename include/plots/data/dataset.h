/** @file
 * Bind validated coordinates and reusable appearance to a line or scatter dataset.
 */
#pragma once

#include "../detail/chain.h"
#include "../detail/throw_if.h"
#include "curve.h"
#include "points.h"

namespace plots::detail
{
enum class primitive
{
    line,
    scatter,
    quiver
};

class arrow_field;

struct item_style
{
    primitive kind;
    item_appearance appearance;
    std::shared_ptr<const mapping> mapped{};
    std::shared_ptr<const arrow_field> arrows{}; /**< Only a quiver has arrows. */

    /// Apply explicit properties and discard a scalar mapping when a fixed color replaces it.
    void apply(const plots::style &overrides) noexcept
    {
        appearance.apply(overrides);
        if (overrides.color())
        {
            mapped.reset();
        }
    }
};

/** Coordinates are immutable and shared across figures. Appearance is copied by value. */
template <primitive kind, int dimensions>
    requires(dimensions == 2 || dimensions == 3)
class dataset
{
  public:
    /// Validate coordinates and apply explicit style overrides after series defaults.
    dataset(std::string label, samples x, samples y, plots::style appearance = {})
        requires(dimensions == 2)
        : dataset(raw(std::move(label), x, y, {}), appearance)
    {
    }

    /// Validate coordinates and apply explicit style overrides after series defaults.
    dataset(std::string label, samples x, samples y, samples z, plots::style appearance = {})
        requires(dimensions == 3)
        : dataset(raw(std::move(label), x, y, z), appearance)
    {
    }

    /// Validate coordinates and apply explicit style overrides after series defaults.
    dataset(series x, series y, plots::style appearance = {})
        requires(dimensions == 2)
        : dataset(curve{y.name(), std::move(x), std::move(y), {}}, appearance)
    {
    }

    /// Validate coordinates and apply explicit style overrides after series defaults.
    dataset(series x, series y, series z, plots::style appearance = {})
        requires(dimensions == 3)
        : dataset(curve{z.name(), std::move(x), std::move(y), std::move(z)}, appearance)
    {
    }

    /// Borrow the dataset's unique legend label.
    [[nodiscard]] const std::string &name() const & noexcept
    {
        return data_->label;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::string &name() const && = delete;

    /// Return the number of coordinate tuples.
    [[nodiscard]] std::size_t size() const noexcept
    {
        return data_->x.size();
    }

    /// Share the immutable coordinate record with a figure.
    [[nodiscard]] auto data() const noexcept
    {
        return data_;
    }
    /// Copy appearance and shared mapping handles without copying samples.
    [[nodiscard]] auto settings() const noexcept
    {
        return settings_;
    }

    /** Apply independent colors, fills, edges, sizes and opacity in sample order. */
    template <class Self> decltype(auto) points(this Self &&self, point_style values)
    {
        self.settings_.appearance.points(std::move(values), self.size());
        return chain(std::forward<Self>(self));
    }

    /** Map a field linearly to pixel radii. Constant fields use the midpoint. */
    template <class Self>
    decltype(auto) size_by(this Self &&self, const series &field, float small = point_radius::small,
                           float large = point_radius::large)
    {
        self.settings_.appearance.size_by(field, self.size(), small, large);
        return chain(std::forward<Self>(self));
    }

    /** Preserve the public dataset type when chaining on a temporary. */
    template <class Self> decltype(auto) color_by(this Self &&self, series field)
    {
        throw_if(field.size() != self.size(), "Expected one color sample per point");
        self.settings_.mapped = mapping::make(std::move(field));
        return chain(std::forward<Self>(self));
    }

  private:
    /// Require matching nonempty coordinate arrays within the native count limit.
    static void check_size(samples x, samples y, samples z)
    {
        const bool valid = !x.empty() && x.size() == y.size() && (dimensions == 3 ? z.size() == x.size() : z.empty());
        throw_if(!valid || !std::in_range<int>(x.size()), "Expected matching, nonempty coordinate arrays");
    }

    /// Own raw coordinate spans under a separate legend label.
    static curve raw(std::string label, samples x, samples y, samples z)
    {
        check_size(x, y, z);
        return {std::move(label), {"", x}, {"", y}, {"", z}};
    }

    /// Validate coordinates and apply explicit style overrides after series defaults.
    dataset(curve coordinates, plots::style overrides)
    {
        const auto &[label, x, y, z] = coordinates;
        throw_if(!plots::detail::valid_label(label), "Use a nonempty series label without ## or nulls");
        check_size(x.values(), y.values(), z.values());
        auto appearance = (dimensions == 3 ? z : y).appearance();
        appearance.apply(overrides);
        settings_ = {kind, appearance};
        data_ = std::make_shared<const curve>(std::move(coordinates));
    }

    std::shared_ptr<const curve> data_;
    item_style settings_;
};
} // namespace plots::detail
