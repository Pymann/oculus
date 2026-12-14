#include <cstdio>
#include <cstdlib>

void lambda_report(int errors)
{
    const char *pattern = std::getenv("ERROR_FORMAT");
    auto report = [pattern](int count) {
        if (pattern != nullptr) {
            (void)std::printf(pattern, count);
        }
    };
    report(errors);
}
