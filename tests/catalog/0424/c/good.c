#include <stdalign.h>
#include <stdint.h>
#include <string.h>

static uint32_t read_word(const unsigned char *buffer)
{
    uint32_t word = 0U;
    memcpy(&word, &buffer[1], sizeof word);
    return word;
}

static uint32_t first_word(void)
{
    alignas(uint32_t) unsigned char storage[16] = { 0 };
    const uint32_t *words = (const uint32_t *)storage;   /* storage is aligned for uint32_t */
    return words[0];
}
