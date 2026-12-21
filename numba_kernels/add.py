from numba import cfunc

from numbasim_support import KERNEL_SIGNATURE, call_callback


@cfunc(KERNEL_SIGNATURE, cache=True)
def kernel(a, b, callback, ctx):
    if a % 2 == 0:
        call_callback(callback, ctx)
    return a + b
