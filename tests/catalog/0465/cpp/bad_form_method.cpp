#include <pthread.h>
#include <unistd.h>

class MethodReader {
public:
    MethodReader() { (void)pthread_mutex_init(&lock_, nullptr); }
    ~MethodReader() { (void)pthread_mutex_destroy(&lock_); }

    ssize_t fill(int handle)
    {
        (void)pthread_mutex_lock(&lock_);
        ssize_t received = read(handle, buffer_, sizeof buffer_);
        (void)pthread_mutex_unlock(&lock_);
        return received;
    }

private:
    pthread_mutex_t lock_;
    char buffer_[128];
};

ssize_t method_fill(MethodReader &reader, int handle)
{
    return reader.fill(handle);
}
