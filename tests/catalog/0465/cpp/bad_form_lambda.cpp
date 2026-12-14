#include <pthread.h>
#include <unistd.h>

static pthread_mutex_t lambda_lock = PTHREAD_MUTEX_INITIALIZER;
static int lambda_retries;

void lambda_retry(int attempts)
{
    auto backoff = [](int attempt) {
        (void)pthread_mutex_lock(&lambda_lock);
        ++lambda_retries;
        (void)sleep(static_cast<unsigned int>(attempt));
        (void)pthread_mutex_unlock(&lambda_lock);
    };
    for (int attempt = 1; attempt <= attempts; ++attempt) {
        backoff(attempt);
    }
}
