int loop_factorial(int n)
{
    int result = 1;
    int factor;
    for (factor = n; factor > 1; --factor) {
        result = result * factor;
    }
    return result;
}
