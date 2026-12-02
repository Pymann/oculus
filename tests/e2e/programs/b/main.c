int setup(void);
int unused_b(void);

int setup(void)
{
    return 2;
}

int unused_b(void)
{
    return 3;
}

int main(void)
{
    return setup();
}
