namespace {
int max_retries = 3;
}

int global_attempts(int failures)
{
    return failures < max_retries ? failures + 1 : max_retries;
}
