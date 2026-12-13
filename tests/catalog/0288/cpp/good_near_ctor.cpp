static int created = 0;

struct Session {
    explicit Session(int user) : user(user) { ++created; }   // not a copy or move constructor
    Session(const Session &other) = default;
    int user;
};
