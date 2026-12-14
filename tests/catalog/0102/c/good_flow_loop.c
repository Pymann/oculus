int loop_until_zero(int pending)
{
    int rounds = 0;
    while (pending > 0) {
        pending--;
        if (pending == 0) {
            return rounds;
        }
        rounds++;
    }
    return -1;
}
