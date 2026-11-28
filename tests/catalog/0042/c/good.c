static int settings(void)
{
    const int timeout_seconds = 10;
    const int none = 0;
    const char terminator = '\0';
    return timeout_seconds + none + terminator;
}
