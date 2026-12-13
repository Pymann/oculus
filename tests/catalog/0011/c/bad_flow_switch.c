int switch_shift(int value, int mode)
{
    switch (mode) {
    case 1:
        value << 1;
        break;
    default:
        break;
    }
    return value;
}
