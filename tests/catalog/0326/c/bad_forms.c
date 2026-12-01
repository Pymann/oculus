int compute(int input);

int forms(int input)
{
    int result = compute(input);
    int count = input;
    count = input * 2;
    result = compute(count);
    result = count + 1;
    input += 3;
    return result;
}
