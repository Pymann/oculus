static const int alias_port = 80;

void alias_override(int port)
{
    const int *view = &alias_port;
    int *writable = (int *)view;
    int *other = writable;
    *other = port;
}
