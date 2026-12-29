#ifndef SCYLLA_BOOT_POLICY_H
#define SCYLLA_BOOT_POLICY_H
#include "boot_manager.h"
enum scylla_boot_action { SCYLLA_STOP, SCYLLA_USB_RECOVERY, SCYLLA_APPLICATION };
typedef struct {
    bool electrical_checks_passed;
    bool physical_isolation_confirmed;
    bool clean_reset;
    bool usb_identity_valid;
    bool recovery_requested;
    bool application_valid;
    bool application_authorized;
} scylla_boot_conditions;
enum scylla_boot_action scylla_boot_decide(const scylla_boot_conditions *c);
#endif
