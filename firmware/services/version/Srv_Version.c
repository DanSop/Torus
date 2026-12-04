/// @file
/// @brief Holds the version information that the build passes in

// Own header
#include "Srv_Version.h"

// Standard library
#include <stdbool.h>

// ---- Private variables ----

// The build passes in the VERSION_ values, which come from the VERSION file and the git state
static const Srv_Version_Info_t g_version = {
    .major      = VERSION_MAJOR,
    .minor      = VERSION_MINOR,
    .patch      = VERSION_PATCH,
    .name       = VERSION_NAME,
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

const Srv_Version_Info_t *Srv_Version_Get(void)
{
    return &g_version;
}
