/* OC-0237: plugin_entry is looked up by its name (as with dlsym or a JIT), so
 * it has callers the source does not show. never_called has none. */
#include <string.h>

static const char *const entry_name = "plugin_entry";

int main(void) {
    return (int)strlen(entry_name) - 12;
}
