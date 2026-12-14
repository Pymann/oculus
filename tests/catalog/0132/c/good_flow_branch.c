int branch_inside(int far)
{
    char line[16] = "abcdef";
    const char *cursor = line + 1;
    if (far != 0) {
        cursor = line + 10;
    }
    return cursor <= line + 16;
}
