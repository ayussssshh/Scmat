add_library(usermath STATIC
    expr.c
    lexer.c
    funcs.c
    parser.c
    classifier.c
)

target_include_directories(usermath PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(usermath PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
target_compile_options(usermath PRIVATE -Wall -Wextra)

if(UNIX)
    target_link_libraries(usermath PUBLIC m)   # sinf, cosf, ... live in libm
endif()

# Catches leaks and out-of-bounds in the error paths. Set OFF to disable.
option(USERMATH_SANITIZE "Build usermath with ASan + UBSan" ON)
if(USERMATH_SANITIZE)
    target_compile_options(usermath PUBLIC -fsanitize=address,undefined -g)
    target_link_options(usermath PUBLIC -fsanitize=address,undefined)
endif()

# test
add_executable(lexer_test tests/test_lexer.c)
target_link_libraries(lexer_test PRIVATE usermath)
add_test(NAME lexer COMMAND lexer_test)

add_executable(parser_test tests/test_parser.c)
target_link_libraries(parser_test PRIVATE usermath)
add_test(NAME parser COMMAND parser_test)

add_executable(expr_test tests/test_expr.c)
target_link_libraries(expr_test PRIVATE usermath)
add_test(NAME expr COMMAND expr_test)

add_executable(classifier_test tests/test_classifier.c)
target_link_libraries(classifier_test PRIVATE usermath)
add_test(NAME classifier COMMAND classifier_test)