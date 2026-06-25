#ifndef CONFLICT_RESOLVER_H
#define CONFLICT_RESOLVER_H
#include "common.h"

sem_t* conflict_resolver_init(void);
void   conflict_resolver_destroy(sem_t *sem);
int    conflict_resolver_try_book(SharedData *sd, sem_t *sem,
                                  int resource_id, const char *user_name,
                                  char *out_message);
int    conflict_resolver_release(SharedData *sd, sem_t *sem,
                                 int resource_id, const char *user_name,
                                 char *out_message);
#endif