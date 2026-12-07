/* OC-0236: a void function whose only effect is an atomic write in a callee
 * (a library's atomic macros expand to __atomic_exchange_n) has an effect. */
struct node {
    int state;
};

static int node_set_state(struct node *target, int state) {
    if (target == 0) {
        return -1;
    }
    (void)__atomic_exchange_n(&target->state, state, __ATOMIC_SEQ_CST);
    return 0;
}

void node_stop(struct node *target) {
    if (target == 0) {
        return;
    }
    (void)node_set_state(target, 0);
}
