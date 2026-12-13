#include <threads.h>

#define WITH_LOCK(m) (void)mtx_lock(&(m))
#define END_LOCK(m) (void)mtx_unlock(&(m))

static mtx_t macro_screen;
static mtx_t macro_keyboard;

void macro_draw(void)
{
    WITH_LOCK(macro_screen);
    WITH_LOCK(macro_keyboard);
    END_LOCK(macro_keyboard);
    END_LOCK(macro_screen);
}

void macro_type(void)
{
    WITH_LOCK(macro_keyboard);
    WITH_LOCK(macro_screen);
    END_LOCK(macro_screen);
    END_LOCK(macro_keyboard);
}
