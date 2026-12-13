#include <cstdio>
#include <unistd.h>

template <typename Value>
void report_twice(const char *path, Value value)
{
    std::FILE *out = std::fopen(path, "a");
    if (out == nullptr) {
        return;
    }
    if (fork() == 0) {
        (void)std::fprintf(out, "child %ld\n", static_cast<long>(value));
        _exit(0);
    }
    (void)std::fprintf(out, "parent %ld\n", static_cast<long>(value));
    (void)std::fclose(out);
}

void tmpl_report(const char *path)
{
    report_twice(path, 42);
}
