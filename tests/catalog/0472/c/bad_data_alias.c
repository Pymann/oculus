void alias_patch(void)
{
    char *message = "error: none";
    char *detail = message + 7;
    *detail = 'N';
}
