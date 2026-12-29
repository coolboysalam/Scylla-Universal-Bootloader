#ifndef SCYLLA_RECOVERY_RUNTIME_H
#define SCYLLA_RECOVERY_RUNTIME_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    bool recovery_requested;
    bool clean_reset_confirmed;
    bool bench_power_isolated;
    bool usb_identity_authorized;
    bool electrical_checks_passed;
    bool application_authorized;
} scylla_recovery_policy;
bool scylla_recovery_start(const scylla_recovery_policy *,const uint8_t record[32]);
void scylla_recovery_poll(void);
#endif
