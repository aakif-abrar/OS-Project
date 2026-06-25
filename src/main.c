/*
 * Smart Classroom Resource Manager
 * =================================
 * Group Members:
 *   Muhammad Ali Raza – 24K-0794
 *   Aakif Abrar       – 24K-0889
 *   Sarim Hussain     – 24K-0861
 * Section: BCS-4D
 *
 * OS Concepts Demonstrated:
 *   - Threads (pthread)
 *   - Mutexes & Semaphores (POSIX)
 *   - Shared Memory (shm_open/mmap)
 *   - Signals (SIGUSR1)
 *   - File I/O (logging & reporting)
 */

#include "common.h"
#include "shared_data.h"
#include "resource_manager.h"
#include "ui.h"
#include "signal_handler.h"
#include "reporting.h"

int main(void) {
    printf("========================================\n");
    printf(" Smart Classroom Resource Manager\n");
    printf(" BCS-4D | 24K-0794, 24K-0889, 24K-0861\n");
    printf("========================================\n\n");

    /* Create data directory */
    system("mkdir -p data");

    /* Initialize signal handlers */
    signal_handler_init();
    printf("[Main] Signal handlers registered.\n");

    /* Create shared memory */
    SharedData *sd = shared_data_create();
    if (!sd) {
        fprintf(stderr, "[Main] Failed to create shared memory. Exiting.\n");
        return 1;
    }
    printf("[Main] Shared memory created at %p (%zu bytes)\n",
           (void*)sd, (size_t)SHM_SIZE);

    /* Create threads */
    pthread_t rm_thread, ui_thread_id;

    if (pthread_create(&rm_thread, NULL, resource_manager_thread, sd) != 0) {
        perror("pthread_create resource_manager");
        shared_data_destroy(sd);
        return 1;
    }
    printf("[Main] Resource Manager thread created.\n");

    if (pthread_create(&ui_thread_id, NULL, ui_thread, sd) != 0) {
        perror("pthread_create ui");
        sd->running = 0;
        pthread_join(rm_thread, NULL);
        shared_data_destroy(sd);
        return 1;
    }
    printf("[Main] UI thread created.\n");

    /* Wait for threads to finish */
    pthread_join(ui_thread_id, NULL);
    pthread_join(rm_thread, NULL);

    printf("[Main] All threads terminated.\n");

    /* Cleanup */
    shared_data_destroy(sd);
    printf("[Main] Shared memory cleaned up.\n");
    printf("[Main] Program exited successfully.\n");

    return 0;
}