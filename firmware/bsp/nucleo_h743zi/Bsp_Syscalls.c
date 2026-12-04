/// @file
/// @brief Implements the system calls of the C library, all of which fail

// Own header
#include "Bsp_Syscalls.h"

// Standard library
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>

#define SBRK_FAILED ((void *)-1)

// ---- Public functions ----

void *_sbrk(ptrdiff_t increment)
{
    errno = ENOMEM;

    return SBRK_FAILED;
}

int _write(int file, const char *data, int length)
{
    errno = EBADF;

    return -1;
}

int _read(int file, char *data, int length)
{
    errno = EBADF;

    return -1;
}

int _close(int file)
{
    errno = EBADF;

    return -1;
}

int _lseek(int file, int offset, int origin)
{
    errno = EBADF;

    return -1;
}

int _fstat(int file, struct stat *status)
{
    errno = EBADF;

    return -1;
}

int _isatty(int file)
{
    errno = EBADF;

    return 0;
}
