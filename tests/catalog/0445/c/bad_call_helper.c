static int helper_commas(const char *text)
{
    int count = 0;
    while (*text != '\0') {
        if (*text == ',') {
            count++;
        }
        text++;
    }
    return count;
}

int helper_width(int line_length, const char *line)
{
    return line_length / helper_commas(line);
}
