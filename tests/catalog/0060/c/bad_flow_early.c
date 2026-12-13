int early_parse_sign(const char *text)
{
    int sign;
    if (text[0] == '\0') {
        return sign;
    }
    sign = (text[0] == '-') ? -1 : 1;
    return sign;
}
