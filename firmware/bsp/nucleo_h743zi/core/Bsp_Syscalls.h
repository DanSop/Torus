/// @file
/// @brief Provides the system calls that the C library expects from its platform
///
/// The firmware has no heap and no files, so every one of these calls fails. The C library only declares these
/// functions in its own private headers, which is why they are declared here

#ifndef BSP_SYSCALLS_H_
#define BSP_SYSCALLS_H_

// Standard library
#include <stddef.h>
#include <sys/stat.h>

/// @brief Refuses every request to grow the heap. Every malloc() call therefore fails, which keeps dynamic
/// allocation out of the firmware
void *_sbrk(ptrdiff_t increment);

/// @brief Refuses every file write. Output goes through the console and never through stdout
int _write(int file, const char *data, int length);

/// @brief Refuses every file read
int _read(int file, char *data, int length);

/// @brief Refuses every file close
int _close(int file);

/// @brief Refuses every file seek
int _lseek(int file, int offset, int origin);

/// @brief Refuses every file status request
int _fstat(int file, struct stat *status);

/// @brief Reports that no file is a terminal
int _isatty(int file);

#endif // BSP_SYSCALLS_H_
