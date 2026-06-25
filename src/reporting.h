#ifndef REPORTING_H
#define REPORTING_H
#include "common.h"

void reporting_generate(SharedData *sd, const char *filename);
void reporting_get_summary(SharedData *sd, char *buffer, size_t bufsize);
#endif