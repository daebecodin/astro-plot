/** @file
 * Own standalone UI contexts and draw the same plot layout to a window or PNG surface.
 */
#include "backend/output_file.h"
#include "colors.h"
#include "detail/throw_if.h"
#include "playback.h"
#include "plots/implot.h"
#include "plots/plotly.h"
#include "sdl_error.h"
#include "sdl_renderer.h"

#include <SDL3/SDL.h>
#include <fstream>
#include <imgui.h>
#include <imgui_impl_sdlrenderer3.h>
#include <implot.h>
#include <implot3d.h>

namespace plots
{
namespace
{
struct contexts
{
    /// Create isolated GUI contexts for standalone display or export.
    contexts()
    {
        detail::throw_if<std::logic_error>(ImGui::GetCurrentContext() || ImPlot::GetCurrentContext() ||
                                           ImPlot3D::GetCurrentContext(),
                                           "ImPlot opens its own window, so end the other ImGui context first");
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;

        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
    }

    /// Destroy plotting contexts before releasing the ImGui context.
    ~contexts()
    {
        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
    }
};

/// Install the chosen font and window color in the standalone context.
void configure(const window &settings)
{
    auto &io = ImGui::GetIO();
    const auto &path = settings.font;
    if (path.empty())
    {
        io.Fonts->AddFontDefaultVector();
    }
    else if (!std::ifstream(path, std::ios::binary) || !io.Fonts->AddFontFromFileTTF(path.c_str()))
    {
        throw std::invalid_argument("Unable to load plot font: " + path);
    }
    ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = detail::rgba(settings.theme.window);
}

/// Draw one full-size layout with optional transparent backgrounds.
void frame(implot::playback &view, bool transparent = false)
{
    ImGui::NewFrame();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    if (transparent)
    {
        ImGui::SetNextWindowBgAlpha(0);
    }
    if (ImGui::Begin("Plots", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove))
    {
        view.draw(transparent);
    }
    ImGui::End();
    ImGui::Render();
}

struct software_backend
{
    /// Bind the SDL renderer to ImGui for offscreen rendering.
    explicit software_backend(SDL_Renderer *renderer)
    {
        detail::check_sdl(renderer && ImGui_ImplSDLRenderer3_Init(renderer), "Image renderer creation");
    }
    /// Release ImGui textures before destroying the software renderer.
    ~software_backend()
    {
        ImGui_ImplSDLRenderer3_Shutdown();
    }
};
} // namespace

namespace implot
{
/// Display the supplied layout in a blocking standalone window.
void show(const matrix &layout, const window &settings)
{
    contexts gui;
    configure(settings);
    playback view(layout, settings);
    detail::sdl_renderer renderer;
    while (renderer.begin_frame())
    {
        frame(view);
        renderer.present(ImGui::GetDrawData());
    }
}

/// Render a PNG to the requested output directory without opening a window.
void save(const matrix &layout, const output &options)
{
    const auto &[file, folder, settings, width, height, transparent, fraction] = options;
    const auto name = detail::output_name(options);
    if (name.extension() == detail::page_ending)
    {
        /* ImPlot cannot draw in a browser. Plotly takes the same figure and options, so it writes the page. */
        plotly::save(layout, options);
        return;
    }
    detail::check_picture(options);

    contexts gui;
    configure(settings);
    playback view(layout, settings);
    view.seek(fraction);
    ImGui::GetStyle().WindowBorderSize = 0;
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(
        SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    detail::check_sdl(surface != nullptr, "Image creation");
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateSoftwareRenderer(surface.get()),
                                                                           SDL_DestroyRenderer);
    software_backend backend(renderer.get());
    ImGui::GetIO().DisplaySize = {static_cast<float>(width), static_cast<float>(height)};
    // The first pass resolves auto-fit and font texture uploads.
    for (int pass = 0; pass < 2; ++pass)
    {
        ImGui_ImplSDLRenderer3_NewFrame();
        frame(view, transparent);
        detail::check_sdl(SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 0) && SDL_RenderClear(renderer.get()),
                          "Clearing the image");
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer.get());
        detail::check_sdl(SDL_RenderPresent(renderer.get()), "Drawing the image");
    }
    const auto path = detail::prepare_folder(options, name);
    detail::check_sdl(SDL_SavePNG(surface.get(), path.string().c_str()), "Saving the PNG");
}
} // namespace implot
} // namespace plots
