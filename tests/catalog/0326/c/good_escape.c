void fill(int *target);

int filled(void)
{
    int value = 0;      /* fill() may read it before writing */
    fill(&value);
    return value;
}
