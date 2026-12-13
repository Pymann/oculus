int global_total;

int global_add(int value)
{
    return (global_total += value) * global_total;
}
