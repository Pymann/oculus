#include <cstdio>

class Console {
public:
    void echo(std::FILE *input)
    {
        char line[128];
        if (std::fgets(line, static_cast<int>(sizeof line), input) != nullptr) {
            (void)std::fprintf(out_, line);
        }
    }

private:
    std::FILE *out_ = stdout;
};

void method_echo(Console &console)
{
    console.echo(stdin);
}
