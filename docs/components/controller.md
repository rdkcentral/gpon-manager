# GPON Controller

## Overview

The GPON Controller (`gponmgr_controller.c`) is the runtime orchestration entry point for GPON Manager's active behaviour. It is called once during initialisation (via `GponMgr_InternalControlInit()`) and performs two responsibilities: subscribing to HAL hardware events for all relevant ONT objects, and dispatching the initial HAL configuration.

The controller acts as the bridge between the DML initialisation sequence and the hardware layer. It does not run a loop; it drives the one-time setup actions that put the system into a live, event-driven operating mode.

---

## Architecture

```mermaid
graph LR
    INTERNAL["gponmgr_dml_internal.c<br/>GponMgr_InternalControlInit()"]
    CTRL["gponmgr_controller.c<br/>GponMgr_Controller_Init()"]
    SUB["GponMgr_subscribe_hal_events()"]
    CFG["GponMgr_send_hal_configuration()"]
    HAL["gponmgr_dml_hal.c<br/>GponHal_Event_Subscribe()<br/>GponHal_send_config()"]
    CB["HAL event callbacks<br/>(eventcb_*)"]
    LSM["Link SM<br/>(started by VEIP callbacks)"]

    INTERNAL --> CTRL
    CTRL --> SUB
    CTRL --> CFG
    SUB --> HAL
    CFG --> HAL
    HAL -.->|"events"| CB
    CB -.->|"start if not running"| LSM
```

---

## Key Components

### Files

| Type | Path |
|------|------|
| Source | `source/GponManager/gponmgr_controller.c` |
| Header | `source/GponManager/gponmgr_controller.h` |

---

## Core Functions

### `GponMgr_Controller_Init()`

#### Purpose

Top-level initialisation function for the GPON Controller. Calls `GponMgr_subscribe_hal_events()` and `GponMgr_send_hal_configuration()` in sequence.

#### Inputs

None.

#### Outputs

Returns `ANSC_STATUS_SUCCESS` if both sub-functions succeed; returns the failure status of the first failing sub-function.

#### Processing

1. Calls `GponMgr_subscribe_hal_events()`. On failure, logs the error and returns it without sending the configuration.
2. Calls `GponMgr_send_hal_configuration()`, which calls `GponHal_send_config()`.
3. Returns the result of step 2.

---

### `GponMgr_subscribe_hal_events()`

#### Purpose

Subscribes to HAL on-change events for each PhysicalMedia instance (Status and Alarm), for VEIP indices 1 to `GPON_DATA_MAX_VEIP` (AdministrativeState and OperationalState), and for the PLOAM registration state.

#### Processing

1. Takes the data store lock (`GponMgrDml_GetData_locked()`) and holds it for the whole subscription pass.
2. For each PhysicalMedia instance, subscribes `eventcb_PhysicalMediaStatus` and `eventcb_PhysicalMediaAlarmsAll`.
3. For each VEIP index, subscribes `eventcb_VeipAdministrativeState` and `eventcb_VeipOperationalState`. This step is skipped if step 2 failed.
4. Subscribes `eventcb_PloamRegistrationState`. This step is skipped if an earlier step failed.
5. Releases the lock and returns the status of the last attempted subscription.

Each subscription uses `JSON_SUBSCRIBE_ON_CHANGE`. The first failure stops the pass, and the failure is logged.

---

### `GponMgr_send_hal_configuration()`

#### Purpose

Sends the initial configuration (PM power thresholds and VEIP ingress settings) to the HAL server.

#### Processing

Calls `GponHal_send_config()` and returns its result.

---

## Processing Flow

```mermaid
flowchart TD
    START["GponMgr_Controller_Init()"]
    SUB["GponMgr_subscribe_hal_events()<br/>(PM, VEIP, PLOAM subscriptions under lock)"]
    CHECK{"Subscriptions OK?"}
    CFG["GponMgr_send_hal_configuration()<br/>GponHal_send_config()"]
    DONE["Return ANSC_STATUS_SUCCESS"]
    ERR["Return failure status<br/>(config not sent)"]

    START --> SUB
    SUB --> CHECK
    CHECK -->|"Yes"| CFG
    CHECK -->|"No"| ERR
    CFG --> DONE
```

---

## Integration Points

### Dependencies

| Dependency | Purpose |
|------------|---------|
| `gponmgr_dml_data.c` | `GponMgrDml_GetData_locked()` / `GponMgrDml_GetData_release()` for thread-safe data store access |
| `gponmgr_dml_hal.c` | `GponHal_Event_Subscribe()` and `GponHal_send_config()` |

### Consumers

| Consumer | Usage |
|----------|-------|
| `gponmgr_dml_internal.c` | Calls `GponMgr_Controller_Init()` from `GponMgr_InternalControlInit()` |

---

## Error Handling

| Error | Effect |
|-------|--------|
| `GponHal_Event_Subscribe()` fails | Remaining subscriptions are skipped. The error is logged and returned. The HAL configuration is not sent. |
| `GponHal_send_config()` fails | The error is logged and returned. |

`GponMgr_InternalControlInit()` logs a controller failure but still returns success, so DML initialisation continues. The component can start without its HAL event subscriptions. There is no retry.
