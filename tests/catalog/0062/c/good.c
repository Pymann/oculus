static int sum(void)
{
    const int weights[4] = { 1, 2, 3, 4 };
    const int zeros[16] = { 0 };
    const int sparse[8] = { [2] = 5, [6] = 1 };
    const char name[10] = "abc";
    return weights[3] + zeros[0] + sparse[2] + name[0];
}
