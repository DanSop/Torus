// Own header
#include "version.h"

// Generated at build time from VERSION and git
#include "version_info.h"

// Standard library
#include <stdbool.h>

static const version_info_t g_version = {
    .major      = VERSION_INFO_MAJOR,
    .minor      = VERSION_INFO_MINOR,
    .patch      = VERSION_INFO_PATCH,
    .string     = VERSION_INFO_STRING,
    .gitHash    = VERSION_INFO_GIT_HASH,
    .gitBranch  = VERSION_INFO_GIT_BRANCH,
    .commitDate = VERSION_INFO_COMMIT_DATE,
    .isDirty    = (VERSION_INFO_IS_DIRTY != 0),
    .isRelease  = (VERSION_INFO_IS_RELEASE != 0),
    .board      = TORUS_BOARD_NAME,
    .buildType  = TORUS_BUILD_TYPE,
    .compiler   = "arm-none-eabi-gcc " __VERSION__,
};

const version_info_t *version_get(void)
{
    return &g_version;
}
