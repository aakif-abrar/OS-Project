#include "resource_manager.h"
#include "conflict_resolver.h"
#include "logger.h"
#include "signal_handler.h"

/* Initialize all 18 resources */
void init_resources(SharedData *sd) {
    sd->total_resources = 0;
    int id = 0;

    /* Helper macro */
    #define ADD_RESOURCE(_name, _loc, _type, _loctype) \
        do { \
            Resource *r = &sd->resources[id]; \
            r->id = id; \
            strncpy(r->name, _name, MAX_RESNAME_LEN - 1); \
            strncpy(r->location, _loc, MAX_LOCNAME_LEN - 1); \
            r->type = _type; \
            r->loc_type = _loctype; \
            r->status = STATUS_AVAILABLE; \
            memset(r->booked_by, 0, MAX_USERNAME_LEN); \
            r->booking_time = 0; \
            id++; \
        } while(0)

    /* Classrooms */
    ADD_RESOURCE("Projector_CR101",    "Classroom-101", TYPE_PROJECTOR,    LOC_CLASSROOM);
    ADD_RESOURCE("PC_Set_CR101",       "Classroom-101", TYPE_PC_SET,       LOC_CLASSROOM);
    ADD_RESOURCE("Attendance_CR101",   "Classroom-101", TYPE_ATTENDANCE,   LOC_CLASSROOM);

    ADD_RESOURCE("Projector_CR102",    "Classroom-102", TYPE_PROJECTOR,    LOC_CLASSROOM);
    ADD_RESOURCE("PC_Set_CR102",       "Classroom-102", TYPE_PC_SET,       LOC_CLASSROOM);
    ADD_RESOURCE("Attendance_CR102",   "Classroom-102", TYPE_ATTENDANCE,   LOC_CLASSROOM);

    ADD_RESOURCE("Projector_CR103",    "Classroom-103", TYPE_PROJECTOR,    LOC_CLASSROOM);
    ADD_RESOURCE("PC_Set_CR103",       "Classroom-103", TYPE_PC_SET,       LOC_CLASSROOM);
    ADD_RESOURCE("Attendance_CR103",   "Classroom-103", TYPE_ATTENDANCE,   LOC_CLASSROOM);

    /* Laboratories */
    ADD_RESOURCE("Projector_LAB-A",    "Laboratory-A",  TYPE_PROJECTOR,    LOC_LABORATORY);
    ADD_RESOURCE("PC_Set_LAB-A",       "Laboratory-A",  TYPE_PC_SET,       LOC_LABORATORY);
    ADD_RESOURCE("LabEquip_LAB-A",     "Laboratory-A",  TYPE_LAB_EQUIPMENT,LOC_LABORATORY);

    ADD_RESOURCE("Projector_LAB-B",    "Laboratory-B",  TYPE_PROJECTOR,    LOC_LABORATORY);
    ADD_RESOURCE("PC_Set_LAB-B",       "Laboratory-B",  TYPE_PC_SET,       LOC_LABORATORY);
    ADD_RESOURCE("LabEquip_LAB-B",     "Laboratory-B",  TYPE_LAB_EQUIPMENT,LOC_LABORATORY);

    /* Seminar Hall */
    ADD_RESOURCE("Projector_SH001",    "SeminarHall-1", TYPE_PROJECTOR,    LOC_SEMINAR_HALL);
    ADD_RESOURCE("PC_Set_SH001",       "SeminarHall-1", TYPE_PC_SET,       LOC_SEMINAR_HALL);
    ADD_RESOURCE("Audio_Sys_SH001",    "SeminarHall-1", TYPE_AUDIO,        LOC_SEMINAR_HALL);

    sd->total_resources = id;
    #undef ADD_RESOURCE
}

/* Resource manager thread function */
void* resource_manager_thread(void *arg) {
    SharedData *sd   = (SharedData*) arg;
    sem_t      *sem  = conflict_resolver_init();
    FILE       *logfp = logger_init("data/resource_log.txt");

    if (!sem || !logfp) {
        fprintf(stderr, "Resource manager: init failed\n");
        return NULL;
    }

    printf("[Resource Manager] Started. Monitoring %d resources.\n",
           sd->total_resources);

    while (sd->running) {
        Request req;

        /* Wait for a request in the queue */
        pthread_mutex_lock(&sd->request_queue.mutex);
        while (sd->request_queue.count == 0 && sd->running) {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_sec += 1;  /* 1-second timeout */
            int rc = pthread_cond_timedwait(&sd->request_queue.not_empty,
                                            &sd->request_queue.mutex, &ts);
            if (rc == ETIMEDOUT && !sd->running) {
                pthread_mutex_unlock(&sd->request_queue.mutex);
                goto cleanup;
            }
            if (!sd->running) {
                pthread_mutex_unlock(&sd->request_queue.mutex);
                goto cleanup;
            }
        }
        if (!sd->running) {
            pthread_mutex_unlock(&sd->request_queue.mutex);
            break;
        }

        /* Pop request */
        request_queue_pop(&sd->request_queue, &req);
        pthread_cond_signal(&sd->request_queue.not_full);
        pthread_mutex_unlock(&sd->request_queue.mutex);

        /* Process request */
        char msg[MAX_LOG_LINE_LEN];
        int result = 0;

        switch (req.type) {
            case REQ_BOOK:
                result = conflict_resolver_try_book(sd, sem,
                                                     req.resource_id,
                                                     req.user_name, msg);
                if (result == 1) {
                    /* Conflict – send SIGUSR1 alert */
                    signal_send_alert();
                }
                break;

            case REQ_RELEASE:
                result = conflict_resolver_release(sd, sem,
                                                    req.resource_id,
                                                    req.user_name, msg);
                break;

            case REQ_REPORT:
                reporting_generate(sd, "data/report.txt");
                snprintf(msg, MAX_LOG_LINE_LEN,
                         "REPORT: Generated usage report to data/report.txt");
                result = 0;
                break;

            default:
                snprintf(msg, MAX_LOG_LINE_LEN, "Unknown request type");
                result = -1;
                break;
        }

        /* Log the outcome */
        logger_write(logfp, sd, msg);
        printf("[Resource Manager] %s (result=%d)\n", msg, result);
    }

cleanup:
    logger_close(logfp);
    conflict_resolver_destroy(sem);
    printf("[Resource Manager] Shutting down.\n");
    return NULL;
}

/* Request queue implementation */
void request_queue_init(RequestQueue *q) {
    memset(q, 0, sizeof(RequestQueue));
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->not_empty, NULL);
    pthread_cond_init(&q->not_full, NULL);
}

int request_queue_push(RequestQueue *q, Request *req) {
    pthread_mutex_lock(&q->mutex);
    while (q->count >= REQUEST_QUEUE_SIZE) {
        pthread_cond_wait(&q->not_full, &q->mutex);
    }
    q->buffer[q->rear] = *req;
    q->rear = (q->rear + 1) % REQUEST_QUEUE_SIZE;
    q->count++;
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->mutex);
    return 0;
}

int request_queue_pop(RequestQueue *q, Request *req) {
    *req = q->buffer[q->front];
    q->front = (q->front + 1) % REQUEST_QUEUE_SIZE;
    q->count--;
    return 0;
}