struct line_cursor {
    const char *at;
    int column;
};

int line_columns(const char *text)
{
    char copy[64];
    struct line_cursor cursor;
    int index = 0;
    while ((index < 63) && (text[index] != '\0')) {
        copy[index] = text[index];
        index++;
    }
    copy[index] = '\0';
    cursor.at = copy;          /* the cursor dies with the array */
    cursor.column = 0;
    while (*cursor.at != '\0') {
        cursor.at++;
        cursor.column++;
    }
    return cursor.column;
}
