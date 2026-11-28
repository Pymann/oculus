#include <wchar.h>

static int same_start(void)
{
    const wchar_t *title = L"Report" L"2026";
    const wchar_t *other = L"Report" "2026";   /* unprefixed part takes the prefix */
    return title[0] == other[0];
}
