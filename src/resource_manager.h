#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H
#include "common.h"

void init_resources(SharedData *sd);
void* resource_manager_thread(void *arg);
#endif