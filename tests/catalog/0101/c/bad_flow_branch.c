int branch_count_words(const char *text, int length)
{
    int words = 0;
    for (int index = 0; index < length; index++) {
        if (text[index] == '\\') {
            index++;
        } else if (text[index] == ' ') {
            words++;
        }
    }
    return words;
}
