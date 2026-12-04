/// @file
/// @brief Identifies the firmware image: its version number, the git commit it was built from and its board
///
/// The version number comes from the VERSION file and the other values come from git at build time. An image can
/// therefore always be traced back to its source. The version string is `0.4.0` for a release that is built from
/// its tag and `0.4.0-g1a2b3c4` for any other commit. It ends in `-dirty` when the build had uncommitted changes.
/// The version name is the product name followed by the version string, for example `Torus-v0.4.0`

#ifndef SRV_VERSION_H_
#define SRV_VERSION_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Holds the identity of the running image
typedef struct Srv_Version_Info
{
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
    const char *name;   ///< The version name, as it is shown in the prompt, on the boot screen and in file names
    const char *string; ///< The version string without the product name
    const char *gitHash;
    const char *gitBranch;
    const char *commitDate; ///< The date of the commit in the form YYYY-MM-DD
    bool isDirty;           ///< True when the image was built with uncommitted changes
    bool isRelease;         ///< True when the image was built from a clean tree on the tag of this version
    const char *board;
    const char *compiler;
} Srv_Version_Info_t;

/// @brief Returns the identity of the running image
const Srv_Version_Info_t *Srv_Version_Get(void);

#endif // SRV_VERSION_H_
