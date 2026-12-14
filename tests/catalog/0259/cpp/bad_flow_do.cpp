int do_count_digits(const char *text)
{
    int digits = 0;
    const char *cursor = text;
    do {
        if (*cursor < '0' || *cursor > '9') {
            continue;
        }
        digits++;
    } while (*cursor++ != '\0');
    return digits;
}
