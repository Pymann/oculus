#include <stdio.h>

class MethodJournal {
public:
    explicit MethodJournal(const char *path) : path_(path), in_(nullptr), out_(nullptr) {}
    void open_both()
    {
        in_ = fopen(path_, "r");
        out_ = fopen(path_, "a");
    }
private:
    const char *path_;
    FILE *in_;
    FILE *out_;
};

void method_use(const char *path)
{
    MethodJournal journal(path);
    journal.open_both();
}
