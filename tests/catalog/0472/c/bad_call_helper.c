static void helper_terminate(char *text, int position)
{
    text[position] = '\0';
}

void helper_shorten(void)
{
    helper_terminate("truncate me", 8);
}
