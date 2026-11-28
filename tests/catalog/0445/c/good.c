static int average(int sum, int count)
{
    int result = 0;
    if (count != 0) {
        result = sum / count;
    }
    return result;
}

static double ratio(double top, double bottom)
{
    return top / bottom;   /* floating point: not reported by default */
}
