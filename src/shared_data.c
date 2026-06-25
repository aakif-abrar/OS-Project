#include "shared_data.h"

SharedData *g_shared = NULL;

SharedData* shared_data_create(void) {
    int fd;
    SharedData *sd;

    /* Create shared memory object */
    fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (fd == -1) {
        perror("shm_open");
        return NULL;
    }

    /* Set size */
    if (ftruncate(fd, SHM_SIZE) == -1) {
        perror("ftruncate");
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }

    /* Map into process address space */
    sd = (SharedData*) mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE,
                            MAP_SHARED, fd, 0);
    if (sd == MAP_FAILED) {
        perror("mmap");
        close(fd);
        shm_unlink(SHM_NAME);
        return NULL;
    }
    close(fd);

    /* Zero-initialize */
    memset(sd, 0, SHM_SIZE);

    /* Initialize mutex with process-shared attribute */
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&sd->resource_mutex, &attr);
    pthread_mutexattr_destroy(&attr);

    /* Initialize request queue mutex & cond vars */
    pthread_mutex_init(&sd->request_queue.mutex, NULL);
    pthread_cond_init(&sd->request_queue.not_empty, NULL);
    pthread_cond_init(&sd->request_queue.not_full, NULL);

    /* Initialize log buffer mutex */
    pthread_mutex_init(&sd->log_buffer.log_mutex, NULL);

    /* Initialize resources */
    init_resources(sd);

    sd->running = 1;
    sd->total_bookings = 0;
    sd->total_conflicts = 0;
    sd->alert_active = 0;

    g_shared = sd;
    return sd;
}

void shared_data_destroy(SharedData *sd) {
    if (!sd) return;
    sd->running = 0;
    pthread_mutex_destroy(&sd->resource_mutex);
    pthread_mutex_destroy(&sd->request_queue.mutex);
    pthread_cond_destroy(&sd->request_queue.not_empty);
    pthread_cond_destroy(&sd->request_queue.not_full);
    pthread_mutex_destroy(&sd->log_buffer.log_mutex);
    munmap(sd, SHM_SIZE);
    shm_unlink(SHM_NAME);
    g_shared = NULL;
}