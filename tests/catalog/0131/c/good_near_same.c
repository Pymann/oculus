long same_span(void)
{
    char buffer[16] = "abcdef";
    return &buffer[5] - &buffer[1];
}
