int setup(void);
int helper(void);

int setup(void)
{
    return helper();
}

int main(void)
{
    return setup();
}
