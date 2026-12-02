int log_line(const char *format, ...);

int report(int code)
{
    return log_line("code %d", code);
}
