/// @file
/// @brief What this firmware image is: version number, the git commit it was built from, board and build type
///
/// The number comes from the VERSION file and the rest from git at build time, so an image can always be traced
/// back to its source. The version string is `0.4.0` for a release built from its tag, `0.4.0+g1a2b3c4` for any
/// other commit, and ends in `.dirty` when the build had uncommitted changes

#ifndef VERSION_H_
#define VERSION_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Identity of the running image
typedef struct version_info
{
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
    const char *string; ///< Full version string, as shown in the boot banner
    const char *gitHash;
    const char *gitBranch;
    const char *commitDate; ///< Date of the commit, YYYY-MM-DD
    bool isDirty;           ///< Built with uncommitted changes
    bool isRelease;         ///< Built from a clean tree on the tag of this version
    const char *board;
    const char *buildType; ///< "debug" or "release"
    const char *compiler;
} version_info_t;

/// @brief The identity of the running image
const version_info_t *version_get(void);

#endif // VERSION_H_
