# Plotly draws in the browser, so this part needs only a JSON library.
find_package(nlohmann_json CONFIG REQUIRED)

add_library(plots_plotly STATIC annotation.cpp arrange.cpp arrows.cpp browser.cpp guides.cpp json.cpp layout.cpp
            lines.cpp markers.cpp page.cpp samples.cpp traces.cpp)
plots_use_short_includes(plots_plotly)
target_link_libraries(plots_plotly PUBLIC plots PRIVATE nlohmann_json::nlohmann_json)
