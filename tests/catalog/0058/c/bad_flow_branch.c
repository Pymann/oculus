int branch_pick(int *values, int second)
{
    if (second) {
        return values[1];
    } else {
        return values[0];
    }
}
