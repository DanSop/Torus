/// @file
/// @brief Failing newlib syscall stubs (no heap, no POSIX stdio/filesystem)
///
/// Declared explicitly to satisfy -Wmissing-prototypes.

#ifndef BSP_SYSCALLS_H_
#define BSP_SYSCALLS_H_

// Standard library
#include <stddef.h>
#include <sys/stat.h>

/// @brief Always fails with ENOMEM to forbid dynamic allocation
void *_sbrk(ptrdiff_t increment);

/// @brief Always fails with EBADF (serial I/O goes through Bsp_Uart, not stdout/stdin)
int _write(int file, const char *data, int length);
int _read(int file, char *data, int length);
int _close(int file);
int _lseek(int file, int offset, int origin);
int _fstat(int file, struct stat *status);
int _isatty(int file);

#endif // BSP_SYSCALLS_H_
