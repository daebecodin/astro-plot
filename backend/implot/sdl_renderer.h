#pragma once

struct SDL_Window;
struct SDL_Renderer;
struct ImDrawData;

namespace plots::detail
{
/** Private SDL3 platform and drawing resources for a standalone plot window. */
class sdl_renderer
{
  public:
    sdl_renderer();
    ~sdl_renderer();
    sdl_renderer(const sdl_renderer &) = delete;
    sdl_renderer &operator=(const sdl_renderer &) = delete;

    bool begin_frame();
    void present(ImDrawData *data);

  private:
    void close() noexcept;
    SDL_Window *window_{};
    SDL_Renderer *renderer_{};
    bool platform_ready_{};
    bool renderer_ready_{};
};
} // namespace plots::detail
