#ifndef SCYLLA_PRODUCTION_ENTRY_H
#define SCYLLA_PRODUCTION_ENTRY_H
#include "recovery_runtime.h"
#include "update_manager.h"
/* Board-specific implementation must establish these conditions.
 * Default provider denies all. Never infer authorization from a USB command. */
bool scylla_production_board_policy(scylla_recovery_policy *policy,
    const scylla_update_ops **ops,bool (**authorize)(void));
#endif
