static int sum(void)
{
    const int limits[8] = { [3] = 10, [7] = 20 };
    const int plain[] = { 1, 2, 3 };   /* no designators */
    return limits[3] + plain[2];
}
