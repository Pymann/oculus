#include <stdexcept>
#include <unistd.h>

class Unprivileged {
public:
    explicit Unprivileged(uid_t user)
    {
        if (setuid(user) != 0) {
            throw std::runtime_error("cannot drop privileges");
        }
    }
};

void raii_run(uid_t user)
{
    Unprivileged scope(user);
    static_cast<void>(scope);
}
