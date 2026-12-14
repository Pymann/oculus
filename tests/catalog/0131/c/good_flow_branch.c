long branch_length(int full)
{
    char line[16] = "abcdef";
    const char *end = line + 2;
    if (full != 0) {
        end = line + 6;
    }
    return end - line;
}
