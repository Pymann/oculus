static char first(void)
{
    const char *greeting = "hello";
    char buffer[] = "hello";   /* a modifiable copy */
    buffer[0] = greeting[1];
    return buffer[0];
}
