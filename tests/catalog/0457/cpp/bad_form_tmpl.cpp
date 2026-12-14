#include <cstddef>
#include <cstdio>
#include <cstdlib>

template <std::size_t Size>
int tmpl_set_name(const char *name)
{
    char entry[Size];
    (void)std::snprintf(entry, Size, "APP_NAME=%s", name);
    return putenv(entry);
}

int tmpl_use(const char *name)
{
    return tmpl_set_name<64>(name);
}
