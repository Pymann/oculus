/* OC-0085: the cast inside the library macro is not the project's; the
 * project's own cast is reported. */
#include <ctrl_lib.h>

int name_handle(void *handle, const char *text)
{
    char *own = (char *)text;
    (void)own;
    return CTRL_SET_NAME(handle, text);
}
