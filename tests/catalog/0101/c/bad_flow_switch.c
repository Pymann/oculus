int switch_decode(const unsigned char *bytes, int length)
{
    int value = 0;
    for (int index = 0; index < length; index++) {
        switch (bytes[index]) {
        case 0xFF:
            index += 2;
            break;
        default:
            value += bytes[index];
            break;
        }
    }
    return value;
}
