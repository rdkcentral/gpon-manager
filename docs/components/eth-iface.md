# ETH/WAN Interface Manager

## Overview

The ETH/WAN Interface Manager (`gponmgr_dml_eth_iface.c`) manages the upstream network interface that carries GPON ONT traffic toward the WAN. It is invoked by the Link State Machine on VEIP link-up and link-down transitions.

The module operates in two distinct modes selected at compile time by the `WAN_MANAGER_UNIFICATION_ENABLED` preprocessor macro:

- **Standard mode**: Communicates with ETH Manager (`eRT.com.cisco.spvtg.ccsp.ethagent`) to create and enable a `Device.Ethernet.X_RDK_Interface.*` entry, and with WAN Manager to set the name of a CPE interface entry.
- **WAN Unification mode**: Communicates only with WAN Manager (`eRT.com.cisco.spvtg.ccsp.wanmanager`) to set the `BaseInterfaceStatus` of the corresponding `Device.X_RDK_WanManager.Interface.*` entry.

For how WAN agents communicate with WAN Manager in general, see the [WAN Manager contract](../architecture/component-diagram.md#with-wan-manager--eth-manager-generic-wan-agent-contract).

---

## Architecture

```mermaid
graph LR
    LSM["Link State Machine<br/>gponmgr_link_state_machine.c"]
    ETH_IFACE["gponmgr_dml_eth_iface.c"]
    WAN_MGR["WAN Manager<br/>D-Bus<br/>eRT.com.cisco.spvtg.ccsp.wanmanager"]
    ETH_MGR["ETH Manager<br/>D-Bus<br/>eRT.com.cisco.spvtg.ccsp.ethagent"]

    LSM -->|"gpon_config_veip_interface()<br/>gpon_disable_veip_interface()"| ETH_IFACE
    ETH_IFACE -->|"D-Bus set param"| WAN_MGR
    ETH_IFACE -->|"D-Bus set param<br/>(standard mode only)"| ETH_MGR
```

---

## Key Components

### Files

| Type | Path |
|------|------|
| Source | `source/TR-181/middle_layer_src/gponmgr_dml_eth_iface.c` |
| Header | `source/TR-181/middle_layer_src/gponmgr_dml_eth_iface.h` |

---

## Core Functions

### Standard Mode

#### `Gponmgr_eth_addInterface()`

#### Purpose

Ensures an ETH Manager `Device.Ethernet.X_RDK_Interface.*` entry exists for the VEIP, then sets its name and lower layer. The same name is also written to WAN Manager.

#### Inputs

| Parameter | Description |
|-----------|-------------|
| `iVeipIndex` | Zero-based VEIP index |
| `LowerLayers` | Lower-layer path string (e.g. `Device.X_RDK_ONT.Veip.1`) |
| `iVeipInstance` | Output: ETH Manager instance number assigned |

#### Processing

1. Under the data store lock, reads the `InterfaceName` of the VEIP at `iVeipIndex`. Returns failure if `LowerLayers` is NULL or the VEIP entry is missing.
2. Checks whether an ETH Manager entry with that name already exists (`isGponExistsInEthAgent()`).
3. If no entry exists, adds one to `Device.Ethernet.X_RDK_Interface.` with `CcspBaseIf_AddTblRow()`. Returns failure if this fails.
4. Sets `Name` on the ETH entry, sets the WAN Manager CPE name (`WAN_MGR_GPON_CPE_NAME`, which is hardcoded to `Device.X_RDK_WanManager.CPEInterface.3.Name`), and sets `LowerLayers` on the ETH entry.
5. Returns the ETH instance number in `iVeipInstance`. Returns success after step 4. The return values of the D-Bus sets in step 4 are not checked.

---

#### `Gponmgr_eth_setEnableInterface()`

#### Purpose

Enables or disables a `Device.Ethernet.X_RDK_Interface.*` entry in ETH Manager.

#### Inputs

| Parameter | Description |
|-----------|-------------|
| `iVeipInstance` | ETH Manager instance number |
| `bflag` | `TRUE` to enable, `FALSE` to disable |

#### Processing

Sets `Device.Ethernet.X_RDK_Interface.%d.Enable` to `true` or `false` via D-Bus. Always returns success; the D-Bus result is not checked.

---

### WAN Unification Mode

#### `CosaDmlGponSetPhyStatusForWanManager()`

#### Purpose

Sets the `BaseInterfaceStatus` parameter of the WAN Manager interface entry corresponding to the VEIP lower-layer path.

#### Inputs

| Parameter | Description |
|-----------|-------------|
| `iVeipIndex` | Zero-based VEIP index |
| `LowerLayers` | Lower-layer path string (e.g. `Device.X_RDK_ONT.Veip.1`) |
| `PhyStatus` | `"Up"` or `"Down"` |

#### Processing

1. Under the data store lock, reads the `InterfaceName` of the VEIP at `iVeipIndex`.
2. Calls `CosaDmlGetLowerLayersInstanceInWanManager()` with that name to find the WAN Manager instance.
3. Reads `BaseInterface` of that instance and fails if it does not equal `LowerLayers`.
4. Sets `Device.X_RDK_WanManager.Interface.%d.BaseInterfaceStatus` to `Up` or `Down`.

---

#### `CosaDmlGetLowerLayersInstanceInWanManager()`

#### Purpose

Reads `Device.X_RDK_WanManager.InterfaceNumberOfEntries`, then compares each `Device.X_RDK_WanManager.Interface.%d.Name` with the given name. Returns the matching instance, or `-1` if none matches. It does not check `BaseInterface`; the caller does that.

---

### Shared

#### `Gponmgr_eth_setParams()`

#### Purpose

Generic D-Bus parameter set helper. Sends a `setParameterValues` request to the specified CCSP component.

#### Inputs

| Parameter | Description |
|-----------|-------------|
| `pComponent` | CCSP component name |
| `pBus` | D-Bus path of the component |
| `pParamName` | Full TR-181 parameter path |
| `pParamVal` | Value string |
| `type` | CCSP parameter data type |
| `bCommitFlag` | Commit flag (0 or 1) |

---

## D-Bus Endpoints

### Standard Mode

| Component | D-Bus Name | D-Bus Path |
|-----------|-----------|-----------|
| WAN Manager | `eRT.com.cisco.spvtg.ccsp.wanmanager` | `/com/cisco/spvtg/ccsp/wanmanager` |
| ETH Manager | `eRT.com.cisco.spvtg.ccsp.ethagent` | `/com/cisco/spvtg/ccsp/ethagent` |

### WAN Unification Mode

| Component | D-Bus Name | D-Bus Path |
|-----------|-----------|-----------|
| WAN Manager | `eRT.com.cisco.spvtg.ccsp.wanmanager` | `/com/cisco/spvtg/ccsp/wanmanager` |

---

## Parameter Paths

### Standard Mode

| Parameter | Path |
|-----------|------|
| CPE interface name (hardcoded to instance 3) | `Device.X_RDK_WanManager.CPEInterface.3.Name` |
| ETH interface count | `Device.Ethernet.X_RDK_InterfaceNumberOfEntries` |
| ETH interface table | `Device.Ethernet.X_RDK_Interface.%d.` |
| ETH interface name | `Device.Ethernet.X_RDK_Interface.%d.Name` |
| ETH lower layers | `Device.Ethernet.X_RDK_Interface.%d.LowerLayers` |
| ETH enable | `Device.Ethernet.X_RDK_Interface.%d.Enable` |

### WAN Unification Mode

| Parameter | Path |
|-----------|------|
| WAN interface count | `Device.X_RDK_WanManager.InterfaceNumberOfEntries` |
| WAN interface name | `Device.X_RDK_WanManager.Interface.%d.Name` |
| WAN base interface status | `Device.X_RDK_WanManager.Interface.%d.BaseInterfaceStatus` |
| WAN base interface | `Device.X_RDK_WanManager.Interface.%d.BaseInterface` |

---

## Processing Flow

```mermaid
flowchart TD
    UP["Link SM: DOWN → UP<br/>gpon_config_veip_interface()"]
    REFRESH["GponHal_get_veip()<br/>(refresh VEIP data)"]
    MODE{"WAN_MANAGER_UNIFICATION_ENABLED?"}
    WAN_UP["CosaDmlGponSetPhyStatusForWanManager(Up)"]
    ETH_ADD["Gponmgr_eth_addInterface()"]
    ETH_EN["Gponmgr_eth_setEnableInterface(TRUE)"]

    DOWN["Link SM: UP → DOWN<br/>gpon_disable_veip_interface()"]
    MODE2{"WAN_MANAGER_UNIFICATION_ENABLED?"}
    WAN_DOWN["CosaDmlGponSetPhyStatusForWanManager(Down)"]
    ETH_DIS["Gponmgr_eth_setEnableInterface(FALSE)"]

    UP --> REFRESH
    REFRESH -->|"Failure: no change"| UP
    REFRESH -->|"Success"| MODE
    MODE -->|"Yes"| WAN_UP
    MODE -->|"No"| ETH_ADD
    ETH_ADD --> ETH_EN

    DOWN --> MODE2
    MODE2 -->|"Yes"| WAN_DOWN
    MODE2 -->|"No"| ETH_DIS
```

---

## Integration Points

### Dependencies

| Dependency | Purpose |
|------------|---------|
| `ccsp_message_bus.h` | D-Bus handle (`bus_handle`) for parameter set calls |
| WAN Manager | Interface status and instance lookup |
| ETH Manager | Ethernet interface provisioning (standard mode) |

### Consumers

| Consumer | Usage |
|----------|-------|
| `gponmgr_link_state_machine.c` | `gpon_config_veip_interface()` / `gpon_disable_veip_interface()` |

---

## Error Handling

| Error | Cause | Recovery |
|-------|-------|---------|
| WAN Manager query fails, or no WAN entry matches the VEIP name | WAN Manager not running, or no `Interface.%d.Name` match (`-1`) | Returns `ANSC_STATUS_FAILURE`. The Link SM stays in its current state and retries on the next tick. |
| `BaseInterface` does not match `LowerLayers` (unified mode) | Wrong WAN Manager configuration | Returns `ANSC_STATUS_FAILURE`. The status is not set. |
| ETH table row add fails (standard mode) | ETH Manager not running | Returns `ANSC_STATUS_FAILURE`. |
| D-Bus sets in `addInterface` and `setEnableInterface` | Set fails | Not checked. The Link SM proceeds. |
