static int limit(int value)
{
    int result = value;
    if (value > 100) {
        result = 100;
    } else if (value < 0) {
        result = 0;
    } else {
        result = value;
    }
    return result;
}
