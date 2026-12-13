#include <threads.h>

mtx_t global_registry;
mtx_t global_plugins;

void global_load(void)
{
    (void)mtx_lock(&global_registry);
    (void)mtx_lock(&global_plugins);
    (void)mtx_unlock(&global_plugins);
    (void)mtx_unlock(&global_registry);
}

void global_unload(void)
{
    (void)mtx_lock(&global_plugins);
    (void)mtx_lock(&global_registry);
    (void)mtx_unlock(&global_registry);
    (void)mtx_unlock(&global_plugins);
}
