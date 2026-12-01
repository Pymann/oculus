#include <stdio.h>

static const char *token_kinds[] = { "number", "string" };
static const char *password_prompt = "Password: ";

void ask(void)
{
    (void)fputs(password_prompt, stdout);
    (void)fputs(token_kinds[0], stdout);
}
