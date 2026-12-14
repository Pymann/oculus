static int changed_state;

static void advance(void)
{
    changed_state = (changed_state + 1) % 3;
}

int changed_step(void)
{
    if (changed_state == 1) {
        advance();
        if (changed_state == 1) {
            return 1;
        }
    }
    return 0;
}
