#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace {

using Callback = void (*)(void*);
using KernelFn = long long (*)(long long, long long, Callback, void*);

constexpr const char* kSupportModule = "numbasim_support";

// Kernels call this whenever a is even; ctx points at the callback counter.
void count_callback(void* ctx) { ++*static_cast<unsigned long long*>(ctx); }

std::vector<std::string> available_kernels() {
    std::vector<std::string> names;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(NUMBASIM_KERNEL_DIR, ec)) {
        const auto& path = entry.path();
        if (path.extension() == ".py" && path.stem() != kSupportModule)
            names.push_back(path.stem().string());
    }
    std::sort(names.begin(), names.end());
    return names;
}

void print_usage(const char* prog) {
    fprintf(stderr,
            "usage: %s [kernel] [count]\n"
            "  kernel  numba kernel module to run on each (a, b) pair (default: add)\n"
            "          available:",
            prog);
    for (const auto& name : available_kernels()) fprintf(stderr, " %s", name.c_str());
    fprintf(stderr, "\n  count   number of elements in each random list (default: 10)\n");
}

// Starts Python as if it were the build's Python executable, so a virtualenv's
// site-packages (where numba is installed) are on sys.path.
bool init_python() {
    PyConfig config;
    PyConfig_InitPythonConfig(&config);
    PyStatus status = PyConfig_SetBytesString(&config, &config.program_name, NUMBASIM_PYTHON);
    if (!PyStatus_Exception(status)) status = Py_InitializeFromConfig(&config);
    PyConfig_Clear(&config);
    if (PyStatus_Exception(status)) {
        fprintf(stderr, "failed to initialize Python: %s\n", status.err_msg ? status.err_msg : "?");
        return false;
    }

    PyObject* sys_path = PySys_GetObject("path");  // borrowed
    PyObject* dir = PyUnicode_FromString(NUMBASIM_KERNEL_DIR);
    PyList_Insert(sys_path, 0, dir);
    Py_DECREF(dir);
    return true;
}

// Imports the kernel module, which JIT-compiles it with numba, and returns the
// address of the native code. The module is kept alive (leaked) so the code
// stays valid.
KernelFn load_kernel(const char* module_name) {
    PyObject* module = PyImport_ImportModule(module_name);
    if (!module) return nullptr;

    PyObject* kernel = PyObject_GetAttrString(module, "kernel");
    if (!kernel) {
        PyErr_Format(PyExc_ImportError, "module '%s' has no 'kernel' cfunc", module_name);
        return nullptr;
    }

    PyObject* address = PyObject_GetAttrString(kernel, "address");
    Py_DECREF(kernel);
    if (!address) {
        PyErr_Format(PyExc_TypeError, "'%s.kernel' is not a numba cfunc", module_name);
        return nullptr;
    }

    void* ptr = PyLong_AsVoidPtr(address);
    Py_DECREF(address);
    if (!ptr) return nullptr;
    return reinterpret_cast<KernelFn>(ptr);
}

std::vector<long long> random_list(std::mt19937_64& rng, std::size_t n) {
    std::uniform_int_distribution<long long> dist(0, 99);
    std::vector<long long> out(n);
    for (auto& v : out) v = dist(rng);
    return out;
}

void print_list(const char* name, const std::vector<long long>& v) {
    printf("%s = [", name);
    for (std::size_t i = 0; i < v.size(); ++i) printf(i ? ", %lld" : "%lld", v[i]);
    printf("]\n");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && (std::strcmp(argv[1], "-h") == 0 || std::strcmp(argv[1], "--help") == 0)) {
        print_usage(argv[0]);
        return 0;
    }
    const char* kernel_name = argc > 1 ? argv[1] : "add";
    const std::size_t count = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 10;

    if (!init_python()) return 1;

    KernelFn kernel = load_kernel(kernel_name);
    if (!kernel) {
        PyErr_Print();
        print_usage(argv[0]);
        Py_Finalize();
        return 1;
    }

    std::mt19937_64 rng{std::random_device{}()};
    const auto a = random_list(rng, count);
    const auto b = random_list(rng, count);
    print_list("a", a);
    print_list("b", b);

    unsigned long long callbacks = 0;
    long long result = 0;
    for (std::size_t i = 0; i < count; ++i) result += kernel(a[i], b[i], count_callback, &callbacks);

    printf("result = %lld\n", result);
    printf("callbacks = %llu\n", callbacks);

    Py_Finalize();
    return 0;
}
