int branch_store(int *values, int second, int input)
{
    if (second) {
        values[1] = input;
        return 1;
    }
    return values[0];
}
