int loop_weights[4] = {1, 2, 3, 4};

[[unsequenced]] int loop_weighted(int value)
{
    int sum = 0;
    for (int index = 0; index < 4; ++index) {
        sum += value * loop_weights[index];
    }
    return sum;
}
