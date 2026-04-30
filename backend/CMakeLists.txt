cmake_minimum_required(VERSION 3.14)
project(gps_server)

set(CMAKE_CXX_STANDARD 17)

set(THIRD_PARTY_DIR ${PROJECT_SOURCE_DIR}/third_party)
set(SRC_DIR         ${PROJECT_SOURCE_DIR}/src)

# ── Системные зависимости ─────────────────────────────
find_package(SDL2       REQUIRED)
find_package(OpenGL     REQUIRED)
find_package(GLEW       REQUIRED)
find_package(PostgreSQL REQUIRED)
find_package(PkgConfig  REQUIRED)

pkg_check_modules(ZMQ  REQUIRED libzmq)
pkg_check_modules(CURL REQUIRED libcurl)
pkg_check_modules(STB  REQUIRED stb)

# ── ImGui ─────────────────────────────────────────────
add_library(imgui STATIC
    ${THIRD_PARTY_DIR}/imgui/imgui.cpp
    ${THIRD_PARTY_DIR}/imgui/imgui_draw.cpp
    ${THIRD_PARTY_DIR}/imgui/imgui_demo.cpp
    ${THIRD_PARTY_DIR}/imgui/imgui_tables.cpp
    ${THIRD_PARTY_DIR}/imgui/imgui_widgets.cpp
    ${THIRD_PARTY_DIR}/imgui/backends/imgui_impl_sdl2.cpp
    ${THIRD_PARTY_DIR}/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
    ${THIRD_PARTY_DIR}/imgui
    ${SDL2_INCLUDE_DIRS}
)
target_compile_options(imgui PRIVATE -fPIC)

# ── ImPlot ────────────────────────────────────────────
add_library(implot STATIC
    ${THIRD_PARTY_DIR}/implot/implot.cpp
    ${THIRD_PARTY_DIR}/implot/implot_demo.cpp
    ${THIRD_PARTY_DIR}/implot/implot_items.cpp
)
target_include_directories(implot PUBLIC ${THIRD_PARTY_DIR}/implot)
target_link_libraries(implot PRIVATE imgui)
target_compile_options(implot PRIVATE -fPIC)

# ── Исходники проекта ─────────────────────────────────
set(SOURCES
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/common.cpp
    ${SRC_DIR}/server.cpp
    ${SRC_DIR}/gui.cpp
    ${SRC_DIR}/db.cpp
    ${SRC_DIR}/osm_map.cpp
)

add_executable(main ${SOURCES})

target_include_directories(main PRIVATE
    ${THIRD_PARTY_DIR}/implot
    ${SRC_DIR}
    ${THIRD_PARTY_DIR}/imgui
    ${THIRD_PARTY_DIR}/cppzmq
    ${THIRD_PARTY_DIR}/nlohmann
    ${SDL2_INCLUDE_DIRS}
    ${ZMQ_INCLUDE_DIRS}
    ${CURL_INCLUDE_DIRS}
    ${STB_INCLUDE_DIRS}
    ${PostgreSQL_INCLUDE_DIRS}
)

target_link_libraries(main PRIVATE
    imgui
    implot
    ${SDL2_LIBRARIES}
    ${OPENGL_LIBRARIES}
    ${GLEW_LIBRARIES}
    ${ZMQ_LIBRARIES}
    ${CURL_LIBRARIES}
    PostgreSQL::PostgreSQL
)
