// OC-0337: a null pointer constant in the body of a library macro (SIG_DFL,
// RTLD_DEFAULT) or of a macro the library wraps a call in was not written by
// the user; only the 0 or NULL written at the use is reported.
#include <csignal>
#include <cstddef>
#include <dlfcn.h>

#define LOOKUP(name) dlsym(RTLD_DEFAULT, name)

void *find_symbol() {
    std::signal(SIGINT, SIG_DFL);
    return LOOKUP("entry");
}

void *written_null() {
    return dlsym(NULL, "entry");
}
