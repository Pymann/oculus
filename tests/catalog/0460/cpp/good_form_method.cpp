#include <system_error>
#include <cerrno>
#include <unistd.h>

class Service {
public:
    void drop(uid_t user, gid_t group)
    {
        if (setgid(group) != 0 || setuid(user) != 0) {
            throw std::system_error(errno, std::generic_category(), "drop");
        }
        dropped_ = true;
    }

private:
    bool dropped_ = false;
};
