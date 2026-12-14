static void skip_blanks(const char *text, int *position)
{
    while (text[*position] == ' ') {
        (*position)++;
    }
}

int helper_count_tokens(const char *text, int length)
{
    int tokens = 0;
    for (int position = 0; position < length; position++) {
        skip_blanks(text, &position);
        tokens++;
    }
    return tokens;
}
