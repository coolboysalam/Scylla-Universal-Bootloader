#include "boot_policy.h"
enum scylla_boot_action scylla_boot_decide(const scylla_boot_conditions *c){
    if(!c || !c->electrical_checks_passed || !c->physical_isolation_confirmed || !c->clean_reset)return SCYLLA_STOP;
    if(!c->recovery_requested && c->application_valid && c->application_authorized)return SCYLLA_APPLICATION;
    return c->usb_identity_valid?SCYLLA_USB_RECOVERY:SCYLLA_STOP;
}
