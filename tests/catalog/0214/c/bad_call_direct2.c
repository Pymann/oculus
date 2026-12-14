#include <errno.h>
#include <stddef.h>
#include <wchar.h>

/* mbrtowc reports EILSEQ through errno, which nobody cleared */
int direct2_valid(const char *bytes, size_t length)
{
    mbstate_t state = { 0 };
    wchar_t wide;
    size_t used = mbrtowc(&wide, bytes, length, &state);
    return !((used == (size_t)-1) && (errno == EILSEQ));
}
