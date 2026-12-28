#pragma once
#include <math.h>

// Keep CORE's float helper separate from libc's double powr declaration.
#if defined(HOST_CORE_POWR_FUNCTION) && !REAL_IS_DOUBLE
#define powr grbl_host_powr
#endif
