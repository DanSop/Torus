/// @file
/// @brief Build-time firmware identity (SemVer, git metadata, board, compiler)

#ifndef SRV_VERSION_H_
#define SRV_VERSION_H_

// Standard library
#include <stdbool.h>
#include <stdint.h>

/// @brief Static firmware build metadata
typedef struct Srv_Version_Info
{
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
    const char *name;   ///< Product and version name (e.g., "Torus-v0.4.0")
    const char *string; ///< Version string without product prefix
    const char *gitHash;
    const char *gitBranch;
    const char *commitDate; ///< YYYY-MM-DD
    bool isDirty;           ///< True if built with uncommitted changes
    bool isRelease;         ///< True if built from a clean tree on tag v<VERSION>
    const char *board;
    const char *compiler;
} Srv_Version_Info_t;

/// @brief Return pointer to static build version metadata
const Srv_Version_Info_t *Srv_Version_Get(void);

#endif // SRV_VERSION_H_
