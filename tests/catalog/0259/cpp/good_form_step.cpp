int step_sum_even_slots(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; index += 2) {
        if (items[index] == 0) {
            continue;
        }
        sum += items[index];
    }
    return sum;
}
