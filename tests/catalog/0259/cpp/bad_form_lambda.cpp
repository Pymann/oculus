int lambda_positive(const int *items, int count)
{
    auto tally = [items, count]() {
        int found = 0;
        int index = 0;
        while (index < count) {
            int value = items[index++];
            if (value <= 0) {
                continue;
            }
            found++;
        }
        return found;
    };
    return tally();
}
