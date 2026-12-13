unsigned do_countdown(unsigned start)
{
    unsigned steps = 0u;
    do {
        steps++;
        start--;
        if (steps >= 100u) {
            break;
        }
    } while (start >= 0u);
    return steps;
}
