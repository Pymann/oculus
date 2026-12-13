#include <cstring>

template <typename Show>
void tmpl_status(Show show)
{
    char state[5];
    std::strcpy(state, "ready");
    show(state);
}

void tmpl_use(void (*show)(const char *))
{
    tmpl_status(show);
}
