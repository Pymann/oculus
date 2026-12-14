long branch_used(int spill)
{
    char line[16] = "abc";
    char spare[16] = "def";
    const char *end = line + 3;
    if (spill != 0) {
        end = spare + 3;
    }
    return end - line;
}
