#include <unistd.h>

class Daemon {
public:
    explicit Daemon(uid_t user) : user_(user) {}
    void start()
    {
        static_cast<void>(setuid(user_));
        running_ = true;
    }

private:
    uid_t user_;
    bool running_ = false;
};
