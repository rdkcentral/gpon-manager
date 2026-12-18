# Link State Machine

## Overview

The Link State Machine (Link SM) follows the link state of one VEIP and drives its upstream WAN or ETH interface. It has two states, `GSM_LINK_DOWN` and `GSM_LINK_UP`. Each VEIP has at most one Link SM (`GPON_DATA_MAX_VEIP` = 2), running in its own detached thread.

The GPON code has no separate Interface or Policy state machine. The Link SM is the only state machine in this component.

Source: `source/GponManager/gponmgr_link_state_machine.c` and `gponmgr_link_state_machine.h`.

---

## Trigger

The Link SM is not started at initialisation. HAL VEIP event callbacks start it. Each callback starts the thread only when `sm_created` is FALSE and AdministrativeState is `Unlock`:

| HAL callback | Extra condition |
|--------------|-----------------|
| `eventcb_VeipAdministrativeState` | None |
| `eventcb_VeipOperationalState` | Only under `WAN_MANAGER_UNIFICATION_ENABLED` |

The callback sets `sm_created` to TRUE when `GponMgr_Link_StateMachine_Start()` returns SUCCESS. See [hal-abstraction.md](hal-abstraction.md).

---

## Inputs

The Link SM reads the shared data store. It calls HAL only to refresh VEIP data on link-up.

| Input | Used for |
|-------|----------|
| VEIP `AdministrativeState` | Unlock / Locked check |
| VEIP `OperationalState` | `veip_Up` check |
| PhysicalMedia `Alarm.LOS` (PhysicalMedia with `RedundancyState` Active) | LOS check |

---

## States

| State | Meaning |
|-------|---------|
| `GSM_LINK_DOWN` | Initial state. The interface is not enabled. |
| `GSM_LINK_UP` | The interface is enabled and the link is up. |

---

## Transitions and Actions

The thread checks the current state every 500 ms.

| From | Condition | To | Actions |
|------|-----------|----|---------|
| DOWN | AdministrativeState is not Unlock | Thread exits | Sets `sm_running = FALSE`. No interface action. |
| DOWN | Unlock AND OperationalState is Up AND no active LOS | UP | `GponHal_get_veip()` refreshes VEIP data. Sets the lower layer to `Device.X_RDK_ONT.Veip.<n>`. WAN unified: sets `BaseInterfaceStatus` to `Up`. Standard: adds an ETH Manager interface, then enables it. |
| DOWN | Otherwise | DOWN | None. |
| UP | Not Unlock, OperationalState not Up, or active LOS | DOWN | WAN unified: sets `BaseInterfaceStatus` to `Down`. Standard: disables the ETH Manager interface. |
| UP | Otherwise | UP | None. `GSM_Operational_State_Handler()` is a no-op. |

A failed action keeps the current state, and the check runs again on the next tick. In standard mode, the UP transition needs `GponHal_get_veip()` and `Gponmgr_eth_addInterface()` to succeed. The result of `Gponmgr_eth_setEnableInterface()` is ignored.

For the WAN and ETH calls, see [eth-iface.md](eth-iface.md) and the [WAN and ETH agent contract](../architecture/component-diagram.md#with-wan-manager--eth-manager-generic-wan-agent-contract).

```mermaid
stateDiagram-v2
    [*] --> GSM_LINK_DOWN : SM thread starts

    GSM_LINK_DOWN --> GSM_LINK_UP : Unlock, Up, no LOS (link-up actions)
    GSM_LINK_UP --> GSM_LINK_DOWN : Locked, not Up, or LOS (link-down actions)
    GSM_LINK_DOWN --> [*] : Locked (thread exits)
```

---

## Functions

| Function | Role |
|----------|------|
| `GponMgr_Link_StateMachine_Start()` | Allocates the control block and creates the detached thread. Returns SUCCESS even if `pthread_create` fails (the error is only logged). |
| `GponMgr_Link_SM_Thread()` | Thread body: polls every 500 ms, locks the data store, runs the state handler, and unlocks. Exits when `sm_running` is FALSE. |
| `GponMgr_Link_SM_Cleanup()` | Clears `sm_created` for the VEIP, then frees the control block. |
| `gpon_config_veip_interface()` | Link-up actions (refresh VEIP, set lower layer, enable WAN or ETH). |
| `gpon_disable_veip_interface()` | Link-down actions (disable WAN or ETH). |
| `check_gpon_veip_interface_enabled()` | Returns TRUE when AdministrativeState is Unlock. |
| `check_gpon_veip_interface_up()` | Returns TRUE when OperationalState is `veip_Up` and no LOS is active. |
| `check_gpon_physical_media_alarm_los()` | Returns TRUE when an Active PhysicalMedia has `Alarm.LOS` ACTIVE. |

---

## Control Block

```c
typedef enum
{
    GSM_LINK_DOWN = 0,
    GSM_LINK_UP
} GPON_LINK_STATE_MACHINE_T;

typedef struct
{
    int                         veip_hal_index;         // 1-based VEIP index
    int                         veip_eth_instance;      // ETH Manager instance (standard mode)
    char                        veip_lower_layer[256];  // e.g. "Device.X_RDK_ONT.Veip.1"
    bool                        sm_running;             // Loop control flag
    GPON_LINK_STATE_MACHINE_T   sm_state;               // Current state
    GPON_DML_DATA*              pGponData;              // Data store pointer
} GPON_LINK_SM_CTRL_T;
```

---

## Processing Flow

```mermaid
flowchart TD
    A["Start() creates detached thread"] --> B["Thread starts in GSM_LINK_DOWN"]
    B --> C["Wait 500 ms (select)"]
    C --> D["Lock data store"]
    D --> E{"Current state?"}
    E -->|DOWN| F{"AdministrativeState == Unlock?"}
    F -->|No| G["sm_running = FALSE"]
    F -->|Yes| H{"Up AND no LOS?"}
    H -->|Yes| I["Link-up actions<br/>to UP"]
    H -->|No| J["Stay DOWN"]
    E -->|UP| K{"Unlock AND Up AND no LOS?"}
    K -->|No| L["Link-down actions<br/>to DOWN"]
    K -->|Yes| M["Stay UP"]
    I --> N["Unlock data store"]
    J --> N
    L --> N
    M --> N
    G --> N
    N --> O{"sm_running?"}
    O -->|Yes| C
    O -->|No| P["Cleanup() and thread exit"]
```

---

## Failure and Restart Behaviour

| Case | Behaviour |
|------|-----------|
| Action fails during a transition | The state is unchanged, and the check runs again on the next tick. |
| `pthread_create` fails | Error is logged. `Start()` still returns SUCCESS, and the callback sets `sm_created` to TRUE. No thread runs for that VEIP. This is a known gap; see the note below. |
| Thread exits (VEIP Locked while DOWN) | `Cleanup()` sets `sm_created` to FALSE, so a later Unlock callback can start a new thread. |

> **Note:** If `pthread_create` fails, `sm_created` stays TRUE and the control block is not freed. Code changes are needed to fix this. The current documentation only describes the behaviour.

---

## Configuration

| Parameter | Value | Notes |
|-----------|-------|-------|
| `GPON_LINK_SM_LOOP_TIMEOUT` | `500000` (µs) | The source comment says milliseconds, but the value is 500 ms in microseconds. |
| `GPON_DATA_MAX_VEIP` | `2` | Maximum number of Link SM threads. |

Source files: `source/GponManager/gponmgr_link_state_machine.c` and `gponmgr_link_state_machine.h`.
