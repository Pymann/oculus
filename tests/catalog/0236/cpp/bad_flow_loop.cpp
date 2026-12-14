void total_weight(const int *weights, int count)
{
    int total = 0;
    for (int index = 0; index < count; ++index) {
        total += weights[index];
    }
}
