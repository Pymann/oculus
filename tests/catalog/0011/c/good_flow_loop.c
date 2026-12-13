int loop_skip(const char *text)
{
    int index = 0;
    while (text[index] == ' ')
        index++;
    for (; text[index] == '-'; index++)
        ;
    return index;
}
