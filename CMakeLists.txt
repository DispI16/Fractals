cmake_minimum_required(VERSION 3.20)
project(fractals)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL3 REQUIRED COMPONENTS SDL3)
# find_package(SDL3_image REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(exiv2 REQUIRED)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui")
set(IMGUI_SOURCES 
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"

    "${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

set(IMPLOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/implot")
set(IMPLOT_SOURCES 
    "${IMPLOT_DIR}/implot.cpp"
    "${IMPLOT_DIR}/implot_items.cpp"
)

set(GIFH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib/gifh")

add_executable(
    fractals 
    src/main.cpp 
    src/shader.cpp 
    src/palette.cpp
    src/animation.cpp 
    ${IMGUI_SOURCES} 
    ${IMPLOT_SOURCES}
    ${GIFH_DIR}/gif.cpp
)

target_include_directories(
    fractals PRIVATE 
    src 
    ${IMGUI_DIR} ${IMGUI_DIR}/backends
    ${IMPLOT_DIR}
    ${GLEW_INCLUDE_DIRS}
    ${GIFH_DIR}
)

target_link_libraries(
    fractals PRIVATE 
    SDL3::SDL3 
    # SDL3_image::SDL3_image 
    OpenGL::GL 
    ${GLEW_LIBRARIES}
    Exiv2::exiv2lib)