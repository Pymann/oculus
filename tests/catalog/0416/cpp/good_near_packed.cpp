#include <cstdint>
#include <cstdio>

struct PackedPair {
    std::int32_t first;
    std::int32_t second;
};

void packed_save(std::FILE *file, std::int32_t first, std::int32_t second)
{
    PackedPair pair;   /* two equal members, no padding */
    pair.first = first;
    pair.second = second;
    (void)std::fwrite(&pair, sizeof pair, 1, file);
}
