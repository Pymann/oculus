long used(const char *start, const char *cursor)
{
    return cursor - start;   /* both point into one buffer at the call site */
}

long call(void)
{
    char buffer[16] = "abc";
    return used(buffer, buffer + 3);
}
