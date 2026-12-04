/// @file
/// @brief System calls the C library expects from its platform
///
/// The firmware has no heap and no files, so every one of them fails. The C library declares these only in its
/// own private headers, which is why they are declared here

#ifndef SYSCALLS_H_
#define SYSCALLS_H_

// Standard library
#include <stddef.h>
#include <sys/stat.h>

/// @brief Heap growth, always refused: every malloc() fails, which keeps dynamic allocation out of the firmware
void *_sbrk(ptrdiff_t increment);

/// @brief File write, always refused. Output goes through the console, never through stdout
int _write(int file, const char *data, int length);

/// @brief File read, always refused
int _read(int file, char *data, int length);

/// @brief File close, always refused
int _close(int file);

/// @brief File seek, always refused
int _lseek(int file, int offset, int origin);

/// @brief File status, always refused
int _fstat(int file, struct stat *status);

/// @brief Terminal check, always false
int _isatty(int file);

#endif // SYSCALLS_H_
