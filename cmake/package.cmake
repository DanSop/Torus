# Copies the linked image into OUT_DIR under its versioned name, with .bin and .hex next to it.
# Script mode: cmake -DELF=<file> -DMAP=<file> -DOBJCOPY=<tool> -DGENERATED_DIR=<dir> -DOUT_DIR=<dir> -P package.cmake

include("${GENERATED_DIR}/artifact.cmake")

# Images from earlier commits would otherwise pile up next to the current one
file(GLOB staleFiles "${OUT_DIR}/torus-*" "${OUT_DIR}/SHA256SUMS")
if(staleFiles)
    file(REMOVE ${staleFiles})
endif()

file(MAKE_DIRECTORY "${OUT_DIR}")
file(COPY_FILE "${ELF}" "${OUT_DIR}/${ARTIFACT_NAME}.elf")
file(COPY_FILE "${MAP}" "${OUT_DIR}/${ARTIFACT_NAME}.map")
execute_process(
    COMMAND "${OBJCOPY}" -O binary "${ELF}" "${OUT_DIR}/${ARTIFACT_NAME}.bin"
    COMMAND_ERROR_IS_FATAL ANY
)
execute_process(
    COMMAND "${OBJCOPY}" -O ihex "${ELF}" "${OUT_DIR}/${ARTIFACT_NAME}.hex"
    COMMAND_ERROR_IS_FATAL ANY
)

message(STATUS "Torus ${VERSION_STRING} -> ${OUT_DIR}/${ARTIFACT_NAME}.elf")
