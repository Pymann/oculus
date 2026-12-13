struct Session {
    int id;
};

class Registry {
public:
    int close(Session *session)
    {
        delete session;
        last_closed_ = session->id;
        return last_closed_;
    }

private:
    int last_closed_ = 0;
};

int method_close(Registry &registry, Session *session)
{
    return registry.close(session);
}
