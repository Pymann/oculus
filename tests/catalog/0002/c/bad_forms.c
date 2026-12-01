struct packet {
    int length;
    char data[0];
};

int classify(int value)
{
    int table[8] = { [0 ... 3] = 1 };
    __typeof__(value) copy = value;
    switch (value) {
    case 1 ... 5:
        return table[0];
    default:
        break;
    }
    return copy ?: 0b101;
}
