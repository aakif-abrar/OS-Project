#ifndef SIGNAL_HANDLER_H
#define SIGNAL_HANDLER_H
#include "common.h"

extern volatile sig_atomic_t g_alert_flag;

void signal_handler_init(void);
void signal_send_alert(void);
#endif