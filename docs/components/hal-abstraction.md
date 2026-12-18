# HAL Abstraction

## Overview

The HAL Abstraction layer (`gponmgr_dml_hal.c` and `gponmgr_dml_hal_param.c`) is the only place that talks to the GPON hardware. It wraps the `json_hal_client` library, which carries JSON messages to the vendor HAL server (`json_hal_server_gpon`). Callers use typed `GponHal_*` functions. Response values are mapped into the GPON data store by `Map_hal_dml_*` helpers.

The JSON message schemas are in `hal_schema/` (`gpon_hal_schema.json`, and `gpon_wan_unify_hal_schema.json` for WAN unification).

---

## Architecture

```mermaid
graph LR
    CALLER["Callers<br/>(DML init and set handlers,<br/>Controller, Link SM)"]
    HAL["gponmgr_dml_hal.c<br/>GponHal_* APIs"]
    PARAM["gponmgr_dml_hal_param.c<br/>Map_hal_dml_* helpers"]
    DATA["GPON data store"]
    JHAL["json_hal_client library"]
    SERVER["json_hal_server_gpon<br/>(vendor HAL)"]

    CALLER --> HAL
    HAL --> PARAM
    PARAM --> DATA
    HAL --> JHAL
    JHAL <-->|"JSON messages"| SERVER
```

---

## Key Components

### Files

| Type | Path |
|------|------|
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_hal.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_hal_param.c` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_hal.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_hal_param.h` |
| Header | `source/TR-181/include/gpon_apis.h` |
| Schema | `hal_schema/gpon_hal_schema.json` |
| Schema | `hal_schema/gpon_wan_unify_hal_schema.json` |

---

## Core Functions

### `GponHal_Init()`

#### Purpose

Initialises the JSON HAL client and establishes a connection to the HAL server.

#### Processing

1. When `WAN_MANAGER_UNIFICATION_ENABLED` is set, starts `json_hal_server_gpon` in the background (from `/bin` or `/usr/bin`) with the WAN unify config file.
2. Calls `json_hal_client_init(GPON_MANAGER_CONF_FILE)`. The file is `/etc/rdk/conf/gpon_manager_wan_unify_conf.json` under WAN unification, otherwise `/etc/rdk/conf/gpon_manager_conf.json`.
3. Calls `json_hal_client_run()`.
4. Waits for the client to connect, retrying up to `HAL_CONNECTION_RETRY_MAX_COUNT` (10) times with a 1-second sleep between attempts.
5. Returns `ANSC_STATUS_FAILURE` if it is still not connected after the last retry.

---

### `GponHal_get_init_data()`

#### Purpose

Fetches the initial ONT data and fills the data store. Called once during DML initialisation.

#### Processing

1. Calls `GponHal_get_data()`, then `GponHal_check_data_initiliased()`.
2. Repeats until the check passes. There is no delay between attempts.
3. The check passes when at least one PhysicalMedia entry has a non-empty `ModuleVendor` and `PonMode` equal to GPON.

---

### `GponHal_get_data()`

#### Purpose

Queries the HAL for each subsystem below and maps the results into the data store.

Subsystem query prefixes (`GPON_QUERY_*` in `gponmgr_dml_hal.c`):

| Constant | Value |
|----------|-------|
| `GPON_QUERY_PM` | `Device.X_RDK_ONT.PhysicalMedia.` |
| `GPON_QUERY_GEM` | `Device.X_RDK_ONT.Gem.` |
| `GPON_QUERY_VEIP` | `Device.X_RDK_ONT.Veip.` |
| `GPON_QUERY_GTC` | `Device.X_RDK_ONT.Gtc.` |
| `GPON_QUERY_PLOAM` | `Device.X_RDK_ONT.Ploam.` |
| `GPON_QUERY_OMCI` | `Device.X_RDK_ONT.Omci.` |
| `GPON_QUERY_TR69` | `Device.X_RDK_ONT.TR69.` |

---

### Subsystem getters: `GponHal_get_pm()`, `GponHal_get_gem()`, `GponHal_get_veip()`, `GponHal_get_gtc()`, `GponHal_get_ploam()`, `GponHal_get_omci()`, `GponHal_get_tr69()`

#### Purpose

Each getter queries one subsystem prefix and maps the result into the matching data store structure through the `Map_hal_dml_*` helpers. `GponHal_get_data()` calls them. The Link SM also calls `GponHal_get_veip()` before it changes the interface state.

| Function | Output type |
|----------|-------------|
| `GponHal_get_pm()` | `DML_PHY_MEDIA_LIST_T*` |
| `GponHal_get_gem()` | `DML_GEM_LIST_T*` |
| `GponHal_get_veip()` | `DML_VEIP_LIST_T*` |
| `GponHal_get_gtc()` | `PDML_GTC` |
| `GponHal_get_ploam()` | `PDML_PLOAM` |
| `GponHal_get_omci()` | `PDML_OMCI` |
| `GponHal_get_tr69()` | `PDML_TR69` |

---

### `GponHal_setParam()`

#### Purpose

Writes one parameter to the HAL. The DML set handlers in `gponmgr_dml_func.c` call it directly or through the `GponHal_Set*` helpers (`GponHal_SetParamBool`, `GponHal_SetParamInt`, `GponHal_SetParamUInt`, `GponHal_SetParamString`, `GponHal_SetIngressTagged`).

#### Inputs

| Parameter | Type | Description |
|-----------|------|-------------|
| `pName` | `char*` | HAL parameter name |
| `pType` | `eParamType` | `PARAM_STRING`, `PARAM_BOOLEAN`, `PARAM_INTEGER`, or `PARAM_UNSIGNED_INTEGER` |
| `pValue` | `char*` | Value as a string |

---

### `GponHal_Event_Subscribe()`

#### Purpose

Subscribes to a named HAL event with a specified notification type and callback function.

#### Inputs

| Parameter | Type | Description |
|-----------|------|-------------|
| `callback` | `event_callback` | Function to call when event fires |
| `event_name` | `const char*` | Full event path (e.g. `Device.X_RDK_ONT.Veip.1.OperationalState`) |
| `event_notification_type` | `const char*` | `"onChange"` |

---

### `GponHal_send_config()`

#### Purpose

Pushes the current data store values to the HAL, once at start-up: the PhysicalMedia Rx/Tx power thresholds (`SignalLevelLowerThreshold`, `SignalLevelUpperThreshold`) and, for each VEIP, `EthernetFlow.Ingress.Tagged` and `EthernetFlow.Ingress.Q-VLAN.Vid`. It stops at the first failed set and returns that status.

Called by `GponMgr_send_hal_configuration()` after the event subscriptions are made.

---

## Event Callbacks

The callbacks are registered by `GponMgr_subscribe_hal_events()` through `GponHal_Event_Subscribe()`. The `json_hal_client` library calls them when the HAL publishes a matching event. Each callback updates its part of the data store under the data store lock.

| Callback | Subscribed Event | Effect |
|----------|-----------------|--------|
| `eventcb_PhysicalMediaStatus` | `Device.X_RDK_ONT.PhysicalMedia.<n>.Status` | Updates PhysicalMedia status |
| `eventcb_PhysicalMediaAlarmsAll` | `Device.X_RDK_ONT.PhysicalMedia.<n>.Alarm` | Updates PhysicalMedia alarms |
| `eventcb_VeipAdministrativeState` | `Device.X_RDK_ONT.Veip.<n>.AdministrativeState` | Updates VEIP admin state. Starts the Link SM for the VEIP if the admin state is `Unlock` and `sm_created` is `FALSE`. |
| `eventcb_VeipOperationalState` | `Device.X_RDK_ONT.Veip.<n>.OperationalState` | Updates VEIP operational state. Under WAN unification only, starts the Link SM under the same conditions as above. |
| `eventcb_PloamRegistrationState` | `Device.X_RDK_ONT.Ploam.RegistrationState` | Updates PLOAM registration state |

A callback sets `sm_created` to `TRUE` only when `GponMgr_Link_StateMachine_Start()` returns success. See [link-state-machine.md](./link-state-machine.md).

---

## HAL Parameter Mapping

`gponmgr_dml_hal_param.c` holds the `Map_hal_dml_*` helpers. Each helper takes a parameter name and value from a HAL response and writes it into the matching data store field. Helpers exist for alarm, PM, GTC, PLOAM, OMCI, GEM, VEIP and TR-069.

Index helpers parse the instance number from a parameter name:

| Function | Purpose |
|----------|---------|
| `gpon_hal_get_pm_index()` | PhysicalMedia instance from a parameter name |
| `gpon_hal_get_gem_index()` | GEM instance from a parameter name |
| `gpon_hal_get_veip_index()` | VEIP instance from a parameter name |

---

## JSON HAL Protocol

The `json_hal_client` library sends JSON messages to `json_hal_server_gpon`. The message schemas are in `hal_schema/`. The GPON Manager code uses only the functions above; the message format is handled by the library.

## Processing Flow

```mermaid
flowchart TD
    A["GponHal_Init()"]
    B["json_hal_client_init(conf_file)"]
    C["json_hal_client_run()"]
    D{Connected?}
    E["Retry (max 10, 1s)"]
    F["GponHal_get_init_data()"]
    G["GponHal_get_data()"]
    H["query each subsystem prefix<br/>(PM, GEM, VEIP, GTC, PLOAM, OMCI, TR69)"]
    I["Map_hal_dml_*<br/>Populate data store"]
    J{Data initialised?}
    K["Return success"]
    L["Return ANSC_STATUS_FAILURE"]

    A --> B
    B --> C
    C --> D
    D -->|"Yes"| F
    D -->|"No"| E
    E --> D
    E -->|"Max retries"| L
    F --> G
    G --> H
    H --> I
    I --> J
    J -->|"No"| G
    J -->|"Yes"| K
```

---

## Integration Points

### Dependencies

| Dependency | Purpose |
|------------|---------|
| `json_hal_client` library | JSON RPC transport |
| `json-c` | JSON parsing |
| `syscfg` | System configuration access |
| `secure_wrapper` (`v_secure_system`) | Secure process launch for HAL server |
| `gponmgr_dml_data.c` | Data store write access via mutex |
| `gponmgr_link_state_machine.c` | `GponMgr_Link_StateMachine_Start()` called from `eventcb_VeipOperationalState` |

### Consumers

| Consumer | Usage |
|----------|-------|
| `gponmgr_dml_obj.c` | `GponHal_Init()` and `GponHal_get_init_data()` during initialisation |
| `gponmgr_controller.c` | `GponHal_Event_Subscribe()` and `GponHal_send_config()` |
| `gponmgr_dml_func.c` | `GponHal_setParam()` for writable parameter updates |
| `gponmgr_link_state_machine.c` | `GponHal_get_veip()` on link-up transition |

---

## Error Handling

| Error | Behaviour |
|-------|-----------|
| `json_hal_client_run()` fails | `GponHal_Init()` returns `ANSC_STATUS_FAILURE` |
| Server not connected | `GponHal_Init()` retries 10 times with a 1 s sleep, then returns `ANSC_STATUS_FAILURE` |
| Data not initialised | `GponHal_get_init_data()` repeats the query with no delay and no retry limit |
| A subsystem get request fails | The get function returns `ANSC_STATUS_FAILURE` |
| `GponHal_Event_Subscribe()` fails | The controller stops its subscription pass (see [controller.md](./controller.md)) |
| `GponHal_setParam()` fails | Returns the status to the DML set handler |
