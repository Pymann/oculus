#include <cstring>

class Token {
public:
    explicit Token(const char *text) : text_(new char[std::strlen(text)])
    {
        std::strcpy(text_, text);
    }
    ~Token() { delete[] text_; }
    Token(const Token &) = delete;
    Token &operator=(const Token &) = delete;

private:
    char *text_;
};

void method_use(const char *text)
{
    Token token(text);
}
