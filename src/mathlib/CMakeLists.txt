add_library(mathlib STATIC
    vec3.c
    mat4.c
)

target_include_directories(mathlib PUBLIC
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(mathlib PRIVATE
    -Wall -Wextra
)

target_link_libraries(mathlib PUBLIC m)