enum Port { port_none = 0, port_low = 2, port_high = 4 };

Port gap_port()
{
    const int raw = 3;
    return static_cast<Port>(raw);
}
