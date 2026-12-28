/** @file
 * Share immutable double samples and carry their display name, units and style.
 */
#pragma once

#include "../config/style.h"
#include "../detail/chain.h"

#include <concepts>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace plots
{
using samples = std::span<const double>;

/** Named numerical samples. Copies share storage. The unit is a display label. */
class series
{
  public:
    /** An empty dataset represents an absent coordinate or clock. */
    series() = default;

    /// Copy samples into immutable storage and retain their display metadata.
    series(std::string name, samples input, std::same_as<plots::style> auto appearance)
        : series(std::move(name), input, {}, appearance)
    {
    }

    /// Copy samples into immutable storage and retain their display metadata.
    series(std::string name, samples input, std::string unit = {}, plots::style appearance = {})
        : series(std::move(name), std::vector<double>(input.begin(), input.end()), std::move(unit), appearance)
    {
    }

    /**
     * Take over a finished vector of samples.
     *
     *   series("Energy", std::move(values), "J");  moves the buffer, no samples are copied
     *   series("Energy", values, "J");             copies once and leaves `values` unchanged
     *
     * The parameter accepts exactly std::vector<double>. Spans, arrays and braced pointer pairs
     * such as {first, last} keep using the overload above. A plain vector parameter would make
     * those braced calls ambiguous. Any spare capacity of a moved vector is kept until the last copy of the series
     * is destroyed.
     */
    series(std::string name, std::same_as<std::vector<double>> auto input, std::string unit = {},
           plots::style appearance = {})
        : appearance_(appearance), name_(std::move(name)), unit_(std::move(unit))
    {
        appearance.validate();
        /* An empty series stays without a buffer, which marks an absent coordinate or clock. */
        if (!input.empty())
        {
            buffer_ = std::make_shared<const std::vector<double>>(std::move(input));
        }
    }

    /// Take over a finished vector of samples that has a style but no unit.
    series(std::string name, std::same_as<std::vector<double>> auto input, std::same_as<plots::style> auto appearance)
        : series(std::move(name), std::move(input), {}, appearance)
    {
    }

    /// Relabel a shared sample buffer for a comparison legend.
    [[nodiscard]] series named(std::string label) const
    {
        auto copy = *this;
        copy.name_ = std::move(label);
        return copy;
    }

    /// Borrow the series name used for automatic labels.
    [[nodiscard]] const std::string &name() const & noexcept
    {
        return name_;
    }
    /// Borrow the optional display unit without converting the stored numbers.
    [[nodiscard]] const std::string &unit() const & noexcept
    {
        return unit_;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::string &name() const && = delete;
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::string &unit() const && = delete;

    /** Borrow the name and unit together without copying either string. */
    [[nodiscard]] auto labels() const & noexcept
    {
        return std::tie(name_, unit_);
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    auto labels() const && = delete;

    /** Borrow a read-only range while a copy of the dataset remains alive. */
    [[nodiscard]] samples values() const & noexcept
    {
        return buffer_ ? samples{*buffer_} : samples{};
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    samples values() const && = delete;

    /// Return the number of stored numerical samples.
    [[nodiscard]] std::size_t size() const noexcept
    {
        return values().size();
    }
    /// Check whether the series has any numerical samples.
    [[nodiscard]] bool empty() const noexcept
    {
        return values().empty();
    }
    /// Read the first value of a nonempty series.
    [[nodiscard]] double front() const
    {
        return values().front();
    }

    /**
     * Set the default stroke or marker color, used when this series is the final coordinate.
     *
     * Chaining on a named series returns a reference to it. Chaining on a temporary returns a
     * new series, which takes over the shared samples. A const series cannot be changed.
     */
    template <class Self>
        requires(!std::is_const_v<std::remove_reference_t<Self>>)
    decltype(auto) color(this Self &&self, rgb value)
    {
        self.appearance_.color = value;
        return detail::chain(std::forward<Self>(self));
    }

    /// Return the optional series color.
    [[nodiscard]] std::optional<rgb> color() const noexcept
    {
        return appearance_.color;
    }

    /// Copy the default styling inherited by new datasets.
    [[nodiscard]] plots::style appearance() const noexcept
    {
        return appearance_;
    }

  private:
    plots::style appearance_;
    std::string name_, unit_;
    std::shared_ptr<const std::vector<double>> buffer_;
};

/**
 * The numbers of one field, such as .time or .x: a series, or an array or container of double without a name.
 *
 *   fig.animate({.time = plots::series("Time", t, "s")});
 *   fig.animate({.time = t});
 */
struct column
{
    series data{};

    column() = default;
    column(series named) : data(std::move(named))
    {
    }
    column(std::vector<double> numbers) : data("", std::move(numbers))
    {
    }
    template <class Numbers>
        requires std::convertible_to<const Numbers &, samples>
    column(const Numbers &numbers) : data("", samples(numbers))
    {
    }
};
} // namespace plots
