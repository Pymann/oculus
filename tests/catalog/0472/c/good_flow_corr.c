static void corr_label(char *buffer, int has_buffer)
{
    char *text = has_buffer ? buffer : "none";
    if (has_buffer) {
        text[0] = 'X';   /* only when text points to buffer */
    }
}
