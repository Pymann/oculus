typedef struct link {
    int depth;
    struct link *next;
} link_t;

int alias_depth(link_t *node)
{
    return node->depth;
}
