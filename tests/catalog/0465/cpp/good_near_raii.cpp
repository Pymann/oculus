#include <pthread.h>
#include <unistd.h>

namespace {
class RaiiGuard {
public:
    explicit RaiiGuard(pthread_mutex_t &mutex) : mutex_(mutex) { (void)pthread_mutex_lock(&mutex_); }
    ~RaiiGuard() { (void)pthread_mutex_unlock(&mutex_); }
    RaiiGuard(const RaiiGuard &) = delete;
    RaiiGuard &operator=(const RaiiGuard &) = delete;
private:
    pthread_mutex_t &mutex_;
};

pthread_mutex_t raii_lock = PTHREAD_MUTEX_INITIALIZER;
int raii_value;
}

int raii_sync(int handle)
{
    {
        RaiiGuard guard(raii_lock);
        ++raii_value;
    }
    return ::fsync(handle);   /* the guard is gone */
}
