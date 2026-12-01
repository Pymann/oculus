int parse_flag(const char *text)
{
    int flag = 0;
    flag = 1;
    flag = (text[0] == 'y');
    return flag;
}
