# SSP (Service Process)

## Overview

The SSP layer forms the entry point and process management shell of GPON Manager. It implements the CCSP Service/System Process (SSP) pattern, providing daemon lifecycle management, CCSP message bus engagement, component identity and health reporting via the CCD interface, and data model registration using the DSLH CPE Controller.

The SSP layer does not contain application-specific logic; it establishes the CCSP hosting environment within which the TR-181 data model and GPON control logic operate.

---

## Architecture

```mermaid
graph LR
    OS["Operating System<br/>(POSIX signals, fork)"]
    MAIN["ssp_main.c<br/>main() / daemonize() / sig_handler()"]
    DISPATCH["cmd_dispatch()"]
    MBI["ssp_messagebus_interface.c<br/>ssp_Mbi_MessageBusEngage()"]
    ACTION["ssp_action.c<br/>ssp_create() / ssp_engage() / ssp_cancel()"]
    CPE["DSLH CPE Controller<br/>(CCSP Framework)"]
    CCD["CCD Interface<br/>(Component health, logging, memory)"]

    OS --> MAIN
    MAIN --> DISPATCH
    DISPATCH --> MBI
    DISPATCH --> ACTION
    ACTION --> CPE
    ACTION --> CCD
```

---

## Key Components

### Files

| Type | Path |
|------|------|
| Source | `source/GponManager/ssp_main.c` |
| Source | `source/GponManager/ssp_action.c` |
| Source | `source/GponManager/ssp_messagebus_interface.c` |
| Header | `source/GponManager/ssp_internal.h` |
| Header | `source/GponManager/ssp_global.h` |
| Header | `source/GponManager/ssp_messagebus_interface.h` |

---

## Core Functions

### `main()`

#### Purpose

Process entry point. Parses command-line arguments, initialises the RDK logger, optionally daemonises, writes the PID file, installs signal handlers, engages CCSP, and enters the main daemon loop.

#### Inputs

| Argument | Description |
|----------|-------------|
| `-subsys <prefix>` | Sets the CCSP subsystem prefix (e.g. `eRT.`) |
| `-c` | Runs in foreground (interactive) mode instead of daemon mode |

#### Outputs

- PID written to `/var/tmp/gponmanager.pid`.
- Sentinel file `/tmp/GponMgrDml_Initialized` created with `system("touch ...")` after `cmd_dispatch('e')` and `Cdm_Init()` succeed.
- In daemon mode: enters `while(1) { sleep(30); }`. With `-c`, reads commands from stdin until `q`.

#### Processing

1. Parses `-subsys` and `-c` flags.
2. Sets `pComponentName = COMPONENT_NAME_GPON_MANAGER`.
3. Calls `rdk_logger_init(DEBUG_INI_NAME)`.
4. Calls `daemonize()` if not in interactive mode.
5. Writes PID to `/var/tmp/gponmanager.pid`.
6. Installs signal handlers.
7. Calls `cmd_dispatch('e')` to start the component.
8. Calls `Cdm_Init()` for device management integration.
9. Sends `sd_notify(READY=1)` if `ENABLE_SD_NOTIFY` is defined.
10. Executes `touch /tmp/GponMgrDml_Initialized`.
11. Enters daemon sleep loop or interactive input loop.

---

### `daemonize()`

#### Purpose

Forks the process to background and calls `setsid()` to create a new session. Unless `_DEBUG` is defined, it redirects stdin, stdout and stderr to `/dev/null`.

---

### `cmd_dispatch()`

#### Purpose

Dispatches runtime commands. Called with `'e'` at startup, and optionally with `'m'`, `'t'`, `'c'` in interactive mode.

| Command | Action |
|---------|--------|
| `'e'` | Engage: call `ssp_Mbi_MessageBusEngage()`, `ssp_create()`, `ssp_engage()` |
| `'m'` | Print component memory table |
| `'t'` | Print ANSC memory trace table |
| `'c'` | Cancel: call `ssp_cancel()` |

---

### `ssp_create()`

#### Purpose

Allocates and initialises the component data structures. Creates the CCD interface (`CCSP_CCD_INTERFACE`) and the library callback interface (`DSLH_LCB_INTERFACE`), and creates the DSLH CPE Controller object. Returns `ANSC_STATUS_RESOURCES` if an allocation fails.

#### Processing

1. Allocates `COMPONENT_COMMON_GPON_MANAGER` and initialises it via `ComponentCommonDmInit`.
2. Sets `Name = COMPONENT_NAME_GPON_MANAGER`, `Version = 1`.
3. Creates `CCSP_CCD_INTERFACE` and binds all `ssp_CcdIf*` function pointers.
4. Creates `DSLH_LCB_INTERFACE` and sets `InitLibrary = GponMgrDml_Init`.
5. Calls `DslhCreateCpeController()`.

---

### `ssp_engage()`

#### Purpose

Engages the DSLH CPE Controller and registers the GPON Manager data model with the CCSP Component Registry. Always returns `ANSC_STATUS_SUCCESS`; the registration result only controls the health value.

#### Processing

1. Sets component health to Yellow.
2. Adds `DSLH_LCB_INTERFACE`, `CCC_MBI_INTERFACE`, and `CCSP_CCD_INTERFACE` to the CPE Controller, and sets the D-Bus handle.
3. Calls `pDslhCpeController->Engage()`. The controller uses the LCB interface to call `GponMgrDml_Init()` (`InitLibrary`).
4. Calls `pDslhCpeController->RegisterCcspDataModel2()` with the CR name, `DMPackCreateDataModelXML`, component name, version, path, and subsystem prefix.
5. On success, sets component health to Green.

---

### `ssp_cancel()`

#### Purpose

Deregisters the component from the CCSP Component Registry (`CcspBaseIf_unregisterComponent`), cancels the CPE Controller, and frees the CCD interface and component object. Returns immediately if the component object does not exist.

---

### CCD Interface Functions

Implement the `CCSP_CCD_INTERFACE` required by the CCSP framework for component health and logging management.

| Function | Purpose |
|----------|---------|
| `ssp_CcdIfGetComponentName()` | Returns the component name |
| `ssp_CcdIfGetComponentVersion()` | Returns the component version (`1`) |
| `ssp_CcdIfGetComponentAuthor()` | Returns the author string |
| `ssp_CcdIfGetComponentHealth()` | Returns the health value (Red / Yellow / Green) |
| `ssp_CcdIfGetComponentState()` | Returns the state field (always Running) |
| `ssp_CcdIfGetLoggingEnabled()` / `ssp_CcdIfSetLoggingEnabled()` | Reads or sets the logging flag; setting it updates the RDK trace level |
| `ssp_CcdIfGetLoggingLevel()` / `ssp_CcdIfSetLoggingLevel()` | Reads or sets the trace level |
| `ssp_CcdIfGetMemConsumed()` | Returns current memory consumption |
| `ssp_CcdIfGetMemMaxUsage()` | Returns peak memory usage |
| `ssp_CcdIfGetMemMinUsage()` | Returns the stored minimum memory usage |
| `ssp_CcdIfApplyChanges()` | Returns success (settings take effect immediately) |

---

## Data Structures

The component object is defined in `ssp_internal.h`.

```c
typedef struct _COMPONENT_COMMON_GPON_MANAGER
{
    char*   Name;
    ULONG   Version;
    char*   Author;
    ULONG   Health;        // COMMON_COMPONENT_HEALTH_Red / Yellow / Green
    ULONG   State;         // COMMON_COMPONENT_STATE_Running (set at init, never changed)
    BOOL    LogEnable;
    ULONG   LogLevel;
    ULONG   MemMaxUsage;
    ULONG   MemMinUsage;
    ULONG   MemConsumed;
}
COMPONENT_COMMON_GPON_MANAGER, *PCOMPONENT_COMMON_GPON_MANAGER;
```

---

## State Management

```mermaid
stateDiagram-v2
    [*] --> Red : ComponentCommonDmInit()
    Red --> Yellow : ssp_engage() starts
    Yellow --> Green : RegisterCcspDataModel2() succeeds
```

Health states:

| Value | Constant | Meaning |
|-------|----------|---------|
| 1 | `COMMON_COMPONENT_HEALTH_Red` | Not initialised |
| 2 | `COMMON_COMPONENT_HEALTH_Yellow` | Engaging, or registration failed |
| 3 | `COMMON_COMPONENT_HEALTH_Green` | Data model registered |

`ssp_cancel()` frees the component object and does not reset health.

---

## Signal Handling

Handlers are registered in `main()` (`ssp_main.c`) for `SIGTERM`, `SIGINT`, `SIGUSR1`, `SIGUSR2`, `SIGSEGV`, `SIGBUS`, `SIGKILL`, `SIGFPE`, `SIGILL`, `SIGQUIT`, `SIGHUP` and `SIGALRM`. `sig_handler()` treats them as follows:

| Signal | Handler Action |
|--------|---------------|
| `SIGINT` | Logs and exits with status 0 |
| `SIGUSR1`, `SIGUSR2` | Logs only; the process keeps running |
| `SIGALRM` | Logs a warning only; the process keeps running |
| `SIGTERM`, `SIGSEGV`, `SIGBUS`, `SIGFPE`, `SIGILL`, `SIGQUIT`, `SIGHUP` | Prints a stack backtrace, then exits with status 0 |

`SIGKILL` cannot be caught, so the process is terminated without a handler.

When `INCLUDE_BREAKPAD` is defined, `breakpad_ExceptionHandler()` is installed and only `SIGALRM` is registered with `sig_handler()`.

---

## Integration Points

### Dependencies

| Dependency | Purpose |
|------------|---------|
| CCSP Common Library | Message bus, CPE Controller, CCD interface |
| ANSC Platform | Memory management, string utilities, trace macros |
| RDK Logger | `rdk_logger_init()` for `CcspTrace*` macros |
| `Cdm_Init()` / `Cdm_Term()` | Device management integration |
| `GponMgrDml_Init()` | DML plugin initialisation (called indirectly via LCB interface) |

### Consumers

| Consumer | Usage |
|----------|-------|
| CCSP Component Registry | Receives component registration from `ssp_engage()` |
| CCSP Message Bus | Routes data model get/set requests to DML functions |
| systemd | Receives `READY=1` notification when `ENABLE_SD_NOTIFY` is defined |

---

## Error Handling

| Error | Cause | Behaviour |
|-------|-------|---------|
| `ANSC_STATUS_RESOURCES` from `ssp_create()` | Memory allocation failure | Return value is ignored by `cmd_dispatch('e')` |
| `/var/tmp/gponmanager.pid` cannot be opened | `/var/tmp/` not writable | Warning logged; `main()` returns 1 |
| `Cdm_Init()` failure | Device management init failed | Error printed to stderr; process exits with status 1 |
| `RegisterCcspDataModel2()` failure | CR not reachable or DM XML error | Health stays Yellow; `ssp_engage()` still returns success |
