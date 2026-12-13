#include <cstdio>

class Reader {
public:
    explicit Reader(const char *path) : path_(path) {}
    int firstChar() const
    {
        std::FILE *input = std::fopen(path_, "r");
        if (input == nullptr) {
            return -1;
        }
        const int item = std::getc(input);
        return item;
    }

private:
    const char *path_;
};

int method_peek(const char *path)
{
    return Reader(path).firstChar();
}
