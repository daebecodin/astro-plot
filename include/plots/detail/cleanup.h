/** @file
 * Run an operation that may throw and undo its partial work.
 * This header needs only the standard library.
 */
#pragma once

#include <concepts>
#include <functional>
#include <utility>

namespace plots::detail
{
/**
 * Return the result of `action`. If it throws, run `cleanup` and rethrow the same exception.
 *
 *     cleanup_on_failure([&] { names.push_back(name); }, [&] { ids.pop_back(); });
 *
 * Use it when a failure needs undoing, whatever its type. That includes std::bad_alloc, so the
 * caller cannot test for the failure beforehand.
 *
 * - After a success, `cleanup` does not run.
 * - If `cleanup` throws as well, its exception is dropped. The caller sees what went wrong first.
 */
template <std::invocable Action, std::invocable Cleanup>
decltype(auto) cleanup_on_failure(Action &&action, Cleanup &&cleanup)
{
    try
    {
        return std::invoke(std::forward<Action>(action));
    }
    catch (...)
    {
        try
        {
            std::invoke(std::forward<Cleanup>(cleanup));
        }
        catch (...)
        { /* The first failure is the one to report. */
        }
        throw;
    }
}
} // namespace plots::detail
