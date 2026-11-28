static int clamp(int value)
{
    int result = value;
    if (result > 100) {
        result = 100;
    }
    return result;
}
