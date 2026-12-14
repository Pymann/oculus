int alias_reset(int value)
{
    int *alias = &value;
    if (value > 10) {
        *alias = 1;
        if (value > 5) {
            return 2;
        }
        return 1;
    }
    return 0;
}
