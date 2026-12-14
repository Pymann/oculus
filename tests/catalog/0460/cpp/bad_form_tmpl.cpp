#include <unistd.h>

template <typename Id>
void tmpl_drop_group(Id group)
{
    static_cast<void>(setgid(static_cast<gid_t>(group)));
}

template void tmpl_drop_group<int>(int);
