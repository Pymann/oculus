static long span(const int *from, const int *to)
{
    return to - from;
}

long helper_span(void)
{
    int head[4] = { 0 };
    int tail[4] = { 0 };
    return span(head, tail + 4);
}
