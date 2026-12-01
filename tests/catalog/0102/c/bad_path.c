int classify(int value)
{
    if (value > 10) {
        if (value > 5) {
            return 2;
        }
        return 1;
    }
    return 0;
}
