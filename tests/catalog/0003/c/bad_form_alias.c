typedef void (*text_sink)(const char *text, int length);

static void write_text(const char *text)
{
    (void)text;
}

void alias_emit(const char *text)
{
    ((text_sink)write_text)(text, 5);
}
