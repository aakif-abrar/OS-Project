#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

#define MAX_RESOURCES      18
#define MAX_USERS          50
#define MAX_USERNAME_LEN   32
#define MAX_LOCNAME_LEN    32
#define MAX_RESNAME_LEN    48
#define MAX_LOG_ENTRIES    200
#define MAX_LOG_LINE_LEN   128
#define REQUEST_QUEUE_SIZE 64

#define SHM_NAME           "/scrm_shm"
#define SEM_NAME           "/scrm_sem"
#define SHM_SIZE           sizeof(SharedData)

/* Resource types */
typedef enum {
    TYPE_PROJECTOR,
    TYPE_PC_SET,
    TYPE_LAB_EQUIPMENT,
    TYPE_ATTENDANCE,
    TYPE_AUDIO
} ResourceType;

/* Location types */
typedef enum {
    LOC_CLASSROOM,
    LOC_LABORATORY,
    LOC_SEMINAR_HALL
} LocationType;

/* Resource status */
typedef enum {
    STATUS_AVAILABLE = 0,
    STATUS_BOOKED    = 1
} ResourceStatus;

/* Request types */
typedef enum {
    REQ_BOOK    = 0,
    REQ_RELEASE = 1,
    REQ_REPORT  = 2
} RequestType;

/* Individual resource */
typedef struct {
    int            id;
    char           name[MAX_RESNAME_LEN];
    char           location[MAX_LOCNAME_LEN];
    ResourceType   type;
    LocationType   loc_type;
    ResourceStatus status;
    char           booked_by[MAX_USERNAME_LEN];
    time_t         booking_time;
} Resource;

/* A user request */
typedef struct {
    RequestType type;
    int         resource_id;
    char        user_name[MAX_USERNAME_LEN];
    int         status;   /* 0=pending, 1=approved, 2=denied */
    char        message[MAX_LOG_LINE_LEN];
} Request;

/* Request queue (circular buffer) */
typedef struct {
    Request buffer[REQUEST_QUEUE_SIZE];
    int     front;
    int     rear;
    int     count;
    pthread_mutex_t mutex;
    pthread_cond_t  not_empty;
    pthread_cond_t  not_full;
} RequestQueue;

/* Log entry */
typedef struct {
    time_t timestamp;
    char   line[MAX_LOG_LINE_LEN];
} LogEntry;

/* Log buffer */
typedef struct {
    LogEntry entries[MAX_LOG_ENTRIES];
    int      count;
    int      start;
    pthread_mutex_t log_mutex;
} LogBuffer;

/* Shared data – stored in shared memory */
typedef struct {
    Resource      resources[MAX_RESOURCES];
    int           total_resources;
    RequestQueue  request_queue;
    LogBuffer     log_buffer;
    pthread_mutex_t resource_mutex;
    int           alert_active;
    int           total_bookings;
    int           total_conflicts;
    int           running;
} SharedData;

/* Global pointer to shared data (set after mmap) */
extern SharedData *g_shared;

/* Function declarations */
void init_resources(SharedData *sd);
void request_queue_init(RequestQueue *q);
int  request_queue_push(RequestQueue *q, Request *req);
int  request_queue_pop(RequestQueue *q, Request *req);
void log_buffer_init(LogBuffer *lb);
void log_buffer_add(LogBuffer *lb, const char *line);
void log_buffer_get_recent(LogBuffer *lb, char output[][MAX_LOG_LINE_LEN], int max, int *out_count);

#endif