#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

class Descriptor {
public:
    explicit Descriptor(const char *path) : handle_(open(path, O_RDONLY | O_NOFOLLOW)) {}
    ~Descriptor()
    {
        if (handle_ != -1) {
            (void)close(handle_);
        }
    }
    Descriptor(const Descriptor &) = delete;
    Descriptor &operator=(const Descriptor &) = delete;
    bool regular() const
    {
        struct stat info;
        return (handle_ != -1) && (fstat(handle_, &info) == 0) && S_ISREG(info.st_mode);
    }
private:
    int handle_;
};

static bool is_regular_file(const char *path)
{
    const Descriptor file(path);
    return file.regular();
}
