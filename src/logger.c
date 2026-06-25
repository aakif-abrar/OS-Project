#include "logger.h"

FILE* logger_init(const char *filename) {
    FILE *fp = fopen(filename, "a");
    if (!fp) {
        perror("fopen log file");
        return NULL;
    }
    /* Write header */
    time_t now = time(NULL);
    fprintf(fp, "\n=== Session started: %s", ctime(&now));
    fflush(fp);
    return fp;
}

void logger_write(FILE *fp, SharedData *sd, const char *message) {
    if (!fp || !sd) return;

    time_t now = time(NULL);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    /* Write to file */
    pthread_mutex_lock(&sd->log_buffer.log_mutex);
    fprintf(fp, "[%s] %s\n", timestamp, message);
    fflush(fp);
    pthread_mutex_unlock(&sd->log_buffer.log_mutex);

    /* Also add to in-memory log buffer */
    log_buffer_add(&sd->log_buffer, message);
}

void logger_close(FILE *fp) {
    if (fp) {
        time_t now = time(NULL);
        fprintf(fp, "=== Session ended: %s", ctime(&now));
        fclose(fp);
    }
}

void log_buffer_add(LogBuffer *lb, const char *line) {
    if (lb->count < MAX_LOG_ENTRIES) {
        lb->entries[(lb->start + lb->count) % MAX_LOG_ENTRIES].timestamp = time(NULL);
        strncpy(lb->entries[(lb->start + lb->count) % MAX_LOG_ENTRIES].line,
                line, MAX_LOG_LINE_LEN - 1);
        lb->count++;
    } else {
        /* Overwrite oldest */
        lb->entries[lb->start].timestamp = time(NULL);
        strncpy(lb->entries[lb->start].line, line, MAX_LOG_LINE_LEN - 1);
        lb->start = (lb->start + 1) % MAX_LOG_ENTRIES;
    }
}

void log_buffer_get_recent(LogBuffer *lb, char output[][MAX_LOG_LINE_LEN],
                           int max, int *out_count) {
    *out_count = 0;
    int n = (lb->count < max) ? lb->count : max;
    for (int i = 0; i < n; i++) {
        int idx = (lb->start + lb->count - n + i) % MAX_LOG_ENTRIES;
        strncpy(output[i], lb->entries[idx].line, MAX_LOG_LINE_LEN - 1);
    }
    *out_count = n;
}