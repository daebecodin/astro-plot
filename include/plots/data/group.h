/** @file
 * Collect datasets with a shared quantity or independent coordinate arrays.
 */
#pragma once

#include "../detail/throw_if.h"
#include "../primitives/line.h"
#include "../primitives/scatter.h"

#include <initializer_list>
#include <unordered_set>
#include <variant>

namespace plots
{
/** A shared-axis series group or a collection of independently sampled datasets. */
class group
{
    using collection = std::variant<std::vector<series>, std::vector<line<2>>, std::vector<line<3>>,
                                    std::vector<scatter<2>>, std::vector<scatter<3>>>;

  public:
    /// Collect named members with a common quantity and validate their labels.
    group(std::string name, std::vector<series> members) : name_(std::move(name)), members_(std::move(members))
    {
        const auto &values = this->members();
        validate_names(values);
        const auto &first = values.front();
        for (const auto &member : values)
        {
            detail::throw_if(member.empty() || member.size() != first.size(),
                             "Group series need matching nonempty samples");
            detail::throw_if(member.unit() != first.unit(), "Group series must use the same unit label");
        }
    }

    /// Collect named members with a common quantity and validate their labels.
    template <class Item>
        requires std::constructible_from<collection, std::vector<Item>>
    group(std::string name, std::vector<Item> items) : name_(std::move(name)), members_(std::move(items))
    {
        validate_names(datasets<Item>());
    }

    /// Collect named members with a common quantity and validate their labels.
    template <class Item>
        requires std::constructible_from<collection, std::vector<Item>>
    group(std::string name, std::initializer_list<Item> items) : group(std::move(name), std::vector(items))
    {
    }

    /// Borrow the quantity name for the shared axis.
    [[nodiscard]] const std::string &name() const & noexcept
    {
        return name_;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::string &name() const && = delete;

    /// Borrow the series sharing an independent coordinate array.
    [[nodiscard]] const std::vector<series> &members() const &
    {
        const auto *values = std::get_if<std::vector<series>>(&members_);
        detail::throw_if(!values, "Independent datasets already supply their coordinates");
        return *values;
    }
    /// Prevent a borrowed view from outliving its temporary owner.
    const std::vector<series> &members() const && = delete;

    /// Borrow independent datasets of the requested primitive and dimension.
    template <class Item> [[nodiscard]] const auto &datasets() const &
    {
        const auto *values = std::get_if<std::vector<Item>>(&members_);
        detail::throw_if(!values, "Expected a group with matching plot type and dimension");
        return *values;
    }
    /// Borrow independent datasets of the requested primitive and dimension.
    template <class Item> const auto &datasets() const && = delete;

  private:
    /// Reject an empty group and unnamed or duplicate members.
    void validate_names(const auto &items) const
    {
        detail::throw_if(name_.empty() || items.empty(), "A group needs a name and at least one member");
        std::unordered_set<std::string> names;
        for (const auto &item : items)
        {
            const auto &label = item.name();
            const auto [position, inserted] = names.insert(label);
            detail::throw_if(label.empty() || !inserted, "Group members need distinct nonempty names");
        }
    }

    std::string name_;
    collection members_;
};
} // namespace plots
