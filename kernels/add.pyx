# cython: language_level=3, cdivision=True
#
# A pysim kernel: kernels/<name>.pyx must define
#     cdef public long long kernel_<name>(long long a, long long b,
#                                         void (*callback)(void*) noexcept nogil,
#                                         void* ctx) noexcept nogil
# and call callback(ctx) whenever a is even. It is compiled into the pysim
# executable, so with link-time optimization the compiler can inline it (and
# the callback) into the summing loop.

cdef public long long kernel_add(long long a, long long b,
                                 void (*callback)(void*) noexcept nogil,
                                 void* ctx) noexcept nogil:
    if a % 2 == 0:
        callback(ctx)
    return a + b
