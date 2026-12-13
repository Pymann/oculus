#include <stdlib.h>

typedef struct form_account {
    long id;
    long balance;
} *account_ref;

account_ref form_open_account(long id)
{
    account_ref account = malloc(sizeof(account_ref));
    if (account != NULL) {
        account->id = id;
        account->balance = 0;
    }
    return account;
}
