#include <cstdio>
#include <string>
#include <unistd.h>

std::FILE *local_open_report(const std::string &directory)
{
    const std::string path = directory + "/report.txt";
    if (access(path.c_str(), F_OK) == 0) {
        return nullptr;
    }
    return std::fopen(path.c_str(), "w");
}
