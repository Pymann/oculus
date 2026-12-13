static const int early_retries = 3;

void early_set_retries(int value)
{
    if (value < 0) {
        return;
    }
    *(int *)&early_retries = value;
}
