# cython: language_level=3
#
# A pysim kernel: any Cython module exposing
#     cdef api long long kernel(long long a, long long b) noexcept
# can be loaded by pysim. The `api` keyword exports a C function pointer that
# the host retrieves from the module's __pyx_capi__ table.

cdef api long long kernel(long long a, long long b) noexcept:
    return a + b
