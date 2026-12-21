#include "greeter.h"

#include <cstdio>

extern "C" {

const char *greeter_version(void) {
    return "greeter 2.0 (C ABI, shared library)";
}

int greeter_add(int a, int b) {
    return a + b;
}

int greeter_format(const char *name, char *out, int out_size) {
    if (!out || out_size <= 0) {
        return -1;
    }
    const char *safe_name = (name && *name) ? name : "незнакомец";
    const int written = std::snprintf(out, static_cast<std::size_t>(out_size), "Привет, %s!", safe_name);
    if (written < 0 || written >= out_size) {
        if (out_size > 0) {
            out[0] = '\0';
        }
        return -1;
    }
    return written;
}

}  // extern "C"
