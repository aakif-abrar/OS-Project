#include "reporting.h"

void reporting_generate(SharedData *sd, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        perror("report file");
        return;
    }

    pthread_mutex_lock(&sd->resource_mutex);

    fprintf(fp, "========================================\n");
    fprintf(fp, "  SMART CLASSROOM RESOURCE MANAGER\n");
    fprintf(fp, "  USAGE REPORT\n");
    fprintf(fp, "========================================\n\n");

    time_t now = time(NULL);
    fprintf(fp, "Generated: %s\n\n", ctime(&now));

    fprintf(fp, "Total Resources: %d\n", sd->total_resources);
    fprintf(fp, "Total Bookings Made: %d\n", sd->total_bookings);
    fprintf(fp, "Total Conflicts Detected: %d\n\n", sd->total_conflicts);

    int booked_count = 0;
    for (int i = 0; i < sd->total_resources; i++) {
        if (sd->resources[i].status == STATUS_BOOKED) booked_count++;
    }
    fprintf(fp, "Currently Booked: %d / %d\n", booked_count, sd->total_resources);
    fprintf(fp, "Currently Available: %d / %d\n\n",
            sd->total_resources - booked_count, sd->total_resources);

    fprintf(fp, "--- Resource Details ---\n");
    for (int i = 0; i < sd->total_resources; i++) {
        Resource *r = &sd->resources[i];
        fprintf(fp, "  [%2d] %-40s | %-20s | %s",
                r->id, r->name, r->location,
                r->status == STATUS_AVAILABLE ? "AVAILABLE" : "BOOKED");
        if (r->status == STATUS_BOOKED) {
            fprintf(fp, " by %s", r->booked_by);
        }
        fprintf(fp, "\n");
    }

    fprintf(fp, "\n========================================\n");
    pthread_mutex_unlock(&sd->resource_mutex);
    fclose(fp);
}

void reporting_get_summary(SharedData *sd, char *buffer, size_t bufsize) {
    pthread_mutex_lock(&sd->resource_mutex);
    int booked = 0;
    for (int i = 0; i < sd->total_resources; i++) {
        if (sd->resources[i].status == STATUS_BOOKED) booked++;
    }
    snprintf(buffer, bufsize,
             "Resources: %d total | %d booked | %d available | %d total bookings | %d conflicts",
             sd->total_resources, booked, sd->total_resources - booked,
             sd->total_bookings, sd->total_conflicts);
    pthread_mutex_unlock(&sd->resource_mutex);
}