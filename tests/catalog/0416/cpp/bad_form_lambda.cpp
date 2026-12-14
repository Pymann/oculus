#include <cstdio>

struct LambdaEntry {
    char level;
    long when;
};

void lambda_log(std::FILE *file, const long *times, int count)
{
    auto save = [file](char level, long when) {
        LambdaEntry entry;
        entry.level = level;
        entry.when = when;
        (void)std::fwrite(&entry, sizeof entry, 1, file);
    };
    for (int index = 0; index < count; ++index) {
        save('i', times[index]);
    }
}
