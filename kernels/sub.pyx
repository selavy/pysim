# cython: language_level=3

cdef api long long kernel(long long a, long long b) noexcept:
    return a - b
