int parse_flag(const char *text)
{
    int flag = 0;
    if (text[0] == 'y') {
        flag = 1;
    }
    return flag;
}
