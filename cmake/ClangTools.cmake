include_guard(GLOBAL)

function(_code_writer_find_program out_var)
  set(options)
  set(oneValueArgs NAME)
  set(multiValueArgs HINTS)
  cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})
  find_program(${out_var} NAMES "${ARG_NAME}" HINTS ${ARG_HINTS})
endfunction()

function(code_writer_enable_clang_tidy target_name)
  if (NOT TARGET "${target_name}")
    message(FATAL_ERROR "code_writer_enable_clang_tidy: target '${target_name}' not found")
  endif()

  _code_writer_find_program(CODE_WRITER_CLANG_TIDY_EXE NAME clang-tidy)
  if (NOT CODE_WRITER_CLANG_TIDY_EXE)
    message(WARNING "clang-tidy not found; skipping clang-tidy integration for ${target_name}")
    return()
  endif()

  # Use compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS ON)
  set_property(TARGET "${target_name}" PROPERTY CXX_CLANG_TIDY "${CODE_WRITER_CLANG_TIDY_EXE}")
endfunction()

function(code_writer_add_clang_format_target target_name)
  _code_writer_find_program(CODE_WRITER_CLANG_FORMAT_EXE NAME clang-format)
  if (NOT CODE_WRITER_CLANG_FORMAT_EXE)
    message(WARNING "clang-format not found; '${target_name}' will be a no-op target")
    add_custom_target("${target_name}" COMMAND ${CMAKE_COMMAND} -E echo "clang-format not found")
    return()
  endif()

  file(GLOB_RECURSE CODE_WRITER_FORMAT_FILES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.[ch]pp"
    "${CMAKE_SOURCE_DIR}/src/*.[ch]c"
    "${CMAKE_SOURCE_DIR}/include/*.[ch]pp"
    "${CMAKE_SOURCE_DIR}/include/*.[ch]"
  )

  add_custom_target("${target_name}"
    COMMAND "${CODE_WRITER_CLANG_FORMAT_EXE}" -i
      ${CODE_WRITER_FORMAT_FILES}
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Running clang-format"
  )
endfunction()

function(code_writer_add_clang_tidy_target target_name)
  set(options)
  set(oneValueArgs BUILD_DIR)
  set(multiValueArgs SOURCES)
  cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

  _code_writer_find_program(CODE_WRITER_CLANG_TIDY_EXE NAME clang-tidy)
  if (NOT CODE_WRITER_CLANG_TIDY_EXE)
    message(WARNING "clang-tidy not found; '${target_name}' will be a no-op target")
    add_custom_target("${target_name}" COMMAND ${CMAKE_COMMAND} -E echo "clang-tidy not found")
    return()
  endif()

  if (NOT ARG_BUILD_DIR)
    set(ARG_BUILD_DIR "${CMAKE_BINARY_DIR}")
  endif()

  if (NOT ARG_SOURCES)
    message(FATAL_ERROR "code_writer_add_clang_tidy_target: SOURCES is required")
  endif()

  set(cmds)
  foreach(src IN LISTS ARG_SOURCES)
    list(APPEND cmds
      COMMAND "${CODE_WRITER_CLANG_TIDY_EXE}" "-p=$<SHELL_PATH:${ARG_BUILD_DIR}>" "$<SHELL_PATH:${CMAKE_SOURCE_DIR}/${src}>"
    )
  endforeach()

  add_custom_target("${target_name}"
    ${cmds}
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Running clang-tidy"
  )
endfunction()

