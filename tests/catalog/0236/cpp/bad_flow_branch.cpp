void classify(int value)
{
    int bucket = 0;
    if (value < 0) {
        bucket = -1;
    } else {
        bucket = value / 10;
    }
    bucket += 1;
}
