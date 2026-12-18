# GPON Manager

## Overview

GPON Manager (`gpon-manager`) is an RDK-B software component that manages the lifecycle, monitoring, and configuration of a GPON (Gigabit Passive Optical Network) Optical Network Terminal (ONT) device.

It exposes the TR-181 data model subtree `Device.X_RDK_ONT.*` to the platform and communicates with the underlying ONT vendor firmware through a hardware abstraction layer (HAL) that uses JSON messages via the `json_hal_client` library.

GPON Manager runs as a background daemon process and is responsible for:

- Initialising and maintaining connection to the JSON HAL server.
- Fetching and caching ONT device state (physical media, GEM ports, VEIP, GTC, PLOAM, OMCI, TR-69).
- Subscribing to hardware event notifications and propagating state changes to the data model.
- Running a per-VEIP link state machine that controls WAN interface lifecycle.
- Integrating with WAN Manager and ETH Manager for upstream interface management.

---

## Documentation

### Architecture

- [architecture/component-diagram.md](architecture/component-diagram.md)

### Components

- [components/controller.md](components/controller.md)
- [components/link-state-machine.md](components/link-state-machine.md)
- [components/data-model-layer.md](components/data-model-layer.md)
- [components/hal-abstraction.md](components/hal-abstraction.md)
- [components/eth-iface.md](components/eth-iface.md)
- [components/ssp.md](components/ssp.md)

### Configuration

- [configuration-guide.md](configuration-guide.md)

---

## Source layout

```text
source/GponManager/                     SSP, controller, Link SM (per-VEIP state machine)
source/TR-181/include/                  gpon_apis.h
source/TR-181/middle_layer_src/         data model handlers, data store, JSON HAL client, ETH/WAN interface calls
config/                                 RdkGponManager.xml, gpon_manager_conf.json, gpon_manager_wan_unify_conf.json
hal_schema/                             JSON HAL schemas and example messages
docs/                                   this documentation
```

---

## Interfaces

| Interface / Mechanism | Purpose                                                      | How GPON Manager uses it |
| --------------------- | ------------------------------------------------------------ | ------------------------ |
| Message Bus (CCSP)    | Communication with other RDK-B components                    | Registers as `com.cisco.spvtg.ccsp.gponmanager` and exposes `Device.X_RDK_ONT.*` for data model get/set. |
| JSON HAL (`json_hal_client`) | Access to the ONT vendor firmware                     | Connects to `json_hal_server_gpon`, reads the ONT objects at start-up, subscribes to `onChange` events (PhysicalMedia status and alarms, VEIP administrative and operational state, PLOAM registration state), and writes the PhysicalMedia thresholds and VEIP ingress settings. |
| WAN Manager (D-Bus)   | WAN link status (WAN Manager Unification builds)             | The Link SM finds the `Device.X_RDK_WanManager.Interface.{i}` entry for the VEIP and sets its `BaseInterfaceStatus` to `Up` or `Down`. |
| ETH Manager (D-Bus)   | Ethernet interface creation (standard builds)                | The Link SM adds a `Device.Ethernet.X_RDK_Interface.{i}` entry for the VEIP and enables or disables it. It also sets the WAN Manager CPE interface name. |

---

For system architecture, component internals, and data flow details, see [architecture/component-diagram.md](architecture/component-diagram.md).
