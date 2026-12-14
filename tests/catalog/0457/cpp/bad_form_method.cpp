#include <cstdio>
#include <cstdlib>

class Session {
public:
    int publish() const
    {
        char entry[48];
        (void)std::snprintf(entry, sizeof entry, "SESSION_ID=%d", id_);
        return putenv(entry);
    }

private:
    int id_ = 42;
};
