#include <cstdio>

void lambda_finish(std::FILE *stream)
{
    auto close = [stream]() { std::fclose(stream); };
    close();
    std::fflush(stream);
}
