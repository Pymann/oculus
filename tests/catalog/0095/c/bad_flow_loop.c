void loop_copy(int *target, const int *source, int count)
{
    int index = 0;
    while (index < count - 1) {
        target[index] = source[++index];
    }
}
