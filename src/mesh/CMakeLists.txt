# src/mesh/CMakeLists.txt
add_library(mesh STATIC
    mesh.c
)

target_include_directories(mesh PUBLIC
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(mesh PRIVATE
    -Wall -Wextra
)

target_link_libraries(mesh PUBLIC mathlib)