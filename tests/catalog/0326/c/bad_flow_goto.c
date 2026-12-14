int compute(int input);

int goto_retry(int input)
{
    int status;
    status = compute(input);
    goto again;
again:
    status = compute(input + 1);
    return status;
}
