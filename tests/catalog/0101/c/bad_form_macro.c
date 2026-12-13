#define SKIP_PAIR(position) ((position) += 2)

int macro_sum_marked(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; index++) {
        if (items[index] < 0) {
            SKIP_PAIR(index);
        } else {
            sum += items[index];
        }
    }
    return sum;
}
