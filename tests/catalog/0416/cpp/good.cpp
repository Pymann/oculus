#include <cstdio>
#include <cstring>

struct PlainRecord {
    char tag;
    int value;
};

void plain_save(std::FILE *file, int value)
{
    PlainRecord record;
    std::memset(&record, 0, sizeof record);
    record.tag = 'p';
    record.value = value;
    (void)std::fwrite(&record, sizeof record, 1, file);
}
