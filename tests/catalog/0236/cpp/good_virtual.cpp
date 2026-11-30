class Listener {
public:
    virtual ~Listener() = default;
    virtual void on_event(int code) { static_cast<void>(code); }
};
