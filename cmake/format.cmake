# Formats the project sources with clang-format, or checks that they are formatted.
# Script mode: cmake -DMODE=<fix|check> -P format.cmake

get_filename_component(ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

find_program(CLANG_FORMAT clang-format)
if(NOT CLANG_FORMAT)
    message(FATAL_ERROR "clang-format not found; install it and add it to PATH")
endif()

file(GLOB_RECURSE sources "${ROOT_DIR}/firmware/*.c" "${ROOT_DIR}/firmware/*.h")

if(MODE STREQUAL "fix")
    execute_process(COMMAND "${CLANG_FORMAT}" -i ${sources} COMMAND_ERROR_IS_FATAL ANY)
elseif(MODE STREQUAL "check")
    execute_process(COMMAND "${CLANG_FORMAT}" --dry-run --Werror ${sources} RESULT_VARIABLE status)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "Sources are not formatted; run: build format")
    endif()
    message(STATUS "Formatting is clean")
else()
    message(FATAL_ERROR "MODE must be fix or check")
endif()
