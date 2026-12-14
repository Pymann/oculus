static int next_serial = 1;

struct Ticket {
    Ticket() = default;
    Ticket(const Ticket &other) : owner(other.owner), serial(next_serial++) {}
    int owner = 0;
    int serial = 0;
};
