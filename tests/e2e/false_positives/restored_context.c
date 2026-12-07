/* OC-0135: a context pointer set to a local and set back before the local
 * ends does not outlive it; one left behind on an early return does. */
struct context {
    int depth;
};

static struct context *current_context = 0;

static void work(void) {
    if (current_context != 0) {
        current_context->depth += 1;
    }
}

void run_nested(void) {
    struct context local_context = {0};
    struct context *previous = current_context;
    current_context = &local_context;
    work();
    current_context = previous;
}

void run_leaky(int stop) {
    struct context local_context = {0};
    struct context *previous = current_context;
    current_context = &local_context;
    if (stop != 0) {
        return;
    }
    work();
    current_context = previous;
}
