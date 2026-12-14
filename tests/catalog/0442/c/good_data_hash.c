#include <stdint.h>

int hash_slot(const int *table, const char *key)
{
    uint32_t hash = 5381U;
    while (*key != '\0') {
        hash = (hash * 33U) + (uint8_t)*key;   /* wrapping is intended in a hash */
        key++;
    }
    return table[hash % 64U];
}
