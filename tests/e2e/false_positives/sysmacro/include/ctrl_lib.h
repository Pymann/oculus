/* A library header reached through -isystem: its macro casts away const. */
#ifndef CTRL_LIB_H
#define CTRL_LIB_H
int ctrl_set(void *handle, int command, void *value);
#define CTRL_SET_NAME(handle, name) ctrl_set((handle), 1, (void *)(name))
#endif
