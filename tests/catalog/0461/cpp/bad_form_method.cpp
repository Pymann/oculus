#include <fcntl.h>
#include <unistd.h>

class Journal {
public:
    explicit Journal(const char *path) : handle_(open(path, O_WRONLY | O_APPEND)) {}
    ~Journal() { (void)close(handle_); }
    Journal(const Journal &) = delete;
    Journal &operator=(const Journal &) = delete;
    void run_worker()
    {
        if (fork() == 0) {
            (void)write(handle_, "worker\n", 7U);
            _exit(0);
        }
        (void)write(handle_, "main\n", 5U);
    }
private:
    int handle_;
};

void method_run(const char *path)
{
    Journal journal(path);
    journal.run_worker();
}
