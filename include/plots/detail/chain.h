/** @file
 * Finish a chained setter that works on named objects and on temporaries.
 */
#pragma once

#include <type_traits>
#include <utility>

namespace plots::detail
{
/**
 * Return the object a setter just changed, so that another call can follow.
 *
 * Use it as the last statement of a setter with an explicit object parameter:
 *
 *   template <class Self> decltype(auto) color(this Self &&self, rgb value)
 *   {
 *       self.appearance_.color(value);
 *       return detail::chain(std::forward<Self>(self));
 *   }
 *
 * One such setter replaces the usual pair of & and && overloads:
 *
 *   item.color(red)         named object, returns item& and makes no copy
 *   series(...).color(red)  temporary, returns a new object moved from it
 *
 * A temporary is returned by value because it is destroyed at the end of the full expression.
 * Returning a reference would leave `auto &&item = series(...).color(red)` dangling.
 */
template <class Self> [[nodiscard]] constexpr decltype(auto) chain(Self &&self)
{
    if constexpr (std::is_lvalue_reference_v<Self>)
    {
        /* The parentheses make decltype(auto) deduce a reference instead of a copy. */
        return (self);
    }
    else
    {
        return Self(std::move(self));
    }
}
} // namespace plots::detail
