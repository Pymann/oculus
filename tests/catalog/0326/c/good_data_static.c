int static_delta(int input)
{
    static int last;
    int delta = input - last;
    last = input;          /* read by the next call */
    return delta;
}
