cmake_minimum_required(VERSION 3.24)

project(code_writer VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CODE_WRITER_ENABLE_WERROR "Treat warnings as errors" OFF)
option(CODE_WRITER_ENABLE_CLANG_TIDY "Enable clang-tidy integration (configure-time)" ON)
option(CODE_WRITER_ENABLE_CLANG_FORMAT_TARGET "Enable clang-format target" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

add_library(code_writer_lib
  src/lib.cpp
  src/plan.cpp
  src/git_planner.cpp
  src/cli.cpp
  src/vscode_executor.cpp
  src/win/keyboard.cpp
  src/win/clipboard.cpp
)
target_include_directories(code_writer_lib PUBLIC
  "${CMAKE_CURRENT_LIST_DIR}/include"
)
target_compile_features(code_writer_lib PUBLIC cxx_std_20)

add_executable(code_writer
  src/main.cpp
)
target_link_libraries(code_writer PRIVATE code_writer_lib)
target_compile_features(code_writer PRIVATE cxx_std_20)

if (WIN32)
  target_link_libraries(code_writer_lib PRIVATE user32)
endif()

if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(code_writer_lib PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(code_writer PRIVATE -Wall -Wextra -Wpedantic)
  if (CODE_WRITER_ENABLE_WERROR)
    target_compile_options(code_writer_lib PRIVATE -Werror)
    target_compile_options(code_writer PRIVATE -Werror)
  endif()
endif()

include(ClangTools)

if (CODE_WRITER_ENABLE_CLANG_TIDY)
  code_writer_enable_clang_tidy(code_writer_lib)
  code_writer_enable_clang_tidy(code_writer)
endif()

if (CODE_WRITER_ENABLE_CLANG_FORMAT_TARGET)
  code_writer_add_clang_format_target(code_writer_format)
endif()

code_writer_add_clang_tidy_target(code_writer_tidy
  BUILD_DIR "${CMAKE_BINARY_DIR}"
  SOURCES
    src/main.cpp
    src/lib.cpp
    src/plan.cpp
    src/git_planner.cpp
    src/cli.cpp
    src/vscode_executor.cpp
    src/win/keyboard.cpp
    src/win/clipboard.cpp
    include/code_writer/lib.hpp
    include/code_writer/plan.hpp
    include/code_writer/git_planner.hpp
    include/code_writer/cli.hpp
    include/code_writer/vscode_executor.hpp
    include/code_writer/win/keyboard.hpp
    include/code_writer/win/clipboard.hpp
)

add_custom_target(check)
if (TARGET code_writer_format)
  add_dependencies(check code_writer_format)
endif()
if (TARGET code_writer_tidy)
  add_dependencies(check code_writer_tidy)
endif()

