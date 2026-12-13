extern volatile bool idioms_ready;

int idioms_wait(int limit)
{
    int spins = 0;
    while (!idioms_ready) {
        spins++;
    }
    while (true) {
        if (spins > limit) {
            break;
        }
        spins++;
    }
    return spins;
}
