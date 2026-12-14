#include <cstdio>
#include <cstdlib>

void percent_show_user()
{
    const char *user = std::getenv("USER");
    if (user != nullptr) {
        (void)std::printf("%s\n", user);
    }
}
