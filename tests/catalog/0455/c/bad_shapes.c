struct account {
    const char *user;
    const char *password;
};

void connect_service(const char *host, const char *api_token);

static const struct account admin = { "admin", "letmein" };
static const char *private_key = "-----BEGIN PRIVATE KEY-----\nMIIBVQ";

void start(void)
{
    connect_service("localhost", "tk-1f2e3d");
}
