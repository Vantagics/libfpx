#ifndef LIBFPX_COMPAT_STRINGS_H
#define LIBFPX_COMPAT_STRINGS_H

#include <string.h>

#ifdef _MSC_VER
#ifndef bzero
#define bzero(ptr, size) memset((ptr), 0, (size))
#endif
#endif

#endif
