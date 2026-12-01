#define SWAP(a, b) do { int keep_ = (a); (a) = (b); (b) = keep_; } while (0)

extern volatile int ready;
#define DEBUG_LEVEL 0

void wait_and_swap(int *left, int *right)
{
    while (!ready) {
    }
    if (DEBUG_LEVEL > 1) {
        *left = 0;
    }
    SWAP(*left, *right);
    for (;;) {
        break;
    }
}
