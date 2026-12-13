#include <fcntl.h>
#include <unistd.h>

class UniqueFd {
public:
    explicit UniqueFd(int handle) : handle_(handle) {}
    ~UniqueFd() { reset(); }
    UniqueFd(const UniqueFd &) = delete;
    UniqueFd &operator=(const UniqueFd &) = delete;
    void reset()
    {
        if (handle_ != -1) {
            (void)close(handle_);
            handle_ = -1;
        }
    }
    int get() const { return handle_; }
private:
    int handle_;
};

static void parent_logs(const char *path)
{
    UniqueFd log(open(path, O_WRONLY | O_APPEND));
    if (fork() == 0) {
        log.reset();
        _exit(0);
    }
    (void)write(log.get(), "parent\n", 7U);
}
