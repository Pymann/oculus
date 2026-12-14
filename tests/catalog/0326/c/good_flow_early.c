int compute(int input);

int early_error(int input)
{
    int error = compute(input);
    if (error != 0) {
        return error;
    }
    error = compute(input + 1);
    return error;
}
