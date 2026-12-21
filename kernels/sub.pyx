# cython: language_level=3, cdivision=True

cdef public long long kernel_sub(long long a, long long b,
                                 void (*callback)(void*) noexcept nogil,
                                 void* ctx) noexcept nogil:
    if a % 2 == 0:
        callback(ctx)
    return a - b
