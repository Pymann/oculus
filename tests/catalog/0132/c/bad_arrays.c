static char input[16];
static char output[16];

int overlaps(void)
{
    return input < output + 16;
}
