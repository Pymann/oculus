int nested_count_words(const char *const *lines, int count)
{
    int words = 0;
    for (int line = 0; line < count; line++) {
        const char *cursor = lines[line];
        while (*cursor != '\0') {
            char symbol = *cursor;
            cursor++;
            if (symbol != ' ') {
                continue;
            }
            words++;
        }
    }
    return words;
}
