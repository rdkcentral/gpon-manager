# TR-181 Data Model Layer

## Overview

The TR-181 Data Model (DML) Layer implements the COSA plugin interface for GPON Manager. It serves as the CCSP-facing layer that exposes the `Device.X_RDK_ONT.*` data model subtree, manages an in-memory data store, and handles all parameter get/set requests from the CCSP framework.

The DML layer is structured as a COSA plugin. It registers all accessor and mutator function pointers with the CCSP framework at startup, and owns the global `GPON_DML_DATA` structure that is shared (under mutex protection) with the HAL and control layers.

---

## Architecture

```mermaid
graph LR
    CCSP["CCSP Framework<br/>(CPE Controller)"]
    PLUGIN["gponmgr_dml_plugin_main.c<br/>GponMgrDml_Init()"]
    BEMGR["gponmgr_dml_backendmgr.c<br/>GponMgrDml_BackEndManagerInitialize()"]
    OBJ["gponmgr_dml_obj.c<br/>GponMgrDml_Initialize()"]
    FUNC["gponmgr_dml_func.c<br/>GponPhy_* / GponGtc_* / etc."]
    DATA["gponmgr_dml_data.c<br/>GPON_DML_DATA (global, mutex-protected)"]
    INTERNAL["gponmgr_dml_internal.c<br/>GponMgr_InternalControlInit()"]
    CTRL["GPON Controller"]

    CCSP -->|"InitLibrary callback"| PLUGIN
    PLUGIN --> BEMGR
    BEMGR --> OBJ
    OBJ --> DATA
    OBJ --> INTERNAL
    INTERNAL --> CTRL
    CCSP -->|"GetParam / SetParam"| FUNC
    FUNC --> DATA
```

---

## Key Components

### Files

| Type | Path |
|------|------|
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_plugin_main.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_backendmgr.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_obj.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_func.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_data.c` |
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_internal.c` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_plugin_main.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_backendmgr.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_obj.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_func.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_data.h` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_internal.h` |

---

## Core Functions

### `GponMgrDml_Init()`

#### Purpose

COSA plugin entry point. Called by the CPE controller through the `DSLH_LCB_INTERFACE.InitLibrary` callback (set in `ssp_action.c`). Acquires all necessary COSA function pointers from the plugin info, creates the backend manager, and registers all DML accessor/mutator functions.

#### Inputs

| Parameter | Description |
|-----------|-------------|
| `uMaxVersionSupported` | Plugin version check; must be ≥ `THIS_PLUGIN_VERSION` (1) |
| `hCosaPlugInfo` | `PCOSA_PLUGIN_INFO` — provides `AcquireFunction` and `RegisterFunction` |

#### Processing

1. Acquires the COSA function pointers it needs through `pPlugInfo->AcquireFunction()`. Any NULL result jumps to `EXIT` and the function returns `-1`.
2. Creates the backend manager and calls its `Initialize`: `GponMgrDml_BackEndManagerCreate()` then `GponMgrDml_BackEndManagerInitialize()` (see below).
3. Registers all DML functions with `pPlugInfo->RegisterFunction()`, then returns `0`.

Registered function groups cover the physical media (`GponPhy_*`), GTC, PLOAM, GEM, VEIP and related objects.

---

### `GponMgrDml_BackEndManagerInitialize()`

#### Purpose

Creates the GPON service object (`DATAMODEL_GPON_SERVICES`) that drives the rest of the initialisation.

#### Processing

1. Calls `GponMgrDml_create()`, which allocates the service object, takes the pointer to the global `GPON_DML_DATA`, and calls `GponMgrDml_Initialize()`.

---

### `GponMgrDml_Initialize()`

#### Purpose

Runs the GPON Manager start-up steps in order. Each step returns early on failure.

#### Processing

1. `GponMgrDml_DataInit()`: sets default values and initialises `mDataMutex` as a recursive mutex.
2. `GponHal_Init()`: connects to the HAL server.
3. `GponHal_get_init_data()`: fetches the initial ONT data.
4. `GponMgr_InternalControlInit()`: starts the controller (see [controller.md](./controller.md)).

The return value of `GponMgrDml_Initialize()` is not checked by its caller, so a failure does not stop plugin registration.

---

### `GponMgrDml_GetData_locked()` / `GponMgrDml_GetData_release()`

#### Purpose

Thread-safe access primitives for the global `GPON_DML_DATA` store. `GetData_locked()` acquires `mDataMutex` and returns a pointer to the global data. `GetData_release()` releases the mutex.

Code that reads or writes the data store (DML functions, HAL callbacks, the controller and the Link SM) uses these two functions as a pair.

---

### DML Accessor Functions (`gponmgr_dml_func.c`)

These functions implement the CCSP data model callbacks registered by `GponMgrDml_Init()`. Most of them take the data store lock with `GponMgrDml_GetData_locked()` and release it before returning.

Representative signatures:

| Function | Parameters | Return |
|----------|-----------|--------|
| `GponPhy_GetParamStringValue()` | `hInsContext`, `ParamName`, `pValue`, `pUlSize` | `ULONG` |
| `GponPhy_GetParamUlongValue()` | `hInsContext`, `ParamName`, `puLong` | `BOOL` |
| `GponPhyRxpwr_GetParamIntValue()` | `hInsContext`, `ParamName`, `pInt` | `BOOL` |
| `GponPhyRxpwr_SetParamIntValue()` | `hInsContext`, `ParamName`, `iValue` | `BOOL` |
| `GponPhy_GetEntryCount()` | `hInsContext` | `ULONG` |
| `GponPhy_GetEntry()` | `hInsContext`, `nIndex`, `pInsNumber` | `ANSC_HANDLE` |
| `GponVeip_GetParamUlongValue()` | `hInsContext`, `ParamName`, `puLong` | `BOOL` |
| `GponGtc_GetParamUlongValue()` | `hInsContext`, `ParamName`, `puLong` | `BOOL` |
| `GponPloam_GetParamStringValue()` | `hInsContext`, `ParamName`, `pValue`, `pUlSize` | `ULONG` |
| `GponGem_GetEntryCount()` | `hInsContext` | `ULONG` |

Writable parameters that map to the ONT are pushed to the ONT with `GponHal_setParam()`. The handler checks its result.

---

## Data Structures

The data store is defined in `gponmgr_dml_data.h`.

```c
#define GPON_DATA_MAX_PM    2
#define GPON_DATA_MAX_GEM   32
#define GPON_DATA_MAX_VEIP  2

typedef struct _DML_PHY_MEDIA_CTRL_
{
    DML_PHY_MEDIA   dml;
    bool            updated;
}
DML_PHY_MEDIA_CTRL_T;

typedef struct _DML_PHY_MEDIA_LIST_
{
    UINT                    ulQuantity;
    DML_PHY_MEDIA_CTRL_T*   pdata[GPON_DATA_MAX_PM];
}
DML_PHY_MEDIA_LIST_T;

typedef struct _DML_VEIP_CTRL_
{
    DML_VEIP    dml;
    bool        sm_created;   // TRUE once a Link SM thread has been started for this VEIP
    bool        updated;
}
DML_VEIP_CTRL_T;

typedef struct _DML_VEIP_LIST_
{
    UINT                ulQuantity;
    DML_VEIP_CTRL_T*    pdata[GPON_DATA_MAX_VEIP];
}
DML_VEIP_LIST_T;

typedef struct _DML_X_RDK_GPON
{
    DML_PHY_MEDIA_LIST_T    PhysicalMedia;
    DML_GTC                 Gtc;
    DML_PLOAM               Ploam;
    DML_OMCI                Omci;
    DML_GEM_LIST_T          Gem;             // up to GPON_DATA_MAX_GEM entries
    DML_VEIP_LIST_T         Veip;            // up to GPON_DATA_MAX_VEIP entries
    DML_TR69                Tr69;
}
DML_X_RDK_GPON;

typedef struct _GPON_DML_DATA_
{
    DML_X_RDK_GPON_DEVICE   device;
    DML_X_RDK_GPON          gpon;
    pthread_mutex_t         mDataMutex;      // recursive mutex protecting the whole store
}
GPON_DML_DATA;
```

Each list holds `pdata[]` pointers to its `*_CTRL_T` wrapper. A wrapper holds the TR-181 object and an `updated` flag. Only `DML_VEIP_CTRL_T` also holds `sm_created`, which the Link SM uses to track whether its thread exists.

---

## Processing Flow

```mermaid
flowchart TD
    PLUGINIT["GponMgrDml_Init()<br/>(COSA plugin entry)"]
    ACQFUNC["Acquire COSA function pointers<br/>from pPlugInfo->AcquireFunction()"]
    CREATEBE["GponMgrDml_BackEndManagerCreate()"]
    INITBE["GponMgrDml_BackEndManagerInitialize()"]
    CREATEOBJ["GponMgrDml_create()<br/>Allocate service object, then call Initialize"]
    INITOBJ["GponMgrDml_Initialize()<br/>DataInit, GponHal_Init,<br/>GponHal_get_init_data, GponMgr_InternalControlInit"]
    REGFUNC["Register DML functions<br/>pPlugInfo->RegisterFunction() x N"]
    DONE["Return 0<br/>CCSP data model active"]

    PLUGINIT --> ACQFUNC
    ACQFUNC --> CREATEBE
    CREATEBE --> INITBE
    INITBE --> CREATEOBJ
    CREATEOBJ --> INITOBJ
    INITOBJ --> REGFUNC
    REGFUNC --> DONE
```

---

## Integration Points

### Dependencies

| Dependency | Purpose |
|------------|---------|
| CCSP Framework | `AcquireFunction` / `RegisterFunction` / `PCOSA_PLUGIN_INFO` |
| `gponmgr_dml_hal.c` | `GponHal_Init()`, `GponHal_get_init_data()`, `GponHal_setParam()` |
| `gponmgr_dml_internal.c` | `GponMgr_InternalControlInit()` (starts the controller) |

### Consumers

| Consumer | Usage |
|----------|-------|
| CCSP CPE Controller | Calls `GponMgrDml_Init()` through `DSLH_LCB_INTERFACE.InitLibrary` (set in `ssp_action.c`) |
| CCSP Message Bus | Invokes registered `GponPhy_*`, `GponVeip_*`, etc. functions for data model access |
| HAL callbacks (`eventcb_*`) | Write updated values to the data store under the data lock |
| Link state machine | Reads and updates the data store under the data lock |

---

## Error Handling

| Error | Behaviour |
|-------|-----------|
| `uMaxVersionSupported` below 1 | `GponMgrDml_Init()` returns `-1` |
| An `AcquireFunction()` call returns NULL | `GponMgrDml_Init()` returns `-1`; no functions are registered |
| `GponMgrDml_create()` returns NULL | `GponMgrDml_BackEndManagerInitialize()` still returns success, and the service object is missing |
| A step in `GponMgrDml_Initialize()` fails | The remaining steps are skipped. The result is ignored by `GponMgrDml_create()`, so `GponMgrDml_Init()` still registers the functions and returns `0`. |
