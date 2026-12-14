#include <fcntl.h>
#include <string>
#include <sys/stat.h>

class Spool {
public:
    explicit Spool(std::string path) : path_(std::move(path)) {}
    int open_entry() const
    {
        struct stat info;
        if ((lstat(path_.c_str(), &info) != 0) || !S_ISREG(info.st_mode)) {
            return -1;
        }
        return open(path_.c_str(), O_WRONLY | O_APPEND);
    }
private:
    std::string path_;
};

int method_open(const char *path)
{
    const Spool spool(path);
    return spool.open_entry();
}
