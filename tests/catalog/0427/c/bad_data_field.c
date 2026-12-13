struct field_config {
    int verbose;
    int depth;
};

static const struct field_config field_defaults = {0, 4};

void field_enable_verbose(void)
{
    struct field_config *writable = (struct field_config *)&field_defaults;
    writable->verbose = 1;
}
