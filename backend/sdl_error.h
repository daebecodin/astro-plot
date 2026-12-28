#pragma once

#include <SDL3/SDL_error.h>
#include <stdexcept>
#include <string>

namespace plots::detail
{
/**
 * Throw if an SDL call failed, naming the operation: "Saving the PNG failed: " and SDL's own reason.
 *
 *     check_sdl(SDL_RenderClear(renderer), "Clearing the plot window");
 *
 * The reason is read here, after the call. Passing SDL_GetError() as an argument could read it too
 * early, because the order in which arguments are evaluated is unspecified.
 */
inline void check_sdl(bool ok, const char *operation)
{
    if (!ok)
    {
        throw std::runtime_error(std::string(operation) + " failed: " + SDL_GetError());
    }
}
} // namespace plots::detail
