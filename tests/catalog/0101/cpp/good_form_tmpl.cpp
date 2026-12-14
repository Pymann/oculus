template <int Step>
int stride_total(const int *items, int count)
{
    int sum = 0;
    for (int index = 0; index < count; index += Step) {
        sum += items[index];
    }
    return sum;
}

int stride_use(const int *items, int count)
{
    return stride_total<3>(items, count);
}
