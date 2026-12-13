#include <cstdio>
#include <string>
#include <unistd.h>

class ConfigLoader {
public:
    explicit ConfigLoader(std::string path) : path_(std::move(path)) {}
    std::FILE *open() const
    {
        if (access(path_.c_str(), R_OK) != 0) {
            return nullptr;
        }
        return std::fopen(path_.c_str(), "r");
    }
private:
    std::string path_;
};

std::FILE *method_open(const char *path)
{
    const ConfigLoader loader(path);
    return loader.open();
}
