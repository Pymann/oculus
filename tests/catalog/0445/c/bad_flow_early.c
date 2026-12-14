int early_per_item(int total, int count)
{
    if (count < 0) {
        return -1;
    }
    return total / count;
}
