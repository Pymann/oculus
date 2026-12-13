#include <stdlib.h>

typedef struct alias_account {
    long id;
    long balance;
} alias_account;

typedef alias_account *alias_account_ref;

alias_account_ref alias_open(long id)
{
    alias_account_ref account = malloc(sizeof(alias_account));
    if (account != NULL) {
        account->id = id;
        account->balance = 0;
    }
    return account;
}
