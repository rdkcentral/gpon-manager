# GPON Manager Configuration Guide

GPON Manager is configured by one build flag, one JSON runtime config, one HAL schema, and the data model XML.

## 1. Deployment Mode

| Mode            | Build flag                        | WAN interface management                            |
| --------------- | --------------------------------- | --------------------------------------------------- |
| Standard        | _(not defined)_                   | ETH Manager (`Device.Ethernet.X_RDK_Interface.*`)   |
| WAN Unification | `WAN_MANAGER_UNIFICATION_ENABLED` | WAN Manager (`Device.X_RDK_WanManager.Interface.*`) |

The flag is set by the platform build (it is not set in `configure.ac`). It selects the config file, HAL schema, WAN interface path, and extra `PhysicalMedia` fields.

## 2. Files to Deploy

Only the files for the chosen mode are used.

| File                                   | Standard                                  | WAN Unification                                   |
| -------------------------------------- | ----------------------------------------- | ------------------------------------------------- |
| Runtime config (`/etc/rdk/conf/`)      | `config/gpon_manager_conf.json`           | `config/gpon_manager_wan_unify_conf.json`         |
| HAL schema (`/etc/rdk/schemas/`)       | `hal_schema/gpon_hal_schema.json`         | `hal_schema/gpon_wan_unify_hal_schema.json`       |
| Data model XML                         | `config/RdkGponManager.xml`               | `config/RdkGponManager.xml`                       |

Runtime config:

```json
{
  "hal_schema_path": "/etc/rdk/schemas/gpon_hal_schema.json",
  "server_port": 40100
}
```

| Key               | Description                                                                                         |
| ----------------- | --------------------------------------------------------------------------------------------------- |
| `hal_schema_path` | Schema used by the external JSON HAL client library. Its version must match the vendor HAL server. |
| `server_port`     | Port of the JSON HAL server (`40100` as shipped). Handled by the external JSON HAL library.         |

The XML is registered at startup through `RegisterCcspDataModel2()`.

## 3. Data Model

```text
Device.X_RDK_ONT.
├── PhysicalMedia.{i}.   (XML maxInstance 128; data store holds 2)
│   ├── module info, Status, RedundancyState, PonMode, bit rates
│   ├── RxPower. / TxPower.   (SignalLevel, writable Lower/Upper thresholds)
│   ├── Voltage. / Bias. / Temperature. / PerformanceThreshold.
│   └── Alarm.   (RDI, PEE, LOS, LOF, DACT, DIS, MIS, MEM, SUF, SF, SD, LCDG, TF, ROGUE)
├── Gtc.     FEC and HEC counters
├── Ploam.   OnuId, RegistrationState, counters, RegistrationTimers
├── Omci.    message counters
├── Gem.{i}. (data store holds 32)  PortId, TrafficType, EthernetFlow
├── Veip.{i}. (data store holds 2)  AdministrativeState, OperationalState, InterfaceName, EthernetFlow
└── TR69.    url, AssociatedTag
```

WAN Unification adds `Enable`, `Alias`, `LowerLayers` (writable) and `Upstream`, `LastChange` to `PhysicalMedia.{i}.`.

## 4. WAN / ETH Manager Parameters

Defined in `source/TR-181/middle_layer_src/gponmgr_dml_eth_iface.h`.

**WAN Unification** (GPON Manager reads the WAN interface list, matches the VEIP `InterfaceName`, checks `BaseInterface`, then writes the status):

| Parameter                                                  | Use                           |
| ---------------------------------------------------------- | ----------------------------- |
| `Device.X_RDK_WanManager.InterfaceNumberOfEntries`         | Read to enumerate interfaces  |
| `Device.X_RDK_WanManager.Interface.%d.Name`                | Read, matched to VEIP name    |
| `Device.X_RDK_WanManager.Interface.%d.BaseInterface`       | Read, compared to LowerLayers |
| `Device.X_RDK_WanManager.Interface.%d.BaseInterfaceStatus` | Written `Up`/`Down`           |

**Standard** (via ETH Manager):

| Parameter                                                                                    | Use                                                  |
| -------------------------------------------------------------------------------------------- | ---------------------------------------------------- |
| `Device.Ethernet.X_RDK_InterfaceNumberOfEntries`, `Device.Ethernet.X_RDK_Interface.%d.`      | Interface count and table                            |
| `Device.Ethernet.X_RDK_Interface.%d.Name` / `LowerLayers` / `Enable`                         | Set when the interface is added and enabled/disabled |
| `Device.X_RDK_WanManager.CPEInterface.3.Name`                                                | Set on interface add (instance `3` is hardcoded)     |

## 5. HAL Event Subscriptions

Subscribed with `onChange` by `GponMgr_subscribe_hal_events()` (`gponmgr_controller.c`).

| Event                                           | Callback                          |
| ----------------------------------------------- | --------------------------------- |
| `Device.X_RDK_ONT.PhysicalMedia.%ld.Status`     | `eventcb_PhysicalMediaStatus`     |
| `Device.X_RDK_ONT.PhysicalMedia.%ld.Alarm`      | `eventcb_PhysicalMediaAlarmsAll`  |
| `Device.X_RDK_ONT.Veip.%ld.AdministrativeState` | `eventcb_VeipAdministrativeState` |
| `Device.X_RDK_ONT.Veip.%ld.OperationalState`    | `eventcb_VeipOperationalState`    |
| `Device.X_RDK_ONT.Ploam.RegistrationState`      | `eventcb_PloamRegistrationState`  |

## 6. HAL Connection Flow

`GponHal_Init()` in `gponmgr_dml_hal.c`:

```mermaid
flowchart TD
    START["GponHal_Init()"]
    UNIFY{"WAN Unification?"}
    LAUNCH["Start json_hal_server_gpon<br/>with the wan_unify config"]
    INIT["json_hal_client_init()"]
    RUN["json_hal_client_run()"]
    CHECK{"Client connected?<br/>up to 10 checks, 1 s apart"}
    FAIL["Return failure"]
    OK["Return success"]

    START --> UNIFY
    UNIFY -->|"yes"| LAUNCH --> INIT
    UNIFY -->|"no"| INIT
    INIT -->|"error"| FAIL
    INIT -->|"ok"| RUN
    RUN -->|"error"| FAIL
    RUN -->|"ok"| CHECK
    CHECK -->|"yes"| OK
    CHECK -->|"no"| FAIL
```

## 7. Verify

```bash
cat /var/tmp/gponmanager.pid
dmcli eRT getv Device.X_RDK_ONT.PhysicalMedia.1.Status
dmcli eRT getv Device.X_RDK_ONT.Ploam.RegistrationState
```

`/tmp/GponMgrDml_Initialized` is created once initialisation completes.

## 8. Troubleshooting

| Symptom                                        | Cause / action                                                                                      |
| ---------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `Failed to initialise json hal client library` | Config or schema missing/invalid. Check the config file for your mode and `hal_schema_path`.        |
| `Failed to connect to the hal server`          | `json_hal_server_gpon` not running or wrong `server_port`.                                          |
| `Failed to subscribe to ...`                   | HAL subscription failed; no events will be received.                                                |
| Process exits at startup                       | `Cdm_Init` failed; see `Cdm_Init: <error>` on stderr.                                               |
| WAN interface not created                      | Link SM stays DOWN unless VEIP is `Unlock` + `veip_Up` and the Active PM has no LOS. Check values.  |

## 9. Adding a Data Model Parameter

1. `gponmgr_dml_hal_param.c`: add the `Map_hal_dml_*` mapping.
2. `gponmgr_dml_hal.c`: fetch it in the matching `GponHal_get_*`.
3. `gponmgr_dml_func.c`: add the `Get/SetParam*Value` accessor.
4. `config/RdkGponManager.xml`: declare the parameter.
5. `gponmgr_dml_data.h`: add the field to the data store struct.
