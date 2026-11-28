#include <wchar.h>

static const wchar_t *reset(void)
{
    return L"\x1B" L"cm";
}
