# Programs the current image through the on-board ST-LINK with STM32CubeProgrammer.
# Script mode: cmake -DGENERATED_DIR=<dir> -DOUT_DIR=<dir> -P flash.cmake

include("${GENERATED_DIR}/artifact.cmake")

find_program(PROGRAMMER STM32_Programmer_CLI)
if(NOT PROGRAMMER)
    message(FATAL_ERROR "STM32_Programmer_CLI not found; install STM32CubeProgrammer and add its bin folder to PATH")
endif()

execute_process(
    COMMAND "${PROGRAMMER}" -c port=SWD mode=UR -w "${OUT_DIR}/${ARTIFACT_NAME}.elf" -v -rst
    COMMAND_ERROR_IS_FATAL ANY
)
