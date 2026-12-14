struct packet {
    int length;
    int kind;
};

int field_is_long(const struct packet *packet)
{
    if (packet->length > 100) {
        if (packet->length > 10) {
            return 1;
        }
    }
    return 0;
}
