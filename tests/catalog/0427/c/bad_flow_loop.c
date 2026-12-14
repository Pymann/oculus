static const int loop_limits[4] = {1, 2, 3, 4};

void loop_reset_limits(void)
{
    int *writable = (int *)loop_limits;
    for (int index = 0; index < 4; ++index) {
        writable[index] = 0;
    }
}
