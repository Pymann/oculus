#include <pthread.h>
#include <unistd.h>

class MethodCounter {
public:
    MethodCounter() { (void)pthread_mutex_init(&lock_, nullptr); }
    ~MethodCounter() { (void)pthread_mutex_destroy(&lock_); }

    ssize_t publish(int handle)
    {
        (void)pthread_mutex_lock(&lock_);
        long copy = value_;
        (void)pthread_mutex_unlock(&lock_);
        return ::write(handle, &copy, sizeof copy);
    }

private:
    pthread_mutex_t lock_;
    long value_ = 0;
};

ssize_t method_publish(MethodCounter &counter, int handle)
{
    return counter.publish(handle);
}
