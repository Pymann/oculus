int branch_before(int use_spare)
{
    char line[16] = "abc";
    char spare[16] = "def";
    const char *cursor = line + 1;
    if (use_spare != 0) {
        cursor = spare + 1;
    }
    return cursor < line + 16;
}
