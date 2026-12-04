# Reads VERSION and the git state, then writes version_info.h and artifact.cmake into OUTPUT_DIR.
# Script mode: cmake -DSOURCE_DIR=<repo root> -DOUTPUT_DIR=<dir> -DBOARD=<board> -DBUILD_TYPE=<debug|release> -P version.cmake

file(STRINGS "${SOURCE_DIR}/VERSION" VERSION_NUMBER LIMIT_COUNT 1)
if(NOT VERSION_NUMBER MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
    message(FATAL_ERROR "VERSION must hold MAJOR.MINOR.PATCH, found '${VERSION_NUMBER}'")
endif()
set(VERSION_MAJOR "${CMAKE_MATCH_1}")
set(VERSION_MINOR "${CMAKE_MATCH_2}")
set(VERSION_PATCH "${CMAKE_MATCH_3}")

# Leaves the result empty when git fails, for example in a source tree copied without its .git folder
function(git_query result)
    execute_process(
        COMMAND git ${ARGN}
        WORKING_DIRECTORY "${SOURCE_DIR}"
        OUTPUT_VARIABLE output
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
        RESULT_VARIABLE status
    )
    if(NOT status EQUAL 0)
        set(output "")
    endif()
    set(${result} "${output}" PARENT_SCOPE)
endfunction()

git_query(GIT_HASH rev-parse --short=7 HEAD)
git_query(GIT_BRANCH rev-parse --abbrev-ref HEAD)
git_query(GIT_COMMIT_DATE log -1 --format=%cs)
git_query(GIT_STATUS status --porcelain)
git_query(GIT_TAG describe --tags --exact-match HEAD)

if(GIT_HASH STREQUAL "")
    set(GIT_HASH "unknown")
    set(GIT_BRANCH "unknown")
    set(GIT_COMMIT_DATE "unknown")
endif()

if(GIT_STATUS STREQUAL "")
    set(GIT_DIRTY 0)
else()
    set(GIT_DIRTY 1)
endif()

# Only a clean tree sitting exactly on the tag v<VERSION> may call itself that version
if(GIT_TAG STREQUAL "v${VERSION_NUMBER}" AND NOT GIT_DIRTY)
    set(IS_RELEASE 1)
    set(VERSION_STRING "${VERSION_NUMBER}")
    set(ARTIFACT_NAME "torus-${BOARD}-v${VERSION_NUMBER}")
else()
    set(IS_RELEASE 0)
    set(VERSION_STRING "${VERSION_NUMBER}+g${GIT_HASH}")
    set(ARTIFACT_NAME "torus-${BOARD}-v${VERSION_NUMBER}-g${GIT_HASH}")
    if(GIT_DIRTY)
        string(APPEND VERSION_STRING ".dirty")
        string(APPEND ARTIFACT_NAME "-dirty")
    endif()
endif()

if(NOT BUILD_TYPE STREQUAL "release")
    string(APPEND ARTIFACT_NAME "-${BUILD_TYPE}")
endif()

# configure_file leaves the output untouched when nothing changed, so only a real change triggers a rebuild
configure_file("${CMAKE_CURRENT_LIST_DIR}/version_info.h.in" "${OUTPUT_DIR}/version_info.h" @ONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/artifact.cmake.in" "${OUTPUT_DIR}/artifact.cmake" @ONLY)
