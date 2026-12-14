int fallback_per_item(int total, int count)
{
    int safe = (count > 0) ? count : 1;
    return total / safe;
}
