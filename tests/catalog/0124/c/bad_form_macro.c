#define WINDOW 8

int filter(const int window[WINDOW]);

int macro_filter(void)
{
    int history[WINDOW - 2] = { 0 };
    return filter(history);
}
