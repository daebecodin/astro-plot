#include "sdl_renderer.h"

#include "detail/cleanup.h"
#include "sdl_error.h"

#include <SDL3/SDL.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

namespace plots::detail
{
sdl_renderer::sdl_renderer()
{
    check_sdl(SDL_InitSubSystem(SDL_INIT_VIDEO), "SDL video initialization");
    const auto open = [&] {
        constexpr auto flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        constexpr int width = 1100, height = 720; /* The first size. The window can be resized. */
        window_ = SDL_CreateWindow("Plots", width, height, flags);
        check_sdl(window_ != nullptr, "Plot window creation");
        renderer_ = SDL_CreateRenderer(window_, nullptr);
        check_sdl(renderer_ != nullptr, "SDL renderer creation");
        SDL_SetRenderVSync(renderer_, 1);
        platform_ready_ = ImGui_ImplSDL3_InitForSDLRenderer(window_, renderer_);
        check_sdl(platform_ready_, "ImGui SDL3 platform initialization");
        renderer_ready_ = ImGui_ImplSDLRenderer3_Init(renderer_);
        check_sdl(renderer_ready_, "ImGui SDL3 renderer initialization");
    };
    /* A constructor that throws never reaches the destructor. */
    cleanup_on_failure(open, [&] { close(); });
}

sdl_renderer::~sdl_renderer()
{
    close();
}

void sdl_renderer::close() noexcept
{
    if (renderer_ready_)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
    }
    if (platform_ready_)
    {
        ImGui_ImplSDL3_Shutdown();
    }
    if (renderer_)
    {
        SDL_DestroyRenderer(renderer_);
    }
    if (window_)
    {
        SDL_DestroyWindow(window_);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool sdl_renderer::begin_frame()
{
    for (;;)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL3_ProcessEvent(&event);
            const bool closed =
                event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && SDL_GetWindowFromEvent(&event) == window_;
            if (event.type == SDL_EVENT_QUIT || closed)
            {
                return false;
            }
        }
        if (!(SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED))
        {
            break;
        }
        constexpr Uint32 minimized_wait = 20; /* Milliseconds. A hidden window needs no frames. */
        SDL_Delay(minimized_wait);
    }
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    return true;
}

void sdl_renderer::present(ImDrawData *data)
{
    const auto &[scale_x, scale_y] = data->FramebufferScale;
    check_sdl(SDL_SetRenderScale(renderer_, scale_x, scale_y), "Framebuffer scaling");
    check_sdl(SDL_RenderClear(renderer_), "Clearing plot window");
    ImGui_ImplSDLRenderer3_RenderDrawData(data, renderer_);
    check_sdl(SDL_RenderPresent(renderer_), "Presenting plot window");
}
} // namespace plots::detail
