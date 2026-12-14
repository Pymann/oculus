/* A function that hangs for every value but one: after --hang-limit cells
 * timed out, the others are not run. */
int wait_for(int flag)
{
    volatile int spins = 0;
    while (flag != 7) {
        spins++;
    }
    return flag;
}
