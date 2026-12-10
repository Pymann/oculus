// OC-0172: a pointer freed inside `if (p != nullptr)` is released on every
// path (the branch around it holds a null pointer), and one handed to an owner
// through a C++ library function (std::make_unique<Owner>(f)) is no longer the
// function's: neither is reported.  Lines 40 and 46 still are.
#include <cstdio>
#include <cstdlib>
#include <memory>

struct Input { virtual ~Input() = default; };
struct FileInput : Input {
    explicit FileInput(FILE *file) : file_(file) {}
    ~FileInput() override { static_cast<void>(std::fclose(file_)); }
    FILE *file_;
};

std::unique_ptr<Input> open_any(const char *path) {
    FILE *const f = std::fopen(path, "rb");
    if (f == nullptr) { return nullptr; }
    std::unique_ptr<Input> raw = std::make_unique<FileInput>(f);
    return raw;
}

int count_lines(const char *path) {
    int lines = 0;
    FILE *const f = std::fopen(path, "r");
    if (f != nullptr) {
        char line[256]{};
        while (std::fgets(line, sizeof(line), f) != nullptr) {
            if (line[0] == '#') { continue; }
            ++lines;
        }
        static_cast<void>(std::fclose(f));
    }
    return lines;
}

void kept_when_set(void) {
    char *const buf = static_cast<char *>(std::malloc(16));
    if (buf != nullptr) { buf[0] = 'x'; }
}

int early_leak(int n) {
    char *const buf = static_cast<char *>(std::malloc(16));
    if (buf == nullptr) { return -1; }
    buf[0] = 'x';
    return n;
}
