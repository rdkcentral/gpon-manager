# GPON Manager Architecture

## Overview

GPON Manager is the RDK-B TR-181 data model provider for the GPON ONT. It exposes `Device.X_RDK_ONT.*`, keeps a local copy of ONT state that is fed by the vendor JSON HAL server, and, for each VEIP, brings the upstream WAN or ETH interface up or down.

External dependencies: the JSON HAL server, WAN Manager or ETH Manager, and the CCSP message bus.

---

## High-Level Architecture

```mermaid
graph TB
    BUS["CCSP Message Bus (D-Bus)"]

    subgraph GPON["GPON Manager"]
        DML["GPON DML"]
        HALC["HAL Client"]
        DATA["Data Store<br/>(mutex-protected)"]
        SM["Link SM<br/>(one per VEIP)"]
    end

    HALS["JSON HAL Server<br/>(json_hal_server_gpon)"]
    AGENT["WAN Manager / ETH Manager"]

    BUS <-->|"Device.X_RDK_ONT.*"| DML
    DML <--> DATA
    HALC <--> DATA
    HALC <-->|"JSON-RPC"| HALS
    HALC -->|"VEIP callbacks start SM"| SM
    SM -->|"get_veip()"| HALC
    SM <--> DATA
    SM <-->|"D-Bus"| AGENT
```

---

## Components

| Component | Source | Role | Details |
|-----------|--------|------|---------|
| SSP | `source/GponManager/ssp_main.c`, `ssp_action.c` | Process start-up, bus registration, signal handling | [ssp.md](../components/ssp.md) |
| Controller | `source/GponManager/gponmgr_controller.c` | Subscribes to HAL events and sends the initial HAL configuration | [controller.md](../components/controller.md) |
| Link SM | `source/GponManager/gponmgr_link_state_machine.c` | Per-VEIP link state (`GSM_LINK_DOWN` / `GSM_LINK_UP`) | [link-state-machine.md](../components/link-state-machine.md) |
| Data model layer | `source/TR-181/middle_layer_src/gponmgr_dml_*.c` | TR-181 parameters and the shared data store | [data-model-layer.md](../components/data-model-layer.md) |
| HAL abstraction | `source/TR-181/middle_layer_src/gponmgr_dml_hal.c` | JSON-RPC client, HAL queries and event callbacks | [hal-abstraction.md](../components/hal-abstraction.md) |
| ETH/WAN interface | `source/TR-181/middle_layer_src/gponmgr_dml_eth_iface.c` | D-Bus calls to WAN Manager or ETH Manager | [eth-iface.md](../components/eth-iface.md) |

---

## Communication

### Inside GPON Manager

All components share one `GPON_DML_DATA` store, guarded by a recursive mutex. Code takes the lock with `GponMgrDml_GetData_locked()` and releases it with `GponMgrDml_GetData_release()`.

- DML get/set handlers read and write the store.
- HAL event callbacks update the store when the ONT reports a change.
- The Link SM is started by HAL VEIP callbacks. The controller does not start it directly.

### With the ONT (HAL)

GPON Manager talks to `json_hal_server_gpon` over JSON-RPC, using the `json_hal` client library.

- At start-up it queries the `Device.X_RDK_ONT.*` objects and stores them in the data store.
- It then subscribes to `onChange` events for PhysicalMedia status and alarms, VEIP administrative and operational state, and PLOAM registration state.
- The HAL server sends events back, and the library runs the `eventcb_*` callbacks, which update the store.

### With WAN Manager / ETH Manager (generic WAN-agent contract)

This section describes how GPON Manager works with any WAN agent. Other component pages link here rather than repeating it.

- Transport is CCSP D-Bus. GPON Manager reads and writes the agent's `Device.*` parameters with `Gponmgr_eth_getParams()` and `Gponmgr_eth_setParams()`.
- The mode is selected by `WAN_MANAGER_UNIFICATION_ENABLED`:
  - **Unified (WAN unification):** WAN Manager already has an interface entry for the VEIP. GPON Manager finds the entry whose `Name` matches the VEIP `InterfaceName`, checks that its `BaseInterface` equals the VEIP lower layer (`Device.X_RDK_ONT.Veip.<n>`), and sets `BaseInterfaceStatus` to `Up` or `Down`.
  - **Standard:** GPON Manager creates an ETH Manager interface (`Device.Ethernet.X_RDK_Interface.<n>`) when one does not already exist, sets its `Name` and `LowerLayers`, writes the CPE name into WAN Manager, and sets `Enable`.
- GPON Manager reports only the physical (VEIP) link state. The agent owns the interface-level behaviour.

---

## Threads

| Thread | Started by | Role |
|--------|------------|------|
| Main | Process start | Initialisation (`cmd_dispatch('e')`, `Cdm_Init`). Then a `sleep(30)` loop in daemon mode, or a command loop with `-c`. |
| HAL client | `json_hal` library (`json_hal_client_run`) | Receives HAL events and runs the `eventcb_*` callbacks. The thread is created inside the library, not in this repository. |
| Link SM (VEIP 1, VEIP 2) | `pthread_create` in `GponMgr_Link_StateMachine_Start()`, called from the VEIP callbacks | Detached. Polls every 500 ms. Exits when `sm_running` becomes FALSE. |

There are no other developer-created threads. The sysevent listener in `gponmgr_dml_backendmgr.c` is commented out.

```mermaid
graph LR
    MAIN["Main thread<br/>init, then sleep loop"]
    HALT["HAL client thread<br/>runs eventcb_*"]
    SM1["Link SM thread<br/>VEIP 1"]
    SM2["Link SM thread<br/>VEIP 2"]
    MUTEX[("Data store mutex<br/>(recursive)")]

    HALT -->|"pthread_create if not sm_created"| SM1
    HALT -->|"pthread_create if not sm_created"| SM2
    MAIN <-->|"lock / release"| MUTEX
    HALT <-->|"lock / release"| MUTEX
    SM1 <-->|"lock / release"| MUTEX
    SM2 <-->|"lock / release"| MUTEX
```

The `sm_created` flag is set when a Link SM thread is started and cleared when the thread cleans up. A later VEIP event can therefore start the thread again.

---

## Link SM and HAL Interaction

The HAL client and the Link SM talk in both directions. HAL events write the data store and start the Link SM. The Link SM reads the store, queries HAL when it needs fresh VEIP data, and updates the WAN or ETH agent.

```mermaid
sequenceDiagram
    participant HALS as JSON HAL Server
    participant CB as HAL client (eventcb_*)
    participant DATA as Data store
    participant SM as Link SM (per VEIP)
    participant AGT as WAN / ETH Manager

    HALS-->>CB: onChange (VEIP AdminState / OperState, PM Status / Alarm)
    CB->>DATA: lock, update value, release
    opt VEIP is Unlock (or OperState event in unified mode) and sm_created is FALSE
        CB->>SM: GponMgr_Link_StateMachine_Start()
    end

    loop every 500 ms
        SM->>DATA: lock, read AdminState, OperState and PM LOS
        alt state DOWN, Unlock, Up and no LOS
            SM->>HALS: GponHal_get_veip() (blocking RPC, data store lock held)
            HALS-->>SM: VEIP data
            SM->>DATA: store VEIP data
            SM->>AGT: link Up (unified) or add and enable ETH interface
            Note over SM: state becomes UP
        else state UP, and Locked, not Up, or LOS
            SM->>AGT: link Down (unified) or disable ETH interface
            Note over SM: state becomes DOWN
        else state DOWN and Locked
            Note over SM: thread exits (sm_running = FALSE)
        end
        SM->>DATA: release
    end
```

---

## Initialisation

1. `main()` calls `cmd_dispatch('e')`, which runs `ssp_create()` and `ssp_engage()`.
   - `ssp_create()` creates the DSLH controller and sets `InitLibrary` to `GponMgrDml_Init`.
   - `ssp_engage()` registers the data model on the bus. Health moves from Yellow to Green on success.
2. The CCSP framework calls `GponMgrDml_Init()`, which runs `GponMgrDml_Initialize()`:
   1. `GponMgrDml_DataInit()` initialises the data store and its mutex.
   2. `GponHal_Init()`:
      - Under WAN unification, it starts `json_hal_server_gpon`.
      - It calls `json_hal_client_init()` and `json_hal_client_run()`.
      - It waits for the connection, retrying up to 10 times with a 1 s sleep between attempts.
   3. `GponHal_get_init_data()` loads all ONT objects. It loops without a delay until a PhysicalMedia instance reports a vendor name and `PonMode` `GPON`.
   4. `GponMgr_InternalControlInit()` calls `GponMgr_Controller_Init()`, which subscribes to HAL events and then sends the HAL configuration. A failure here is logged, and `GponMgr_InternalControlInit()` still returns success.
3. `main()` calls `Cdm_Init()`. If `ENABLE_SD_NOTIFY` is set, it sends `sd_notify(READY=1)`. It then creates `/tmp/GponMgrDml_Initialized`.

---

## Data Model

The data store is one `GPON_DML_DATA` object (`gponmgr_dml_data.h`). Lists hold pointers to `_CTRL_T` wrappers. Each wrapper holds the TR-181 object plus internal state such as `updated`, or `sm_created` for VEIP.

```c
#define GPON_DATA_MAX_PM    2
#define GPON_DATA_MAX_GEM   32
#define GPON_DATA_MAX_VEIP  2

typedef struct _DML_VEIP_CTRL_ {
    DML_VEIP    dml;
    bool        sm_created;   /* a Link SM thread exists for this VEIP */
    bool        updated;
} DML_VEIP_CTRL_T;

typedef struct _DML_VEIP_LIST_ {
    UINT                ulQuantity;
    DML_VEIP_CTRL_T*    pdata[GPON_DATA_MAX_VEIP];
} DML_VEIP_LIST_T;

typedef struct _DML_X_RDK_GPON_ {
    DML_PHY_MEDIA_LIST_T    PhysicalMedia;   /* list of DML_PHY_MEDIA_CTRL_T */
    DML_GTC                 Gtc;
    DML_PLOAM               Ploam;
    DML_OMCI                Omci;
    DML_GEM_LIST_T          Gem;             /* list of DML_GEM_CTRL_T */
    DML_VEIP_LIST_T         Veip;            /* list of DML_VEIP_CTRL_T */
    DML_TR69                Tr69;
} DML_X_RDK_GPON;

typedef struct _GPON_DML_DATA_ {
    DML_X_RDK_GPON_DEVICE   device;
    DML_X_RDK_GPON          gpon;
    pthread_mutex_t         mDataMutex;      /* recursive */
} GPON_DML_DATA;
```

What each member of `DML_X_RDK_GPON` holds:

| Member | Instances | What it is | Data held |
|--------|-----------|------------|-----------|
| `PhysicalMedia` | up to 2 | The optical transceiver (PON module) | Module details, `PonMode`, `Status`, `RedundancyState`, Rx/Tx power with thresholds, voltage, bias current, temperature, and the alarm flags (for example `LOS`, `LOF`) |
| `Gtc` | 1 | GPON Transmission Convergence layer, the PON framing layer | FEC and HEC error counters, `FramesLost` |
| `Ploam` | 1 | Physical Layer OAM, the channel used to register and activate the ONU on the OLT | `OnuId`, `RegistrationState`, `ActivationCounter`, Tx/Rx message counts, `MicErrors`, registration timers `TO1`/`TO2` |
| `Omci` | 1 | ONT Management and Control Interface, the OLT-to-ONT management channel | Rx baseline and extended message counts, `MicErrors` |
| `Gem` | up to 32 | GPON Encapsulation Method port, one traffic flow carried over the PON | `PortId`, `TrafficType`, transmitted and received frames, ingress and egress `EthernetFlow` (VLAN settings) |
| `Veip` | up to 2 | Virtual Ethernet Interface Point, the ONT's Ethernet-side interface toward the gateway. Each VEIP gets one Link SM. | `MeId`, `AdministrativeState`, `OperationalState`, `InterfaceName`, `EthernetFlow` |
| `Tr69` | 1 | TR-069 management settings reported by the ONT | `url`, `AssociatedTag` |

`device` holds device-level data, and `mDataMutex` guards the whole store.

---

## Build Variants

| Macro | Effect |
|-------|--------|
| `WAN_MANAGER_UNIFICATION_ENABLED` | Uses WAN Manager `Device.X_RDK_WanManager.Interface.<n>` (see [WAN and ETH agent contract](#with-wan-manager--eth-manager-generic-wan-agent-contract)). Also enables the VEIP OperationalState callback, loads `gpon_manager_wan_unify_conf.json`, and starts `json_hal_server_gpon`. |

For configuration file details, see [configuration-guide.md](../configuration-guide.md).

