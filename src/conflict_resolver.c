#include "conflict_resolver.h"

/* Create named semaphore for limiting concurrent bookings (max 10) */
sem_t* conflict_resolver_init(void) {
    sem_t *sem = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0666, 10);
    if (sem == SEM_FAILED) {
        /* If already exists, unlink and retry */
        sem_unlink(SEM_NAME);
        sem = sem_open(SEM_NAME, O_CREAT | O_EXCL, 0666, 10);
        if (sem == SEM_FAILED) {
            perror("sem_open");
            return NULL;
        }
    }
    return sem;
}

void conflict_resolver_destroy(sem_t *sem) {
    if (sem) {
        sem_close(sem);
        sem_unlink(SEM_NAME);
    }
}

/*
 * Try to book a resource.
 * Flow:
 *   1. sem_wait() – acquire a slot in the global booking pool
 *   2. mutex_lock() – enter critical section
 *   3. Check resource availability
 *   4. If available, mark as booked
 *   5. mutex_unlock()
 *   6. If not available, sem_post() to release the slot
 */
int conflict_resolver_try_book(SharedData *sd, sem_t *sem,
                               int resource_id, const char *user_name,
                               char *out_message) {
    if (resource_id < 0 || resource_id >= sd->total_resources) {
        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "Invalid resource ID: %d", resource_id);
        return -1;
    }

    /* Wait for semaphore (blocks if >=10 concurrent bookings) */
    sem_wait(sem);

    /* Enter critical section */
    pthread_mutex_lock(&sd->resource_mutex);

    Resource *r = &sd->resources[resource_id];

    if (r->status == STATUS_AVAILABLE) {
        /* Book it */
        r->status = STATUS_BOOKED;
        strncpy(r->booked_by, user_name, MAX_USERNAME_LEN - 1);
        r->booking_time = time(NULL);
        sd->total_bookings++;

        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "BOOKED: '%s' by user '%s' at %s",
                 r->name, user_name, r->location);
    } else {
        /* Conflict detected */
        sd->total_conflicts++;
        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "CONFLICT: '%s' is already booked by '%s'",
                 r->name, r->booked_by);

        pthread_mutex_unlock(&sd->resource_mutex);
        sem_post(sem);  /* Release slot since booking failed */
        return 1;       /* 1 = conflict */
    }

    pthread_mutex_unlock(&sd->resource_mutex);
    return 0;  /* 0 = success */
}

/*
 * Release a resource.
 */
int conflict_resolver_release(SharedData *sd, sem_t *sem,
                              int resource_id, const char *user_name,
                              char *out_message) {
    if (resource_id < 0 || resource_id >= sd->total_resources) {
        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "Invalid resource ID: %d", resource_id);
        return -1;
    }

    pthread_mutex_lock(&sd->resource_mutex);

    Resource *r = &sd->resources[resource_id];

    if (r->status == STATUS_BOOKED) {
        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "RELEASED: '%s' (was booked by '%s') released by '%s'",
                 r->name, r->booked_by, user_name);
        r->status = STATUS_AVAILABLE;
        memset(r->booked_by, 0, MAX_USERNAME_LEN);
        r->booking_time = 0;

        pthread_mutex_unlock(&sd->resource_mutex);
        sem_post(sem);  /* Free up a slot */
        return 0;
    } else {
        snprintf(out_message, MAX_LOG_LINE_LEN,
                 "INFO: '%s' is already available (no booking to release)",
                 r->name);
        pthread_mutex_unlock(&sd->resource_mutex);
        return 2;  /* 2 = already free */
    }
}