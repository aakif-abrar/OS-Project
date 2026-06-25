#include "signal_handler.h"

volatile sig_atomic_t g_alert_flag = 0;

static void sigusr1_handler(int sig) {
    (void)sig;
    g_alert_flag = 1;
}

void signal_handler_init(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigusr1_handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGUSR1, &sa, NULL);
}

/* Send SIGUSR1 to self to trigger alert in UI */
void signal_send_alert(void) {
    kill(getpid(), SIGUSR1);
}