enum class Kind { data = 0, control = 1 };

struct Packet {
    int kind = 5;
    int size = 0;
};

Kind field_kind()
{
    const Packet packet;
    return static_cast<Kind>(packet.kind);
}
