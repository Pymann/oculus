typedef void (*handler_t)(int code, void *context);

static void ignore_context(int code, void *context)
{
    (void)context;
    (void)code;
}

static handler_t default_handler(void)
{
    return &ignore_context;
}
