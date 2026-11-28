#define PORT1_MAX_RETRIES 3
#define PORT2_MAX_RETRIES 4

static int retries(int port)
{
    return (port == 1) ? PORT1_MAX_RETRIES : PORT2_MAX_RETRIES;
}
