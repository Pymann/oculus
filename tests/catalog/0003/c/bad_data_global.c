const int global_retries = 5;

void global_raise_retries(void)
{
    *(int *)&global_retries = 10;
}
