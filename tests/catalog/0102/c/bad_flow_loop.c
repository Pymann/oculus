int loop_drain(int pending)
{
    int rounds = 0;
    while (pending > 0) {
        if (pending < 0) {
            return -1;
        }
        pending--;
        rounds++;
    }
    return rounds;
}
