#include <locale.h>
#include <stdio.h>

static const char *saved_locale;

void global_switch(void)
{
    saved_locale = setlocale(LC_ALL, NULL);
    if (saved_locale == NULL) {
        return;
    }
    (void)setlocale(LC_ALL, "C");
    (void)printf("previous locale: %s\n", saved_locale);
}
