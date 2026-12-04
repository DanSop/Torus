/// @file
/// @brief Holds the version information that the build passes in

// Own header
#include "Version.h"

// Standard library
#include <stdbool.h>

// ---- Private variables ----

// The build passes in the VERSION_ values, which come from the VERSION file and the git state
static const Version_Info_t g_version = {
    .major      = VERSION_MAJOR,
    .minor      = VERSION_MINOR,
    .patch      = VERSION_PATCH,
    .string     = VERSION_STRING,
    .gitHash    = VERSION_GIT_HASH,
    .gitBranch  = VERSION_GIT_BRANCH,
    .commitDate = VERSION_COMMIT_DATE,
    .isDirty    = (VERSION_IS_DIRTY != 0),
    .isRelease  = (VERSION_IS_RELEASE != 0),
    .board      = TORUS_BOARD_NAME,
    .compiler   = "arm-none-eabi-gcc " __VERSION__,
};

// ---- Public functions ----

const Version_Info_t *Version_Get(void)
{
    return &g_version;
}
