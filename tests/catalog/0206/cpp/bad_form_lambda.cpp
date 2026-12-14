#include <cstdio>
#include <cstdlib>

void lambda_show()
{
    const char *user = std::getenv("USER");
    if (user == nullptr) {
        return;
    }
    auto shell_known = []() { return std::getenv("SHELL") != nullptr; };
    if (shell_known()) {
        std::printf("user %s\n", user);
    }
}
