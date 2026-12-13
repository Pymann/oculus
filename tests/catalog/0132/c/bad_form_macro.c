#define MACRO_BEFORE(p, q) ((p) < (q))

int macro_before(void)
{
    short table[8] = { 0 };
    short other = 0;
    return MACRO_BEFORE(&other, table);
}
