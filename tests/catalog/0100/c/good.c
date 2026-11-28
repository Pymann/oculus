static float sum_steps(void)
{
    float total = 0.0F;
    for (int index = 0; index < 10; index++) {
        total += (float)index * 0.1F;
    }
    return total;
}
