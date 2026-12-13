enum Port { port_none = 0, port_low = 2, port_high = 4 };

int open_port(Port port);

int elem_open_all()
{
    constexpr int codes[] = { 0, 2, 4 };
    int total = 0;
    for (const int code : codes) {
        total += open_port(static_cast<Port>(code));
    }
    return total;
}
