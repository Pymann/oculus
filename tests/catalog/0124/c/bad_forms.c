int sum8(const int values[8]);
int code4(const char text[4]);

int tail(void)
{
    int samples[10] = { 0 };
    return sum8(&samples[4]) + sum8(samples + 3);
}

int short_code(void)
{
    return code4("ab");
}
