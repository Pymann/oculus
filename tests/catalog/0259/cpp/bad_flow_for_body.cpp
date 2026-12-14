int body_sum_unescaped(const char *text, int length)
{
    int sum = 0;
    for (int index = 0; index < length; index++) {
        if (text[index] == '\\') {
            index++;
            continue;
        }
        sum += text[index];
    }
    return sum;
}
