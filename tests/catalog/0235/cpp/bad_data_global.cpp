namespace {
int retry_limit = 3;
}

int global_attempts(int input)
{
    return input * 2;
}
