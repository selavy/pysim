# cython: language_level=3

cdef public long long kernel_sub(long long a, long long b) noexcept nogil:
    return a - b
