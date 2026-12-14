int lambda_count_valid(const unsigned *items, int count)
{
    auto valid = [](unsigned value) { return value >= 0U; };
    int total = 0;
    for (int index = 0; index < count; index++) {
        total += valid(items[index]) ? 1 : 0;
    }
    return total;
}
