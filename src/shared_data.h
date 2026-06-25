#ifndef SHARED_DATA_H
#define SHARED_DATA_H
#include "common.h"

SharedData* shared_data_create(void);
void        shared_data_destroy(SharedData *sd);
#endif