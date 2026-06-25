#ifndef LOGGER_H
#define LOGGER_H
#include "common.h"

FILE* logger_init(const char *filename);
void  logger_write(FILE *fp, SharedData *sd, const char *message);
void  logger_close(FILE *fp);
void  log_buffer_add(LogBuffer *lb, const char *line);
void  log_buffer_get_recent(LogBuffer *lb, char output[][MAX_LOG_LINE_LEN],
                            int max, int *out_count);
#endif