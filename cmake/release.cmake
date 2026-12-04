# Checks that the release image was built from a clean tree on its version tag, then writes SHA256SUMS.
# Script mode: cmake -DGENERATED_DIR=<dir> -DOUT_DIR=<dir> -P release.cmake

include("${GENERATED_DIR}/artifact.cmake")

if(GIT_DIRTY)
    message(FATAL_ERROR "The tree has uncommitted changes; commit them before a release")
endif()
if(NOT IS_RELEASE)
    message(FATAL_ERROR "HEAD is not tagged v${VERSION_NUMBER}; tag it first: git tag -a v${VERSION_NUMBER} -m \"<what this version adds>\"")
endif()

set(checksums "")
foreach(extension elf bin hex map)
    set(fileName "${ARTIFACT_NAME}.${extension}")
    file(SHA256 "${OUT_DIR}/${fileName}" digest)
    string(APPEND checksums "${digest}  ${fileName}\n")
endforeach()
file(WRITE "${OUT_DIR}/SHA256SUMS" "${checksums}")

message(STATUS "Release ${VERSION_STRING} is in ${OUT_DIR}")
