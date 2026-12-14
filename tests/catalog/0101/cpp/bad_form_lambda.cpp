int lambda_scan(const int *items, int count)
{
    auto scan = [items](int length) {
        int hits = 0;
        for (int index = 0; index < length; index++) {
            if (items[index] > 0) {
                hits++;
                index++;
            }
        }
        return hits;
    };
    return scan(count);
}
