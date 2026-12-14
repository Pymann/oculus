int compute(int input);

int early_code(int input)
{
    int code = compute(input);
    if (input < 0) {
        return -1;
    }
    code = compute(input + 1);
    return code;
}
