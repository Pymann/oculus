int switch_read(int which)
{
    int base = 7;
    int *start = &base;
    int offset = 0;
    switch (which) {
    case 1:
        offset = 1;
        break;
    case 2:
        offset = 3;
        break;
    default:
        break;
    }
    return start[offset];
}
