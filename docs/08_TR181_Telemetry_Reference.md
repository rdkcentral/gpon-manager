# 08 — GPON Manager TR-181 & Telemetry Reference

**Document:** 08 | **Version:** 1.3 | **Date:** October 29, 2026 | **Component:** RDK GPON Manager (`rdkgponmanager`)

> An HTML version of this document with the same content, styled for printing, is in [08_TR181_Telemetry_Reference.html](08_TR181_Telemetry_Reference.html).

## Table of Contents

1. [TR-181 Data Model Parameters](#1-tr-181-data-model-parameters)
   1. [Model Scope and Structure](#10-model-scope-and-structure)
   2. [`Device.XPON` (BBF TR-181 2.21) — Supported Parameters](#11-devicexpon-bbf-tr-181-221--supported-parameters)
      1. [XPON Root, ONU & EthernetUNI](#111-xpon-root-onu--ethernetuni)
      2. [ANI](#112-ani)
      3. [ANI.TC — ONU Activation](#113-anitc--onu-activation)
      4. [ANI.TC — Performance Monitoring (PHY / GEM / PLOAM / OMCI)](#114-anitc--performance-monitoring-phy--gem--ploam--omci)
      5. [ANI.TC — GEM Ports](#115-anitc--gem-ports)
      6. [ANI.TC — Performance Thresholds](#116-anitc--performance-thresholds)
      7. [ANI.TC — Alarms](#117-anitc--alarms)
      8. [ANI.Transceiver](#118-anitransceiver)
   3. [`Device.X_RDK_ONT` — RDK Extensions](#12-devicex_rdk_ont--rdk-extensions)
      1. [PhysicalMedia — Module & Interface](#121-physicalmedia--module--interface)
      2. [PhysicalMedia — Optical Power Thresholds](#122-physicalmedia--optical-power-thresholds)
      3. [GTC Counters](#123-gtc-counters)
      4. [PLOAM](#124-ploam)
      5. [GEM Port Ethernet Flow (VLAN Classification)](#125-gem-port-ethernet-flow-vlan-classification)
      6. [VEIP Ethernet Flow (VLAN Classification)](#126-veip-ethernet-flow-vlan-classification)
      7. [TR-069 Management (OMCI)](#127-tr-069-management-omci)
2. [Telemetry Events (T2)](#2-telemetry-events-t2)
   1. [ONU Activation (PLOAM) Events](#21-onu-activation-ploam-events)
   2. [Interface Link Events](#22-interface-link-events)
   3. [PhysicalMedia Alarms (G.984.3 / G.987.3)](#23-physicalmedia-alarms-g9843--g9873)
   4. [System Lifecycle Events](#24-system-lifecycle-events)
   5. [Error Events](#25-error-events)
   6. [ONU State → Event Mapping](#26-onu-state--event-mapping)
      1. [Standards Overview](#261-standards-overview)
      2. [GPON (G.984.3) — States](#262-gpon-g9843--states)
      3. [GPON (G.984.3) — Transitions](#263-gpon-g9843--transitions)
      4. [XGS-PON (G.9807.1) — States](#264-xgs-pon-g98071--states)
      5. [XGS-PON (G.9807.1) — Transitions](#265-xgs-pon-g98071--transitions)
      6. [Pairs Not Defined by the Standards](#266-pairs-not-defined-by-the-standards)
      7. [Common Sequences](#267-common-sequences)
   7. [Value Formats & Duplicate Suppression](#27-value-formats--duplicate-suppression)
   8. [Priority Definitions](#28-priority-definitions)
   9. [Summary Statistics](#29-summary-statistics)
- [Appendix A. Unsupported `Device.XPON` Parameters](#appendix-a-unsupported-devicexpon-parameters)
- [Appendix B. `Device.XPON` ↔ `Device.X_RDK_ONT` Mapping](#appendix-b-devicexpon--devicex_rdk_ont-mapping)
  - [B.1 Supported `Device.XPON` → `Device.X_RDK_ONT`](#b1-supported-devicexpon--devicex_rdk_ont)
  - [B.2 Unsupported `Device.XPON` Source Gaps](#b2-unsupported-devicexpon-source-gaps)
- [References](#references)

## 1. TR-181 Data Model Parameters

GPON Manager exposes the standard BBF `Device.XPON` model and the RDK `Device.X_RDK_ONT` model. Both are filled from the same in-memory DML structure (`GPON_DML_DATA`), which the JSON-HAL client keeps up to date from HAL push events and on-demand reads.

> **Precedence:** `Device.XPON` is the primary model (§1.1). `Device.X_RDK_ONT` is listed only as an extension (§1.2), with the 37 parameters that have no equivalent anywhere in BBF TR-181 2.21 `Device.XPON`. The other 58 `X_RDK_ONT` parameters carry the same data as a supported `Device.XPON` parameter and are listed in Appendix B only. New integrations should use `Device.XPON` wherever it has the data.

> **Legend:** Read-Only = Green   Read/Write = Red   Table = Dynamic table (`{i}`) populated as the HAL reports instances

### 1.0 Model Scope and Structure

The scoped inventory contains 135 `Device.XPON` parameter definitions and 95 `Device.X_RDK_ONT` definitions (90 without `WAN_MANAGER_UNIFICATION_ENABLED`). These are definition counts, not runtime instance counts.

| RDK structure | BBF structure | Important difference |
|---|---|---|
| `PhysicalMedia.{i}` | `ONU.{i}.ANI.{i}` and `ANI.{i}.Transceiver.{i}` | One RDK row is split between ANI control/state and transceiver identity/measurements. RDK and BBF instance numbers are independent. |
| `PerformanceThreshold` / `Alarm` | `ANI.{i}.TC.PerformanceThresholds` / `TC.Alarms` | Alarm ownership moves to the ANI TC layer; mapped `Active`/`Inactive` values become booleans. |
| `Gtc`, `Ploam`, `Omci` singletons | Per-ANI TC PM and ONUActivation objects | BBF makes ANI ownership and counter scope explicit. |
| `Gem.{i}` | `ANI.{i}.TC.GEM.Port.{i}` | BBF separates direction, port type and per-port PM counters; RDK `TrafficType` is not a complete replacement for all three. |
| `Veip.{i}` | `ONU.{i}.EthernetUNI.{i}` | VEIP administration and interface state feed the BBF UNI, but the source fields are not automatically equivalent. |
| VLAN flows, TR-69, optical thresholds, redundancy and timers | No direct `Device.XPON` equivalent | These remain RDK-specific extensions where supported. |

Mapping rules:

1. Establish ONU, ANI, transceiver, GEM-port and EthernetUNI instance association before mapping the flatter RDK tree.
2. Convert alarm and enum values explicitly; RDK numeric enum codes are not BBF values.
3. Preserve BBF counter scope, type and reset behavior. Widening a 32-bit RDK counter does not recover prior wraps.
4. Verify units, signedness, string lengths, invalid-value sentinels and ambiguous HEC/module mappings before treating a source as exact.
5. Keep RDK-only data as extensions rather than forcing it into an unrelated BBF path.

### 1.1 `Device.XPON` (BBF TR-181 2.21) — Supported Parameters

The `GponMgrXponRbus_Init()` wrapper in `source/TR-181/rbus/gponmgr_xpon_rbus.c` opens the RBUS handle, then `GponMgrXponTr181_Init()` in `source/TR-181/rbus/tr181/gponmgr_xpon_tr181.c` registers only the 89 supported BBF 2.21 `Device.XPON` parameters listed below. The 46 unsupported parameters are intentionally not registered and are listed in Appendix A. The *X_RDK_ONT Equivalent* column names the backing RDK parameter; the full mapping is in Appendix B.

> **Data sources:** each description ends with **Source:**, which says where the value is read: *HAL* (`Device.X_RDK_ONT.*` through the JSON-HAL client, cached per table for `XPON_CACHE_TTL_SEC`, default 10 s), *Linux sysfs* (`/sys/class/net/<if>/statistics/*`, read on every get), the *JSON-HAL client connection state*, a *constant* in GPON Manager, or a value *computed by GPON Manager* from HAL data.

> **Value deviation:** `TC.GEM.Port.{i}.Direction` reports `unidirectional` (not in the BBF enumeration) for a Unidirectional GEM port, because the HAL gives no direction.
>
> **Read-only deviations:** `ONU.{i}.Enable`, `ANI.{i}.Enable`, `EthernetUNI.{i}.Alias`, `EthernetUNI.{i}.Description`, `EthernetUNI.{i}.LowerLayers` and `ANI.{i}.Alias` are writable in BBF but read-only here; a set returns `RBUS_ERROR_NOT_WRITABLE`.

> **Instances:** only `ONU.1` and `ANI.1` exist. `EthernetUNI.{i}`, `ANI.1.Transceiver.{i}` and `TC.GEM.Port.{i}` follow the populated `Veip`, `PhysicalMedia` and `Gem` rows. ANI-level PhysicalMedia fields need exactly one active PhysicalMedia row. Values are passed through without unit conversion (BBF units: power 0.1 dBm, voltage mV, bias µA, bit rate kbps), except temperature: the HAL reports 0.1 °C and it is converted to whole °C.

#### 1.1.1 XPON Root, ONU & EthernetUNI

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 1 | `Device.XPON.ONUNumberOfEntries` | Number of entries in the `ONU` table. *Always 1.* **Source:** constant in GPON Manager. | `constant` | unsignedInt | Read-Only |
| 2 | `Device.XPON.ONU.{i}.SoftwareImageNumberOfEntries` | Number of entries in the `SoftwareImage` table. *Always 0 — no software-image rows are registered.* **Source:** constant in GPON Manager. | `constant` | unsignedInt | Read-Only |
| 3 | `Device.XPON.ONU.{i}.EthernetUNINumberOfEntries` | Number of entries in the `EthernetUNI` table. *Number of populated `Veip.{i}` rows.* **Source:** HAL — number of `Device.X_RDK_ONT.Veip.{i}` rows. | `Veip table` | unsignedInt | Read-Only |
| 4 | `Device.XPON.ONU.{i}.ANINumberOfEntries` | Number of entries in the `ANI` table. *Always 1.* **Source:** constant in GPON Manager. | `constant` | unsignedInt | Read-Only |
| 5 | `Device.XPON.ONU.{i}.Enable` | Enables or disables this ONU. *Read-only in GPON Manager (BBF: Read/Write): `true` while the JSON-HAL client is connected to the vendor HAL server, otherwise `false`. A set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** JSON-HAL client connection state (`json_hal_is_client_connected()`). | `JSON-HAL client` | boolean | Read-Only |
| 6 | `Device.XPON.ONU.{i}.Name` | The textual name of the ONU as assigned by the CPE. *Always `ONU<i>`.* **Source:** constant in GPON Manager. | `constant` | string | Read-Only |
| 7 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Enable` | Indicates whether this interface is enabled or not. *Unlock* → true, *Lock* → false. **Telemetry:** Every change of the backing OMCI AdministrativeState raises `XPON_INTF_ADMIN_LOCK` / `_UNLOCK` (§2.2). **Source:** HAL `Device.X_RDK_ONT.Veip.{i}.AdministrativeState`. | `Veip.{i}.AdministrativeState` | boolean | Read-Only |
| 8 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Status` | The current operational state of the interface. *Same enumeration.* **Telemetry:** *Up*/*Down* drives the VEIP link state machine and the `XPON_INTF_LINK_*` / `XPON_PHY_STATUS_*` events (§2.2). **Source:** HAL `Device.X_RDK_ONT.Veip.{i}.OperationalState`. | `Veip.{i}.OperationalState` | string | Read-Only |
| 9 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Name` | The textual name of the interface as assigned by the CPE. *Get fails if longer than 64 characters.* **Telemetry:** Carried as `Interface=<name>` in `XPON_INTF_LINK_*` (§2.2). **Source:** HAL `Device.X_RDK_ONT.Veip.{i}.InterfaceName`. | `Veip.{i}.InterfaceName` | string | Read-Only |
| 10 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.ANIs` | References all associated ANI interfaces. *Always `Device.XPON.ONU.1.ANI.1`.* **Source:** constant in GPON Manager. | `constant` | `list<string>` | Read-Only |
| 11 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainID` | String to identify the associated service in the ONU management domain to the TR-181 management domain. *Formatted as `(VEIP,<MeId>)`.* **Source:** HAL `Device.X_RDK_ONT.Veip.{i}.MeId`. | `Veip.{i}.MeId` | string | Read-Only |
| 12 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainName` | String that provides an additional way to identify the associated service to the TR-181 management domain. **Source:** HAL `Device.X_RDK_ONT.Veip.{i}.InterDomainName`. | `Veip.{i}.InterDomainName` | string | Read-Only |
| 13 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Alias` | Unique, non-volatile alias for this instance. *`cpe-` + upper-case `Veip.{i}.InterfaceName`; `cpe-VEIP<i>` if the name is empty. Get fails if longer than 64 characters. Read-only (BBF: Read/Write). A set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** computed by GPON Manager from HAL `Device.X_RDK_ONT.Veip.{i}.InterfaceName`. | `Veip.{i}.InterfaceName` | _AliasCWMP | Read-Only |
| 14 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Description` | A user-friendly description of the interface. *`GPON VEIP WAN interface <Alias>`. Read-only (BBF: Read/Write). A set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** computed by GPON Manager from `Alias` (HAL `Device.X_RDK_ONT.Veip.{i}.InterfaceName`). | `Veip.{i}.InterfaceName` | string | Read-Only |
| 15 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.LastChange` | The accumulated time in seconds since the interface entered its current operational state. *Seconds since `Status` last changed, or since the row was created. Starts again from 0 when GPON Manager restarts.* **Source:** computed by GPON Manager: a `CLOCK_MONOTONIC` timestamp is taken whenever HAL `Device.X_RDK_ONT.Veip.{i}.OperationalState` changes (poll or push event). | `Veip.{i}.OperationalState` | unsignedInt | Read-Only |
| 16 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.LowerLayers` | Comma-separated list of references to the interface objects stacked immediately below this one. *Always empty: BBF expects `LowerLayers` not to be used for EthernetUNI. Read-only (BBF: Read/Write). A set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** constant in GPON Manager. | `constant` | `list<string>` | Read-Only |
| 17 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Upstream` | Indicates whether the interface points towards the Internet (`true`) or towards End Devices (`false`). *Always `true`: the VEIP is the gateway WAN interface.* **Source:** constant in GPON Manager. | `constant` | boolean | Read-Only |
| 18 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesSent` | The total number of bytes transmitted out of the interface, including framing characters. *Read from the VEIP Linux network interface. Linux counters exclude the Ethernet preamble and FCS, so values are slightly lower than a framing-inclusive count.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_bytes`. | `sysfs` | StatsCounter64 | Read-Only |
| 19 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesReceived` | The total number of bytes received on the interface, including framing characters. *Read from the VEIP Linux network interface. Linux counters exclude the Ethernet preamble and FCS, so values are slightly lower than a framing-inclusive count.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_bytes`. | `sysfs` | StatsCounter64 | Read-Only |
| 20 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsSent` | The total number of packets transmitted out of the interface. *Read from the VEIP Linux network interface.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_packets`. | `sysfs` | StatsCounter64 | Read-Only |
| 21 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsReceived` | The total number of packets received on the interface. *Read from the VEIP Linux network interface.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_packets`. | `sysfs` | StatsCounter64 | Read-Only |
| 22 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsSent` | The total number of outbound packets that could not be transmitted because of errors. *Read from the VEIP Linux network interface; truncated to 32 bits, so it wraps.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_errors`. | `sysfs` | StatsCounter32 | Read-Only |
| 23 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsReceived` | The total number of inbound packets that contained errors preventing them from being delivered to a higher-layer protocol. *Read from the VEIP Linux network interface; truncated to 32 bits, so it wraps.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_errors`. | `sysfs` | StatsCounter32 | Read-Only |
| 24 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsSent` | The total number of outbound packets which were chosen to be discarded even though no errors had been detected to prevent their being transmitted. *Read from the VEIP Linux network interface; truncated to 32 bits, so it wraps.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_dropped`. | `sysfs` | StatsCounter32 | Read-Only |
| 25 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsReceived` | The total number of inbound packets which were chosen to be discarded even though no errors had been detected to prevent their being delivered. *Read from the VEIP Linux network interface; truncated to 32 bits, so it wraps.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_dropped`. | `sysfs` | StatsCounter32 | Read-Only |
| 26 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.MulticastPacketsReceived` | The total number of received packets, delivered by this layer to a higher layer, which were addressed to a multicast address at this layer. *Read from the VEIP Linux network interface.* **Source:** Linux sysfs `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/multicast`. | `sysfs` | StatsCounter64 | Read-Only |

#### 1.1.2 ANI

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 27 | `Device.XPON.ONU.{i}.ANI.{i}.Enable` | Enables or disables the interface. If disabled, the device should force the ONU state of this ANI to O1 (Initial state). *Read-only in GPON Manager (BBF: R/W) because writing false would switch the PON link off; a set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Enable`. | `PhysicalMedia.{i}.Enable` | boolean | Read-Only |
| 28 | `Device.XPON.ONU.{i}.ANI.{i}.Status` | The current operational state of the interface. *Uses the uniquely active PhysicalMedia row.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Status`. | `PhysicalMedia.{i}.Status` | string | Read-Only |
| 29 | `Device.XPON.ONU.{i}.ANI.{i}.Alias` | Unique, non-volatile alias for this instance. *Read-only in GPON Manager (BBF: writeOnceReadOnly); a set returns `RBUS_ERROR_NOT_WRITABLE`.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alias`. | `PhysicalMedia.{i}.Alias` | _AliasCWMP | Read-Only |
| 30 | `Device.XPON.ONU.{i}.ANI.{i}.LastChange` | The accumulated time in seconds since the interface entered its current operational state. *Seconds since `Status` last changed, or since the row was created. Starts again from 0 when GPON Manager restarts.* **Source:** computed by GPON Manager: a `CLOCK_MONOTONIC` timestamp is taken whenever HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Status` changes (push event or poll). The HAL `PhysicalMedia.{i}.LastChange` value is not used. | `PhysicalMedia.{i}.Status` | unsignedInt | Read-Only |
| 31 | `Device.XPON.ONU.{i}.ANI.{i}.TransceiverNumberOfEntries` | Number of entries in the `Transceiver` table. *Number of populated PhysicalMedia rows.* **Source:** HAL — number of `Device.X_RDK_ONT.PhysicalMedia.{i}` rows. | `PhysicalMedia table` | unsignedInt | Read-Only |
| 32 | `Device.XPON.ONU.{i}.ANI.{i}.Name` | The textual name of the ANI entry as assigned by the CPE. *Always `ANI<i>`.* **Source:** constant in GPON Manager. | `constant` | string | Read-Only |
| 33 | `Device.XPON.ONU.{i}.ANI.{i}.PONMode` | PON mode, defines the detected or configured PON mode of the ANI. *Same mapping as `Transceiver.{i}.PONMode`, from the uniquely active PhysicalMedia row; `Unknown` if there is no unique active row or the HAL reports `PonModeValid` = false.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.PonMode` / `PonModeValid`. | `PhysicalMedia.{i}.PonMode` | string | Read-Only |
| 34 | `Device.XPON.ONU.{i}.ANI.{i}.SFPReferenceList` | Small-form Factor Pluggable (SFP) entries associated with this interface. *Always empty: `Device.SFPs.SFPCage.{i}` is not implemented on this platform.* **Source:** constant in GPON Manager. | `constant` | `list<string>` | Read-Only |

#### 1.1.3 ANI.TC — ONU Activation

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 35 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUState` | ONU activation state. *O1–O9 (the BBF combined O2-3* value is never reported). **Telemetry:** Every change raises `XPON_ONU_STATE_CHANGE` (`From=O<a>,To=O<b>`). Milestone transitions (leaving O1, falling back to O1, entering O6/O7, leaving O7, entering/leaving O5) also raise the specific `XPON_ONU_*` events (§2.1, mapping in §2.6). **Source:** HAL `Device.X_RDK_ONT.Ploam.RegistrationState`. | `Ploam.RegistrationState` | string | Read-Only |
| 36 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.VendorID` | Identifies the vendor of the ONU. *Get fails if longer than 4 characters.* **Source:** HAL `Device.X_RDK_ONT.Ploam.VendorId`. | `Ploam.VendorId` | string | Read-Only |
| 37 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.SerialNumber` | Represents the combination of the Vendor-ID and the Vendor-specific serial number (VSSN). *Get fails if not a valid 12-character (or 16 hex digit) serial.* **Source:** HAL `Device.X_RDK_ONT.Ploam.SerialNumber`. | `Ploam.SerialNumber` | string | Read-Only |
| 38 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUID` | Identifier that the OLT assigns to this ANI during the activation. **Source:** HAL `Device.X_RDK_ONT.Ploam.OnuId`. | `Ploam.OnuId` | unsignedInt | Read-Only |

#### 1.1.4 ANI.TC — Performance Monitoring (PHY / GEM / PLOAM / OMCI)

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 39 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECBytes` | The number of bytes that were corrected by the FEC function. **Source:** HAL `Device.X_RDK_ONT.Gtc.CorrectedFecBytes`. | `Gtc.CorrectedFecBytes` | StatsCounter64 | Read-Only |
| 40 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECCodewords` | Count of FEC codewords that contained errors but were corrected by the FEC function. **Source:** HAL `Device.X_RDK_ONT.Gtc.CorrectedFecCodeWords`. | `Gtc.CorrectedFecCodeWords` | StatsCounter64 | Read-Only |
| 41 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.UncorrectableFECCodewords` | Count of FEC codewords that contained errors and could not be corrected by the FEC function. **Source:** HAL `Device.X_RDK_ONT.Gtc.UnCorrectedFecCodeWords`. | `Gtc.UnCorrectedFecCodeWords` | StatsCounter64 | Read-Only |
| 42 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.TotalFECCodewords` | Count of total received FEC codewords. **Source:** HAL `Device.X_RDK_ONT.Gtc.TotalFecCodeWords`. | `Gtc.TotalFecCodeWords` | StatsCounter64 | Read-Only |
| 43 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.PSBdHECErrorCount` | HEC error in any of the fields of PSBd. **Source:** HAL `Device.X_RDK_ONT.Gtc.PSBdHecErrors`. | `Gtc.PSBdHecErrors` | StatsCounter32 | Read-Only |
| 44 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.HeaderHECErrorCount` | HEC errors received in the DS XGTC or FS header. *Mapping is a best match; see [09](09_XPON_TR181_BestMatch_Deviations.md).* **Source:** HAL `Device.X_RDK_ONT.Gtc.HecErrorCount`. | `Gtc.HecErrorCount` | StatsCounter32 | Read-Only |
| 45 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FrameHeaderHECErrors` | XGEM frame header HEC errors. Number of events involving loss of XGEM channel delineation. *Mapping is a best match; see [09](09_XPON_TR181_BestMatch_Deviations.md).* **Source:** HAL `Device.X_RDK_ONT.Gtc.FrameHecErrors`. | `Gtc.FrameHecErrors` | StatsCounter32 | Read-Only |
| 46 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesSent` | Total number of (X)GEM frames transmitted. *Sum over all GEM ports.* **Source:** computed by GPON Manager as Σ HAL `Device.X_RDK_ONT.Gem.{i}.TransmittedFrames`. | `Σ Gem.{i}.TransmittedFrames` | StatsCounter64 | Read-Only |
| 47 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesReceived` | Total number of (X)GEM frames received. *Sum over all GEM ports.* **Source:** computed by GPON Manager as Σ HAL `Device.X_RDK_ONT.Gem.{i}.ReceivedFrames`. | `Σ Gem.{i}.ReceivedFrames` | StatsCounter64 | Read-Only |
| 48 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.MICErrors` | PLOAM MIC errors. Counter of received PLOAM messages with MIC errors. **Source:** HAL `Device.X_RDK_ONT.Ploam.MicErrors`. | `Ploam.MicErrors` | StatsCounter32 | Read-Only |
| 49 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.DownstreamMessageCount` | Downstream PLOAM message count. Count of PLOAM messages sent by OLT, received by ONU, either broadcast or directed to the specific ONU-ID. **Source:** HAL `Device.X_RDK_ONT.Ploam.RxMessageCount`. | `Ploam.RxMessageCount` | StatsCounter64 | Read-Only |
| 50 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.UpstreamMessageCount` | Upstream PLOAM message count. Count of messages (other than Acknowledgement) sent by ONU to OLT. **Source:** HAL `Device.X_RDK_ONT.Ploam.TxMessageCount`. | `Ploam.TxMessageCount` | StatsCounter64 | Read-Only |
| 51 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.BaselineMessagesReceived` | OMCI baseline message count. **Source:** HAL `Device.X_RDK_ONT.Omci.RxBaseLineMessageCountValid`. | `Omci.RxBaseLineMessageCountValid` | StatsCounter64 | Read-Only |
| 52 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.ExtendedMessagesReceived` | OMCI extended message count. **Source:** HAL `Device.X_RDK_ONT.Omci.RxExtendedMessageCountValid`. | `Omci.RxExtendedMessageCountValid` | StatsCounter64 | Read-Only |
| 53 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.MICErrors` | Count of received OMCI messages with MIC errors. **Source:** HAL `Device.X_RDK_ONT.Omci.MicErrors`. | `Omci.MicErrors` | StatsCounter32 | Read-Only |

#### 1.1.5 ANI.TC — GEM Ports

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 54 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.PortNumberOfEntries` | Number of entries in the `Port` table. *Number of populated `Gem.{i}` rows.* **Source:** HAL — number of `Device.X_RDK_ONT.Gem.{i}` rows. | `Gem table` | unsignedInt | Read-Only |
| 55 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortID` | Identifies a GEM port. **Source:** HAL `Device.X_RDK_ONT.Gem.{i}.PortId`. | `Gem.{i}.PortId` | unsignedInt | Read-Only |
| 56 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.Direction` | Type of connection this GEM port is used for. *`bidirectional` for a Bidirectional port, `unidirectional` for a Unidirectional port. `unidirectional` is not a BBF value: the HAL does not say which way the port carries traffic, so `UNI-to-ANI` / `ANI-to-UNI` are never reported.* **Source:** HAL `Device.X_RDK_ONT.Gem.{i}.TrafficType`. | `Gem.{i}.TrafficType` | string | Read-Only |
| 57 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortType` | GEM port type. *`unicast` for a Bidirectional port, `multicast` for a Unidirectional (downstream-only) port; `broadcast` is never reported. Heuristic: the RDK HAL schema has no port-type field. A future HAL extension `Device.X_RDK_ONT.Gem.{i}.Type` (Unicast/Multicast/Broadcast, already available in vendor stacks such as Broadcom) would allow a direct mapping.* **Source:** HAL `Device.X_RDK_ONT.Gem.{i}.TrafficType`. | `Gem.{i}.TrafficType` | string | Read-Only |
| 58 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesSent` | (X)GEM frames transmitted by this (X)GEM port. **Source:** HAL `Device.X_RDK_ONT.Gem.{i}.TransmittedFrames`. | `Gem.{i}.TransmittedFrames` | StatsCounter64 | Read-Only |
| 59 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesReceived` | (X)GEM frames received by this (X)GEM port. **Source:** HAL `Device.X_RDK_ONT.Gem.{i}.ReceivedFrames`. | `Gem.{i}.ReceivedFrames` | StatsCounter64 | Read-Only |

#### 1.1.6 ANI.TC — Performance Thresholds

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 60 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalFail` | Signal fail (SF) threshold. This parameter specifies the downstream bit error rate (BER) threshold to detect the SF alarm. **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.PerformanceThreshold.SignalFail`. | `PhysicalMedia.{i}.PerformanceThreshold.SignalFail` | unsignedInt | Read-Only |
| 61 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalDegrade` | Signal degrade (SD) threshold. This parameter specifies the downstream BER threshold to detect the SD alarm. **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.PerformanceThreshold.SignalDegrade`. | `PhysicalMedia.{i}.PerformanceThreshold.SignalDegrade` | unsignedInt | Read-Only |

#### 1.1.7 ANI.TC — Alarms

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 62 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOS` | Loss of signal. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_LOS` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LOS`. | `PhysicalMedia.{i}.Alarm.LOS` | boolean | Read-Only |
| 63 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOF` | Loss of frame. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_LOF` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LOF`. | `PhysicalMedia.{i}.Alarm.LOF` | boolean | Read-Only |
| 64 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SF` | Signal failed. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_SF` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SF`. | `PhysicalMedia.{i}.Alarm.SF` | boolean | Read-Only |
| 65 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SD` | Signal degraded. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_SD` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SD`. | `PhysicalMedia.{i}.Alarm.SD` | boolean | Read-Only |
| 66 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LCDG` | Loss of GEM channel delineation. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_LCDG` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LCDG`. | `PhysicalMedia.{i}.Alarm.LCDG` | boolean | Read-Only |
| 67 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.TF` | Transmitter failure. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_TF` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.TF`. | `PhysicalMedia.{i}.Alarm.TF` | boolean | Read-Only |
| 68 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SUF` | Start-up failure. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_SUF` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SUF`. | `PhysicalMedia.{i}.Alarm.SUF` | boolean | Read-Only |
| 69 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MEM` | Message error message. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_MEM` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.MEM`. | `PhysicalMedia.{i}.Alarm.MEM` | boolean | Read-Only |
| 70 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DACT` | Deactivate ONU-ID. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_DACT` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.DACT`. | `PhysicalMedia.{i}.Alarm.DACT` | boolean | Read-Only |
| 71 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DIS` | Disabled ONU. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_DIS` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.DIS`. | `PhysicalMedia.{i}.Alarm.DIS` | boolean | Read-Only |
| 72 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MIS` | Link mismatching. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_MIS` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.MIS`. | `PhysicalMedia.{i}.Alarm.MIS` | boolean | Read-Only |
| 73 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.PEE` | When the ONU receives a PEE message. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_PEE` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.PEE`. | `PhysicalMedia.{i}.Alarm.PEE` | boolean | Read-Only |
| 74 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.RDI` | Remote defect indication. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_RDI` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.RDI`. | `PhysicalMedia.{i}.Alarm.RDI` | boolean | Read-Only |
| 75 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.ROGUE` | The ANI behaves rogue: it is not transmitting in a manner consistent with parameters specified in the ITU-T PON standards. *Active* → true. **Telemetry:** Every edge raises `XPON_ALARM_ROGUE` (§2.3). **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.ROGUE`. | `PhysicalMedia.{i}.Alarm.ROGUE` | boolean | Read-Only |

#### 1.1.8 ANI.Transceiver

| # | TR-181 Parameter | Description | X_RDK_ONT Equivalent | Data Type | Access |
|---|---|---|---|---|---|
| 76 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.ID` | The ID as assigned by the CPE to this Transceiver entry. **Source:** GPON Manager — zero-based HAL PhysicalMedia slot. | `PhysicalMedia row index` | unsignedInt | Read-Only |
| 77 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Identifier` | Transceiver type as an SFF-8024 Table 4-1 identifier. *`3` (SFP/SFP+/SFP28) when the module cage is SFP; get rejected for BoB (bond-on-board), which has no pluggable-module identifier.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Cage`. | `PhysicalMedia.{i}.Cage` | unsignedInt | Read-Only |
| 78 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorName` | Vendor name. **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleVendor`. | `PhysicalMedia.{i}.ModuleVendor` | string | Read-Only |
| 79 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorPartNumber` | Vendor part number. *Best-match mapping: the HAL field is the optical module name; BBF expects the SFF-8472 "Vendor PN".* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleName`. | `PhysicalMedia.{i}.ModuleName` | string | Read-Only |
| 80 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorRevision` | Vendor revision. *Best-match mapping: the HAL field is the module hardware version; BBF expects the SFF-8472 "Vendor rev".* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleVersion`. | `PhysicalMedia.{i}.ModuleVersion` | string | Read-Only |
| 81 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.PONMode` | PON mode, reports the PON mode of the transceiver. *Mapped to G-PON*, *XG-PON*, *NG-PON2*, *XGS-PON*. **Telemetry:** An EPON module raises `XPON_SYSTEM_HAL_WRONG_PON_MODE` (§2.4). *`Unknown` when the HAL reports `PonModeValid` = false.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.PonMode`. | `PhysicalMedia.{i}.PonMode` | string | Read-Only |
| 82 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Connector` | Connector type. **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Connector`. | `PhysicalMedia.{i}.Connector` | string | Read-Only |
| 83 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateDownstream` | Nominal data rate downstream in kbps. *Passed through without unit conversion.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.NominalBitRateDownstream`. | `PhysicalMedia.{i}.NominalBitRateDownstream` | unsignedInt | Read-Only |
| 84 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateUpstream` | Nominal data rate upstream in kbps. *Passed through without unit conversion.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.NominalBitRateUpstream`. | `PhysicalMedia.{i}.NominalBitRateUpstream` | unsignedInt | Read-Only |
| 85 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.RxPower` | Measured RX power in 0.1 dBm. *Passed through without unit conversion.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.RxPower.SignalLevel`. | `PhysicalMedia.{i}.RxPower.SignalLevel` | int | Read-Only |
| 86 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.TxPower` | Measured TX power in 0.1 dBm. *Passed through without unit conversion.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.TxPower.SignalLevel`. | `PhysicalMedia.{i}.TxPower.SignalLevel` | int | Read-Only |
| 87 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Voltage` | Measured supply voltage in mV. *Negative values are rejected.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Voltage.VoltageLevel`. | `PhysicalMedia.{i}.Voltage.VoltageLevel` | unsignedInt | Read-Only |
| 88 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Bias` | Measured bias current in µA. *Passed through without unit conversion.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Bias.CurrentBias`. | `PhysicalMedia.{i}.Bias.CurrentBias` | unsignedInt | Read-Only |
| 89 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Temperature` | Measured temperature in °C. *HAL value is in 0.1 °C; divided by 10 and rounded to the nearest °C (e.g. 470 → 47). HAL values below −2740 (−274.0 °C) are rejected.* **Source:** HAL `Device.X_RDK_ONT.PhysicalMedia.{i}.Temperature.CurrentTemp`. | `PhysicalMedia.{i}.Temperature.CurrentTemp` | int | Read-Only |

### 1.2 `Device.X_RDK_ONT` — RDK Extensions

Defined in `config/RdkGponManager.xml` and served over the CCSP message bus by the DML plug-in in `source/TR-181/middle_layer_src`. The model has 95 parameters. Only the 37 with no BBF `Device.XPON` equivalent are listed here. Tables: Table `PhysicalMedia.{i}`, `Gem.{i}`, `Veip.{i}`.

#### 1.2.1 PhysicalMedia — Module & Interface

> **Not in `Device.XPON`:** BBF `ANI.{i}.Transceiver.{i}` has no cage, firmware-version or redundancy fields, and `ANI.{i}` has no `LowerLayers`/`Upstream`.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 1 | `Device.X_RDK_ONT.PhysicalMedia.{i}.Cage` | Physical cage of the optical module: *BoB* (bond-on-board) or *SFP*. | string (enum) | Read-Only |
| 2 | `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleFirmwareVersion` | Optical module firmware version. | string(256) | Read-Only |
| 3 | `Device.X_RDK_ONT.PhysicalMedia.{i}.RedundancyState` | Redundancy role of this media: *Active* or *Standby*. | string (enum) | Read-Only |
| 4 | `Device.X_RDK_ONT.PhysicalMedia.{i}.LowerLayers` | Comma-separated list of lower-layer paths. | string(1024) | Read/Write |
| 5 | `Device.X_RDK_ONT.PhysicalMedia.{i}.Upstream` | Whether this interface is upstream-facing. | boolean | Read-Only |

#### 1.2.2 PhysicalMedia — Optical Power Thresholds

> **Not in `Device.XPON`:** BBF `Transceiver` reports `RxPower`/`TxPower` only; it has no lower/upper threshold parameters.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 6 | `Device.X_RDK_ONT.PhysicalMedia.{i}.RxPower.SignalLevelLowerThreshold` | Lower RX optical power threshold. | int32 | Read/Write |
| 7 | `Device.X_RDK_ONT.PhysicalMedia.{i}.RxPower.SignalLevelUpperThreshold` | Upper RX optical power threshold. | int32 | Read/Write |
| 8 | `Device.X_RDK_ONT.PhysicalMedia.{i}.TxPower.SignalLevelLowerThreshold` | Lower TX optical power threshold. | int32 | Read/Write |
| 9 | `Device.X_RDK_ONT.PhysicalMedia.{i}.TxPower.SignalLevelUpperThreshold` | Upper TX optical power threshold. | int32 | Read/Write |

#### 1.2.3 GTC Counters

> **Not in `Device.XPON`:** No BBF `TC.PM.*` counter for lost downstream frames.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 10 | `Device.X_RDK_ONT.Gtc.FramesLost` | Downstream frames lost. | uint32 | Read-Only |

#### 1.2.4 PLOAM

> **Not in `Device.XPON`:** BBF `TC.ONUActivation` has no activation counter or TO1/TO2 timers.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 11 | `Device.X_RDK_ONT.Ploam.ActivationCounter` | Number of times the ONU has reached the operational state. | uint32 | Read-Only |
| 12 | `Device.X_RDK_ONT.Ploam.RegistrationTimers.TO1` | TO1 (serial-number / ranging) timer value. | uint32 | Read-Only |
| 13 | `Device.X_RDK_ONT.Ploam.RegistrationTimers.TO2` | TO2 (POPUP) timer value. | uint32 | Read-Only |

#### 1.2.5 GEM Port Ethernet Flow (VLAN Classification)

> **Not in `Device.XPON`:** `Device.XPON` doesn't model per-GEM-port VLAN classification.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 14 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.Tagged` | Ingress tagging mode of the flow. | string (enum) | Read-Only |
| 15 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.S-VLAN.Vid` | Ingress S-VLAN VLAN ID. | uint32 | Read-Only |
| 16 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.S-VLAN.Pcp` | Ingress S-VLAN priority code point. | uint32 | Read-Only |
| 17 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.S-VLAN.Dei` | Ingress S-VLAN drop eligible indicator. | uint32 | Read-Only |
| 18 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.C-VLAN.Vid` | Ingress C-VLAN VLAN ID. | uint32 | Read-Only |
| 19 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.C-VLAN.Pcp` | Ingress C-VLAN priority code point. | uint32 | Read-Only |
| 20 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Ingress.C-VLAN.Dei` | Ingress C-VLAN drop eligible indicator. | uint32 | Read-Only |
| 21 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.Tagged` | Egress tagging mode of the flow. | string (enum) | Read-Only |
| 22 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.S-VLAN.Vid` | Egress S-VLAN VLAN ID. | uint32 | Read-Only |
| 23 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.S-VLAN.Pcp` | Egress S-VLAN priority code point. | uint32 | Read-Only |
| 24 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.S-VLAN.Dei` | Egress S-VLAN drop eligible indicator. | uint32 | Read-Only |
| 25 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.C-VLAN.Vid` | Egress C-VLAN VLAN ID. | uint32 | Read-Only |
| 26 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.C-VLAN.Pcp` | Egress C-VLAN priority code point. | uint32 | Read-Only |
| 27 | `Device.X_RDK_ONT.Gem.{i}.EthernetFlow.Egress.C-VLAN.Dei` | Egress C-VLAN drop eligible indicator. | uint32 | Read-Only |

#### 1.2.6 VEIP Ethernet Flow (VLAN Classification)

> **Not in `Device.XPON`:** BBF `EthernetUNI` doesn't model VEIP VLAN tagging.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 28 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Ingress.Tagged` | Ingress tagging mode of the flow. | string (enum) | Read/Write |
| 29 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Ingress.Q-VLAN.Vid` | Ingress Q-VLAN VLAN ID. | uint32 | Read/Write |
| 30 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Ingress.Q-VLAN.Pcp` | Ingress Q-VLAN priority code point. | uint32 | Read-Only |
| 31 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Ingress.Q-VLAN.Dei` | Ingress Q-VLAN drop eligible indicator. | uint32 | Read-Only |
| 32 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Egress.Tagged` | Egress tagging mode of the flow. | string (enum) | Read/Write |
| 33 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Egress.Q-VLAN.Vid` | Egress Q-VLAN VLAN ID. | uint32 | Read/Write |
| 34 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Egress.Q-VLAN.Pcp` | Egress Q-VLAN priority code point. | uint32 | Read-Only |
| 35 | `Device.X_RDK_ONT.Veip.{i}.EthernetFlow.Egress.Q-VLAN.Dei` | Egress Q-VLAN drop eligible indicator. | uint32 | Read-Only |

#### 1.2.7 TR-069 Management (OMCI)

> **Not in `Device.XPON`:** The OMCI TR-069 management ME has no `Device.XPON` representation.

| # | TR-181 Parameter | Description | Data Type | Access |
|---|---|---|---|---|
| 36 | `Device.X_RDK_ONT.TR69.url` | ACS URL provisioned through OMCI (TR-069 management ME). | string(256) | Read-Only |
| 37 | `Device.X_RDK_ONT.TR69.AssociatedTag` | VLAN tag associated with the TR-069 management path. | uint32 | Read-Only |

## 2. Telemetry Events (T2)

All events are sent through the RDK T2 framework (`libtelemetry_msgsender`) by the telemetry module in `source/telemetry/`, registered with T2 as component `GponManager`. Markers use the `XPON_` prefix. Events with a value use `t2_event_s(marker, value)`; events without one use `t2_event_d(marker, 1)`. Every event is also logged as `[T2] <PRIORITY> <marker> [value]` in the GPON Manager log, even when T2 is compiled out.

> Telemetry is compiled in only with `--enable-telemetry2-0` (`ENABLE_FEATURE_TELEMETRY2_0`). Otherwise the API stays linked and only writes the log line.

> **Event-driven:** Every event is raised from a HAL push event, a state-machine transition or a lifecycle/error path. TR-181 polling (CCSP/RBUS gets, `GponHal_get_data()`) updates the data model but never raises telemetry, except for poll failures (`XPON_ERROR_STATS_COLLECTION_FAILED`, `XPON_SYSTEM_HAL_WRONG_PON_MODE`). A change seen first by a poll doesn't suppress the event: the HAL event callbacks compare against their own event-fed state, not against the polled value.

### 2.1 ONU Activation (PLOAM) Events

Derived from transitions of the ONU activation state (`Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUState`, backed by `Device.X_RDK_ONT.Ploam.RegistrationState`; O1–O9) in the HAL push event callback `eventcb_PloamRegistrationState()`. Polled reads never raise these events. One state change can raise more than one event: `XPON_ONU_STATE_CHANGE` for every change, plus milestone events (see §2.6).

| Event Name | Meaning | Priority | Value | Estimated Frequency |
|---|---|---|---|---|
| `XPON_ONU_LOS` | Downstream signal lost: the ONU entered *O6* (Intermittent LODS), or fell back to *O1* (Initial) from *O2*–*O5*. | Critical | — | On fibre cut, OLT/splitter failure or optical power loss. Rare in stable networks (0–2/day); bursts during outages. |
| `XPON_ONU_DOWNSTREAM_SIGNAL_DETECTED` | Downstream signal acquired: transition out of *O1* into any state other than O1. | Info | — | Startup and after each LOS recovery. 1–2 per boot. |
| `XPON_ONU_REGISTRATION` | ONU reached *O5* (Operation) — ranging done, ONU-ID assigned, ONU in service. | Info | — | Once per boot; repeats after each recovery (1–3/day). |
| `XPON_ONU_DEREGISTRATION` | ONU left *O5* (Operation) for any other state. | Warning | — | OLT deactivation, LOS, or ranging loss. 0–1/day normally. |
| `XPON_ONU_EMERGENCY_STOP` | ONU entered *O7* (Emergency Stop) — OLT ordered the transmitter off (Disable_Serial_Number PLOAM). | Critical | — | Only on OLT action against this ONU (rogue / operator disable). Very rare. |
| `XPON_ONU_EMERGENCY_STOP_CLEARED` | ONU left *O7* (Emergency Stop) — the OLT re-enabled the transmitter (Disable_Serial_Number with *enable*). | Info | — | Paired with each EMERGENCY_STOP. Very rare. |
| `XPON_ONU_STATE_CHANGE` | Every ONU activation state change, including the ones the milestone events above don't cover (moves among *O2*/*O3*/*O4*, *O8*/*O9* tuning, returns from *O6*–*O9* to *O1*). Always sent first for a transition. The `From`/`To` pair identifies the transition (ranging failure, TO1/TO2 expiry, POPUP / LODS recovery, OLT disable), so no per-transition markers are defined; see §2.6.3 (GPON) and §2.6.5 (XGS-PON) for the meaning and possible reasons of each pair. | Info | `From=O<a>,To=O<b>` | Every PLOAM state change. About 4–5 per activation (O1→O2→O3→O4→O5), more while ranging is unstable. |

### 2.2 Interface Link Events

`XPON_INTF_LINK_*` / `XPON_PHY_STATUS_*` are raised by the GPON link state machine (`gponmgr_link_state_machine.c`) when a VEIP link (`Device.XPON.ONU.{i}.EthernetUNI.{i}`) completes a *Down→Up* or *Up→Down* transition and WAN Manager has been told. `XPON_INTF_ADMIN_*` are edge-detected on the OMCI VEIP administrative state (`Device.XPON.ONU.{i}.EthernetUNI.{i}.Enable`, backed by `Device.X_RDK_ONT.Veip.{i}.AdministrativeState`) in the HAL push event callback `eventcb_VeipAdministrativeState()`. Polled reads never raise these events.

| Event Name | Meaning | Priority | Value | Estimated Frequency |
|---|---|---|---|---|
| `XPON_INTF_LINK_UP` | VEIP interface is up and has been reported to WAN Manager. | Info | `Interface=<ifname>` | Once per link-up. Typically 1/boot plus 1 per recovery. |
| `XPON_INTF_LINK_DOWN` | VEIP interface went down and WAN Manager was told. | Warning | `Interface=<ifname>` | Once per link-down. 0–2/day normally. |
| `XPON_PHY_STATUS_UP` | Aggregate PHY state went up: the first VEIP link of the ONU came up (0→1 links up). | Info | — | Once per boot plus 1 per full recovery. |
| `XPON_PHY_STATUS_DOWN` | Aggregate PHY state went down: the last VEIP link went down (1→0 links up). The ONU has no WAN connectivity. | Critical | — | Only on full loss of WAN connectivity. 0–2/day. |
| `XPON_INTF_ADMIN_UNLOCK` | The OLT unlocked the VEIP over OMCI (AdministrativeState *Lock→Unlock*). An Unlock also starts the VEIP link state machine. The first event is compared with the state read from the HAL at start-up, so the first Unlock after a cold boot is reported; a GponManager restart with the VEIP already *Unlock* sends nothing. | Info | `Interface=<ifname>,Veip=<n>` | Once per boot per VEIP after OMCI provisioning, plus 1 per re-provisioning. |
| `XPON_INTF_ADMIN_LOCK` | The OLT locked the VEIP over OMCI (AdministrativeState *Unlock→Lock*): the UNI is administratively disabled and won't pass traffic. | Warning | `Interface=<ifname>,Veip=<n>` | Only on OLT/operator action. Rare. |

### 2.3 PhysicalMedia Alarms (G.984.3 / G.987.3)

Edge-detected on each alarm field (`Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.*`, backed by `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.*`) in the HAL push event callback `eventcb_PhysicalMediaAlarmsAll()`. Polled reads never raise these events. *Inactive→Active* sends `RAISED`; *Active→Inactive* sends `CLEARED`. Unchanged values send nothing. One field per marker, so one alarm can't mask another.

| Event Name | Meaning | Priority | Value | Estimated Frequency |
|---|---|---|---|---|
| `XPON_ALARM_LOS` | Loss Of Signal — no downstream optical signal. | Critical | `RAISED\|CLEARED,PM=<n>` | On fibre/optical fault. 0–2/day. |
| `XPON_ALARM_LOF` | Loss Of Frame — downstream frame delineation lost. | Critical | `RAISED\|CLEARED,PM=<n>` | Severe line impairment. Rare. |
| `XPON_ALARM_SF` | Signal Fail — downstream BER above the SF threshold. | Error | `RAISED\|CLEARED,PM=<n>` | Marginal optical budget. Rare. |
| `XPON_ALARM_SD` | Signal Degrade — downstream BER above the SD threshold. | Warning | `RAISED\|CLEARED,PM=<n>` | Early warning of degradation. 0–5/day on marginal links. |
| `XPON_ALARM_LCDG` | Loss of GEM Channel Delineation. | Error | `RAISED\|CLEARED,PM=<n>` | Line impairment. Rare. |
| `XPON_ALARM_TF` | Transmitter Failure — ONU laser fault. | Critical | `RAISED\|CLEARED,PM=<n>` | Hardware fault. Very rare. |
| `XPON_ALARM_SUF` | Start-Up Failure — ranging/activation failed. | Error | `RAISED\|CLEARED,PM=<n>` | Provisioning or ranging problem. Rare. |
| `XPON_ALARM_MEM` | Message Error Message — unknown PLOAM message. | Warning | `RAISED\|CLEARED,PM=<n>` | OLT/ONU interoperability issue. Rare. |
| `XPON_ALARM_DACT` | Deactivate ONU-ID received from the OLT. | Error | `RAISED\|CLEARED,PM=<n>` | OLT-initiated deactivation. Rare. |
| `XPON_ALARM_DIS` | Disabled ONU — OLT disabled this serial number. | Critical | `RAISED\|CLEARED,PM=<n>` | Operator action / rogue isolation. Very rare. |
| `XPON_ALARM_MIS` | Link Mismatch. | Error | `RAISED\|CLEARED,PM=<n>` | Wrong ODN / wavelength. Rare. |
| `XPON_ALARM_PEE` | Physical Equipment Error reported by the OLT. | Error | `RAISED\|CLEARED,PM=<n>` | Hardware fault. Rare. |
| `XPON_ALARM_RDI` | Remote Defect Indication — the OLT sees a defective upstream signal. | Warning | `RAISED\|CLEARED,PM=<n>` | Upstream impairment. 0–2/day on marginal links. |
| `XPON_ALARM_ROGUE` | Rogue ONU — transmitting outside the allocated window. | Critical | `RAISED\|CLEARED,PM=<n>` | ONU laser/timing fault. Very rare. |

### 2.4 System Lifecycle Events

Raised from `ssp_main.c`, `GponMgrDml_Initialize()` and the PhysicalMedia `PonMode` mapper.

| Event Name | Meaning | Priority | Value | Estimated Frequency |
|---|---|---|---|---|
| `XPON_SYSTEM_INIT_SUCCESS` | `GponMgrDml_Initialize()` completed: DML data, HAL connection, initial HAL data and the internal controller are up. Also sent when the optional `Device.XPON` RBUS provider fails, because `Device.X_RDK_ONT` still works; that failure is reported separately as `XPON_ERROR_RBUS_REGISTER_FAILED`. | Info | — | Once per process start. |
| `XPON_SYSTEM_INIT_FAILURE` | Initialisation failed (DML data, HAL connection, initial HAL data read incl. an EPON module, internal controller, or `Cdm_Init`). The process may exit. | Critical | — | Only on startup failure. |
| `XPON_SYSTEM_SHUTDOWN` | Graceful shutdown requested through the interactive `q` command loop. | Info | — | Only on graceful (non-daemon) shutdown. |
| `XPON_SYSTEM_HAL_WRONG_PON_MODE` | Optical module reports an EPON `PonMode` that GPON Manager can't serve. `PonMode` has no HAL event, so this is a poll failure (the polled value is rejected). Latched: sent once until a valid ITU PON mode is reported. | Critical | — | Only on mis-provisioned hardware/HAL. |

### 2.5 Error Events

Operational failures in the HAL, RBUS and state-machine paths. Repeating paths are latched so a persistent failure gives one event per failure streak.

| Event Name | Meaning | Priority | Value | Estimated Frequency |
|---|---|---|---|---|
| `XPON_ERROR_HAL_CALL_FAILED` | JSON-HAL client init/connect failed, a HAL `setParam` request couldn't be sent, or the HAL returned failure. | Error | — | On HAL/daemon unavailability or rejected set. |
| `XPON_ERROR_HAL_EVENT_SUBSCRIBE_FAILED` | Subscribing to HAL push events failed. | Error | — | Startup only. |
| `XPON_ERROR_HAL_EVENT_PARSE_FAILED` | A HAL push event couldn't be parsed or mapped into the data model. | Warning | — | Per malformed HAL event. |
| `XPON_ERROR_STATS_COLLECTION_FAILED` | Poll failure: bulk HAL data read (`GponHal_get_data`) failed. Latched; re-armed by the next success. | Warning | — | Once per failure streak. |
| `XPON_ERROR_RBUS_PUBLISH_FAILED` | Telling WAN Manager about a VEIP PHY status change failed. Latched per state machine; re-armed by the next success. | Error | — | Once per failure streak. |
| `XPON_ERROR_RBUS_REGISTER_FAILED` | Registering the `Device.XPON` RBUS provider failed. Non-fatal: `Device.X_RDK_ONT` stays available. | Error | — | Startup only. |
| `XPON_ERROR_STATE_MACHINE_START_FAILED` | The VEIP link state machine couldn't be started (allocation or thread creation failed). | Critical | — | Only under resource exhaustion. |

### 2.6 ONU State → Event Mapping

`XPON_ONU_STATE_CHANGE` carries the previous and the new state (`From=O<a>,To=O<b>`), so every transition, including ranging failures, TO1/TO2 expiry, POPUP recovery and OLT disable, is identified from that pair alone. No extra per-transition markers are defined. The milestone events are kept for simple dashboards; they never carry information that isn't already in the pair.

Rules applied by `map_onu_state()`: every change raises `XPON_ONU_STATE_CHANGE` first, then the milestones that match, in this order: EMERGENCY_STOP_CLEARED (leaving O7), DOWNSTREAM_SIGNAL_DETECTED (leaving O1), LOS (entering O6, or O2–O5 → O1), DEREGISTRATION (leaving O5), REGISTRATION (entering O5), EMERGENCY_STOP (entering O7). Unchanged state raises nothing. The rules are the same for every PON mode.

#### 2.6.1 Standards Overview

GPON (ITU-T G.984 series, activation in G.984.3) is the original 2.5G PON. XGS-PON (ITU-T G.9807.1) is the 10G symmetric PON; its TC layer and activation state machine come from NG-PON2 (G.989.3), without the wavelength-tuning states O8/O9. G.989.3 kept the GPON state numbers on purpose: it merged *Standby* and *Serial Number* into one state named *O2-3*, so O4 Ranging, O5 Operation, O6 and O7 have the same numbers and roughly the same meaning in both standards. XG-PON (G.987.3) uses a different O1–O6 numbering and is not covered here.

|  | GPON (G.984.3) | XGS-PON (G.9807.1) |
|---|---|---|
| Rates (down / up) | 2.488 / 1.244 Gbit/s | 9.953 / 9.953 Gbit/s (symmetric) |
| TC layer | GTC (G.984.3): GEM framing, 13-byte PLOAM messages | XGS-TC (G.9807.1 Annex C, based on G.989.3): XGEM framing, 48-byte PLOAM messages with MIC, burst profiles |
| Activation states | Seven: O1–O7 | Six: O1, O2-3, O4–O7 (O2 and O3 merged) |
| Network parameters | Upstream_Overhead PLOAM, received in O2 (Standby) | Burst_Profile PLOAM, learned in O1 (sub-state O1.2 Profile learning) |
| Serial-number / ranging timer (TO1) | Covers serial-number acquisition and ranging (O3 + O4); expiry → O2 | Covers ranging only (O4); expiry → O2-3. No timeout in O2-3 |
| Downstream loss in service (O6) | POPUP: ONU waits for a POPUP PLOAM. Directed POPUP → O5, broadcast POPUP → O4 (re-range), TO2 expiry → O1 | Intermittent LODS: ONU returns to O5 by itself when sync comes back before TO2 expires; TO2 expiry → O1. No POPUP message |
| Authentication | Password (Request_Password / Password PLOAM) | Registration ID (Registration PLOAM); PLOAM integrity protected by MIC |

> **How the HAL reports states:** `Device.X_RDK_ONT.Ploam.RegistrationState` is an enum of `O1`…`O9` in the HAL schema. The schema defines the strings only, not their meaning, and has no `O2-3` value. Neither the schema nor GponManager checks which numbering the vendor HAL uses; the tables below assume the vendor follows the standard for the active `PonMode`. GponManager matches the value by prefix: sub-states (`O1.1`, `O1.2`, `O5.1`, …) become their parent state, and a literal `O2-3` becomes O2. On XGS-PON, **O2 and O3 both mean O2-3**. O8/O9 are NG-PON2 only and are not expected on GPON or XGS-PON.

#### 2.6.2 GPON (G.984.3) — States

| State | Name | Meaning |
|---|---|---|
| *O1* | Initial | ONU powered up, no downstream frame synchronisation (LOS/LOF). |
| *O2* | Standby | Downstream synchronised. Waiting for the Upstream_Overhead PLOAM with the upstream parameters (delimiter, pre-assigned delay, power level). |
| *O3* | Serial Number | Upstream parameters applied. Answers the OLT's serial-number requests and waits for Assign_ONU-ID. TO1 is running. |
| *O4* | Ranging | ONU-ID assigned. Answers ranging requests and waits for Ranging_Time (equalisation delay). TO1 is running. |
| *O5* | Operation | In service: ONU-ID and equalisation delay set; data, PLOAM and OMCI flow. Password exchange normally happens here. |
| *O6* | POPUP | LOS or LOF detected in O5. Transmitter off, ONU-ID and equalisation delay kept. Waits for a POPUP PLOAM; TO2 is running. |
| *O7* | Emergency Stop | Disable_Serial_Number (disable) received. Transmitter off until the OLT re-enables the serial number. |

#### 2.6.3 GPON (G.984.3) — Transitions

*Milestones* lists the `XPON_ONU_*` events sent after `XPON_ONU_STATE_CHANGE` for that transition.

| Transition | Meaning | Possible reasons | Milestones |
|---|---|---|---|
| O1 → O2 | Downstream frame synchronisation achieved. | Power-up / reboot, fibre reconnected, OLT port enabled, recovery after an outage. | DOWNSTREAM_SIGNAL_DETECTED |
| O2 → O3 | Upstream_Overhead received; ONU starts answering serial-number requests. | Normal activation step. | — |
| O3 → O4 | Assign_ONU-ID received: the OLT discovered the serial number. | Normal activation step. | — |
| O4 → O5 | Ranging_Time received; ONU in service. | Normal activation completed. | REGISTRATION |
| O2 / O3 / O4 → O1 | LOS or LOF before activation completed. | Fibre cut, unplugged or dirty connector, Rx power below sensitivity, OLT port or PON card down, splitter fault. | LOS |
| O3 → O2 | TO1 expired (typically 10 s) before an ONU-ID was assigned. | OLT doesn't accept the serial number: ONU not provisioned on the OLT, wrong SN, ONU on the wrong PON port. Or the OLT doesn't receive the serial-number bursts: upstream Tx power too low, high ODN loss, ONU beyond the OLT's reach. Repeated O2 → O3 → O2 cycling is the typical signature of an ONU not provisioned on the OLT. | — |
| O4 → O2 | TO1 expired during ranging, or Deactivate_ONU-ID received. ONU-ID discarded. | Ranging bursts not received (upstream power, ODN loss), ONU outside the ranging window, upstream collision with a rogue ONU. Check `XPON_ALARM_SUF` (start-up failure) and `XPON_ALARM_DACT`. | — |
| O5 → O2 | Deactivate_ONU-ID received: OLT deregistered the ONU. | Password mismatch, operator deleted or re-provisioned the ONU, OLT detected excessive errors or drift of window. Check `XPON_ALARM_DACT`. | DEREGISTRATION |
| O5 → O6 | LOS or LOF in service; TO2 started. | Fibre cut, unplugged or dirty connector, Rx power below sensitivity, OLT port or PON card down, splitter fault, OLT protection switch-over. Followed by O6 → O5, O6 → O4 or O6 → O1. | LOS, DEREGISTRATION |
| O6 → O5 | Directed POPUP received before TO2 expired; ONU resumes with the same ONU-ID and equalisation delay. | Short downstream glitch. Frequent O5 → O6 → O5 points to a marginal optical budget; check `XPON_ALARM_SD/SF`. | REGISTRATION |
| O6 → O4 | Broadcast POPUP received before TO2 expired; ONU re-ranges. | PON-wide interruption affecting all ONUs on the port: OLT port or laser glitch, protection switch-over, OLT software restart. | — |
| O6 → O1 | TO2 expired without a POPUP; ONU-ID and equalisation delay discarded, full re-activation. | Sustained outage: fibre cut, OLT reboot, PON card down. | — |
| O2 / O3 / O4 / O6 → O7 | Disable_Serial_Number (disable) received for this serial number. | Rogue-ONU isolation, operator disable, subscriber suspension, serial number blocked on the OLT. Check `XPON_ALARM_DIS`. | EMERGENCY_STOP |
| O5 → O7 | Disable_Serial_Number (disable) received while in service; the ONU leaves service. | Rogue-ONU isolation, operator disable, subscriber suspension, serial number blocked on the OLT. Check `XPON_ALARM_DIS`. | DEREGISTRATION, EMERGENCY_STOP |
| O7 → O1 / O2 | Disable_Serial_Number (enable) received; ONU restarts activation. | Operator re-enabled the ONU, rogue condition cleared, subscriber reinstated. | EMERGENCY_STOP_CLEARED |

#### 2.6.4 XGS-PON (G.9807.1) — States

| State | Reported as | Name | Meaning |
|---|---|---|---|
| *O1* | `O1` | Initial (O1.1 Off-sync, O1.2 Profile learning) | O1.1: no downstream sync. O1.2: synchronised, learning the burst profiles from Burst_Profile PLOAMs. |
| *O2-3* | O2 or O3 | Serial Number | Burst profile known. Answers serial-number grants (Serial_Number_ONU PLOAM with registration ID) and waits for Assign_ONU-ID. No timer. |
| *O4* | `O4` | Ranging | ONU-ID assigned. Answers ranging grants and waits for Ranging_Time. TO1 is running. |
| *O5* | `O5` | Operation | In service: ONU-ID and equalisation delay set; data, PLOAM and OMCI flow. |
| *O6* | `O6` | Intermittent LODS | Loss of downstream sync in O5. Transmitter off, ONU-ID and equalisation delay kept; TO2 is running. |
| *O7* | `O7` | Emergency Stop | Disable_Serial_Number (disable) received. Transmitter off until the OLT re-enables the serial number. |

#### 2.6.5 XGS-PON (G.9807.1) — Transitions

*Milestones* lists the `XPON_ONU_*` events sent after `XPON_ONU_STATE_CHANGE` for that transition. O2-3 is reported as O2 or O3; both give the same milestones.

| Transition | Meaning | Possible reasons | Milestones |
|---|---|---|---|
| O1 → O2-3 | Downstream sync achieved and burst profile learned (O1.1 → O1.2 → O2-3). | Power-up / reboot, fibre reconnected, OLT port enabled, recovery after an outage. | DOWNSTREAM_SIGNAL_DETECTED |
| O2-3 → O4 | Assign_ONU-ID received: the OLT discovered the serial number. | Normal activation step. | — |
| O4 → O5 | Ranging_Time received; ONU in service. | Normal activation completed. | REGISTRATION |
| O2-3 / O4 → O1 | Loss of downstream sync before activation completed. | Fibre cut, unplugged or dirty connector, Rx power below sensitivity, OLT port or PON card down, splitter fault. | LOS |
| O4 → O2-3 | TO1 expired during ranging, or Deactivate_ONU-ID received. ONU-ID discarded. | Ranging bursts not received (upstream power, ODN loss), ONU outside the ranging window, rogue ONU on the PON, registration ID rejected. Check `XPON_ALARM_SUF` and `XPON_ALARM_DACT`. | — |
| O5 → O2-3 | Deactivate_ONU-ID received: OLT deregistered the ONU. | Registration ID or authentication rejected, operator deleted or re-provisioned the ONU, OLT detected excessive errors. Check `XPON_ALARM_DACT`. | DEREGISTRATION |
| O5 → O6 | Loss of downstream sync in service; TO2 started. | Fibre cut, unplugged or dirty connector, Rx power below sensitivity, OLT port or PON card down, splitter fault, OLT protection switch-over. Followed by O6 → O5 or O6 → O1. | LOS, DEREGISTRATION |
| O6 → O5 | Downstream sync re-acquired before TO2 expired; ONU resumes by itself with the same ONU-ID and equalisation delay. | Short downstream glitch. Frequent O5 → O6 → O5 points to a marginal optical budget; check `XPON_ALARM_SD/SF`. | REGISTRATION |
| O6 → O1 | TO2 expired; ONU-ID and equalisation delay discarded, full re-activation. | Sustained outage: fibre cut, OLT reboot, PON card down. | — |
| O2-3 / O4 → O7 | Disable_Serial_Number (disable) received for this serial number. | Rogue-ONU isolation, operator disable, subscriber suspension, serial number blocked on the OLT. Check `XPON_ALARM_DIS`. | EMERGENCY_STOP |
| O5 → O7 | Disable_Serial_Number (disable) received while in service; the ONU leaves service. | Rogue-ONU isolation, operator disable, subscriber suspension, serial number blocked on the OLT. Check `XPON_ALARM_DIS`. | DEREGISTRATION, EMERGENCY_STOP |
| O7 → O1 | Disable_Serial_Number (enable) received; ONU restarts activation. | Operator re-enabled the ONU, rogue condition cleared, subscriber reinstated. | EMERGENCY_STOP_CLEARED |

> An ONU whose serial number the OLT doesn't accept stays in O2-3 indefinitely: there is no O2-3 timeout, so unlike GPON no repeating transition is reported. It shows up as a last `XPON_ONU_STATE_CHANGE` of `To=O2` (or `O3`) with no later O4.

#### 2.6.6 Pairs Not Defined by the Standards

The HAL pushes only the latest state. When several transitions happen between two pushes (fast activation, short outages), the intermediate states are not reported and the pair is one the standard doesn't define. Read such a pair as the shortest standard path between the two states:

| Reported pair | Likely path / meaning |
|---|---|
| O1 → O3 / O4 / O5 (GPON); O1 → O4 / O5 (XGS-PON) | Activation steps not reported. Normal outcome. |
| O1–O4 → O6 | ONU reached O5 and lost downstream before O5 was reported. Unstable downstream; check `XPON_ALARM_LOS/LOF`. |
| O5 → O1 | O6 and TO2 expiry not reported (outage longer than TO2), or the vendor PON stack was reset. |
| O5 → O3 (GPON) | Deactivate_ONU-ID (O5 → O2) followed by O2 → O3. See O5 → O2. |
| O5 → O4 | GPON: O6 and broadcast POPUP not reported (PON-wide interruption). XGS-PON: Deactivate_ONU-ID and re-discovery not reported. |
| O6 → O2 / O3 (both); O6 → O4 (XGS-PON) | TO2 expired and re-activation started before O1 was reported. Sustained outage. |
| O1 → O7 | ONU disabled right after it announced its serial number, or Emergency Stop restored at boot by the vendor implementation. Rogue-ONU isolation, operator disable, subscriber suspension, serial number blocked on the OLT. Check `XPON_ALARM_DIS`. |
| O7 → O3 / O4 / O5 (GPON); O7 → O2-3 / O4 / O5 (XGS-PON) | Re-enabled and re-activated before the earlier states were reported. |
| O2 ↔ O3 (XGS-PON) | Both are O2-3. Vendor-internal sub-phase; no standard meaning. |
| Any pair with O8 or O9 | NG-PON2 wavelength tuning; not expected on GPON or XGS-PON. Check the vendor HAL and `PonMode`. |

Milestones for these pairs follow the rules above.

#### 2.6.7 Common Sequences

Read the `XPON_ONU_STATE_CHANGE` values in order (T2 `"use": "accumulate"`) and correlate with `XPON_ALARM_*` (§2.3):

| Situation | GPON | XGS-PON |
|---|---|---|
| Normal activation | O1→O2→O3→O4→O5 | O1→O2 (or O3)→O4→O5 |
| Serial number not accepted by the OLT | O2→O3→O2→O3… (never O4) | Stuck at O2 or O3, no further change |
| Ranging fails | …→O4→O2 repeating, with `XPON_ALARM_SUF` | …→O4→O2/O3 repeating, with `XPON_ALARM_SUF` |
| Rejected after activation (password / registration ID) | O4→O5→O2, with `XPON_ALARM_DACT` | O4→O5→O2/O3, with `XPON_ALARM_DACT` |
| Short downstream glitch | O5→O6→O5 | O5→O6→O5 |
| PON-wide interruption, OLT re-ranges all ONUs | O5→O6→O4→O5 | Not applicable (no POPUP) |
| Outage longer than TO2 | O5→O6→O1→…→O5, with `XPON_ALARM_LOS/LOF` | O5→O6→O1→…→O5, with `XPON_ALARM_LOS/LOF` |
| OLT deregistration | O5→O2, with `XPON_ALARM_DACT` | O5→O2/O3, with `XPON_ALARM_DACT` |
| OLT disable / re-enable | O*x*→O7 … O7→O1/O2, with `XPON_ALARM_DIS` | O*x*→O7 … O7→O1, with `XPON_ALARM_DIS` |
### 2.7 Value Formats & Duplicate Suppression

| Format | Value | Used by | T2 call |
|---|---|---|---|
| None | — | ONU milestone, PHY status, lifecycle, error events | `t2_event_d(marker, 1)` |
| ONU state | `From=O<a>,To=O<b>` | `XPON_ONU_STATE_CHANGE` | `t2_event_s(marker, value)` |
| Interface | `Interface=<ifname>` (`unknown` if empty) | `XPON_INTF_LINK_UP/DOWN` | `t2_event_s(marker, value)` |
| VEIP | `Interface=<ifname>,Veip=<n>` (`unknown` if empty; n = Veip instance) | `XPON_INTF_ADMIN_LOCK/UNLOCK` | `t2_event_s(marker, value)` |
| Alarm | `RAISED,PM=<n>` / `CLEARED,PM=<n>` (n = PhysicalMedia instance) | `XPON_ALARM_*` | `t2_event_s(marker, value)` |

| Mechanism | Applies to | Behaviour |
|---|---|---|
| Edge detection (event-only) | ONU state, alarms, VEIP admin state | Only in the HAL push event callbacks. The pushed value is compared with the last *event* value (kept per PLOAM / PhysicalMedia / VEIP instance under the DML data lock); nothing sent when unchanged. Polled reads update the data model only, so they neither raise an event nor hide one. Each instance is seeded on its first event from the data-model value held just before it (read from the HAL at start-up and refreshed by polls; *O1*, all alarms *Inactive* and VEIP *Lock* until the HAL reports otherwise). This avoids false fault events and repeated REGISTRATION/UNLOCK after a GponManager restart. Limitation: a poll that sees a change before the first push event of that instance absorbs that one transition. |
| Transition detection | INTF_LINK_*, PHY_STATUS_* | Only on successful state-machine transitions. PHY_STATUS uses a mutex-protected count of links up (0↔1 edges). |
| Latch (one per streak) | STATS_COLLECTION_FAILED, RBUS_PUBLISH_FAILED, HAL_WRONG_PON_MODE | Sent on the first failure only and re-armed by the next success, so retry and polling loops (500 ms state machine, init busy-loop, TR-181 gets) can't flood T2. |
| Pre-init drop | All | Events raised before `xponMgr_telemetry_init()` or after cleanup are dropped silently. |

### 2.8 Priority Definitions

| Priority | Description | Action |
|---|---|---|
| Critical | Service-affecting: the ONU has lost (or can't get) WAN connectivity, or the component can't run. | Immediate investigation. Correlate with ONU state and optical levels. |
| Error | Function degraded or a request failed, but service may continue. | Investigate if it persists or repeats. |
| Warning | Abnormal condition that may lead to an error. | Trend and alert on rate. |
| Info | Normal lifecycle / recovery milestone. | Use for availability and MTTR analytics. |

### 2.9 Summary Statistics

| Category | Total Events | Critical | Error | Warning | Info |
|---|---|---|---|---|---|
| ONU Activation (PLOAM) Events | 7 | 2 | 0 | 1 | 4 |
| Interface Link Events | 6 | 1 | 0 | 2 | 3 |
| PhysicalMedia Alarms (G.984.3 / G.987.3) | 14 | 5 | 6 | 3 | 0 |
| System Lifecycle Events | 4 | 2 | 0 | 0 | 2 |
| Error Events | 7 | 1 | 4 | 2 | 0 |
| **Total** | **38** | **11** | **10** | **8** | **9** |

> **Note:** Each alarm event carries a raised/cleared state in its value. The listed priority is for the raised condition; cleared events are informational.

## Appendix A. Unsupported `Device.XPON` Parameters

These 46 parameters are intentionally not registered in `g_elements[]` (`gponmgr_xpon_tr181.c`) because neither the unified GPON HAL nor the Linux network stack provides a matching value. Their names remain documented here so unsupported BBF fields are explicit. No get, set, subscription, or telemetry path is exposed for them.

> `Device.XPON.ONU.{i}.SoftwareImage.{i}` and its parameters are not registered because the HAL has no software-image inventory.

### A.1 ONU (4)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 1 | `Device.XPON.ONU.{i}.PowerCapability` | Describes the possible power states of the ONU regardless of its current administrative state. | `list<string>` | Read-Only | Not registered |
| 2 | `Device.XPON.ONU.{i}.PowerStatus` | Reports the current power status of the ONU. | string | Read-Only | Not registered |
| 3 | `Device.XPON.ONU.{i}.Version` | This attribute identifies the version of the ONU as defined by the vendor. | string | Read-Only | Not registered |
| 4 | `Device.XPON.ONU.{i}.EquipmentID` | This attribute may be used to identify the specific type of ONU. | string | Read-Only | Not registered |

> **Version / EquipmentID:** the BBF values come from the OMCI ONU-G / ONU2-G managed entities, which the unified GPON HAL schema (`hal_schema/gpon_wan_unify_hal_schema.json`) doesn't expose yet. They can be supported once the HAL schema is extended.

### A.2 ONU.EthernetUNI.Stats (7)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 5 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.Reset` | Set this to true to reset all this object's statistics counters to zero. | boolean | Read/Write | Not registered |
| 6 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.UnicastPacketsSent` | The total number of packets requested for transmission which were not addressed to a multicast or broadcast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 7 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.MulticastPacketsSent` | The total number of packets that higher-level protocols requested for transmission and which were addressed to a multicast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 8 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.UnicastPacketsReceived` | The total number of received packets, delivered by this layer to a higher layer, which were not addressed to a multicast or broadcast address at this layer. | StatsCounter64 | Read-Only | Not registered |
| 9 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BroadcastPacketsSent` | The total number of packets that higher-level protocols requested for transmission and which were addressed to a broadcast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 10 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BroadcastPacketsReceived` | The total number of received packets, delivered by this layer to a higher layer, which were addressed to a broadcast address at this layer. | StatsCounter64 | Read-Only | Not registered |
| 11 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.UnknownProtoPacketsReceived` | The total number of packets received via the interface which were discarded because of an unknown or unsupported protocol. | StatsCounter32 | Read-Only | Not registered |

> **EthernetUNI.Stats:** the supported counters come from Linux sysfs (§1.1.1). The kernel has no unicast/broadcast split, no multicast-sent or unknown-protocol counter, and the counters can't be reset, so these 7 stay unsupported.

### A.3 ONU.SoftwareImage (5)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 12 | `Device.XPON.ONU.{i}.SoftwareImage.{i}.ID` | The ID as assigned by the CPE to this SoftwareImage entry. | unsignedInt | Read-Only | Not registered |
| 13 | `Device.XPON.ONU.{i}.SoftwareImage.{i}.Version` | A string identifying the software version. | string | Read-Only | Not registered |
| 14 | `Device.XPON.ONU.{i}.SoftwareImage.{i}.IsCommitted` | This parameter indicates whether or not the associated software image is committed. | boolean | Read-Only | Not registered |
| 15 | `Device.XPON.ONU.{i}.SoftwareImage.{i}.IsActive` | This parameter indicates whether the associated software image is active or inactive. | boolean | Read-Only | Not registered |
| 16 | `Device.XPON.ONU.{i}.SoftwareImage.{i}.IsValid` | This parameter indicates whether the associated software image is valid or invalid. | boolean | Read-Only | Not registered |

### A.4 ONU.ANI.Stats (15)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 17 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.BytesSent` | The total number of bytes transmitted out of the interface, including framing characters. | StatsCounter64 | Read-Only | Not registered |
| 18 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.BytesReceived` | The total number of bytes received on the interface, including framing characters. | StatsCounter64 | Read-Only | Not registered |
| 19 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.PacketsSent` | The total number of Ethernet frames transmitted out of the interface. | StatsCounter64 | Read-Only | Not registered |
| 20 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.PacketsReceived` | The total number of Ethernet frames received on the interface. | StatsCounter64 | Read-Only | Not registered |
| 21 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.ErrorsSent` | The total number of outbound Ethernet frames that could not be transmitted because of errors. | StatsCounter32 | Read-Only | Not registered |
| 22 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.ErrorsReceived` | The total number of inbound Ethernet frames that contained errors preventing them from being forwarded to the UNI(s). | StatsCounter32 | Read-Only | Not registered |
| 23 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.UnicastPacketsSent` | The total number of Ethernet frames requested for transmission which were not addressed to a multicast or broadcast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 24 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.UnicastPacketsReceived` | The total number of Ethernet frames, forwarded by this interface to the UNI(s), which were not addressed to a multicast or broadcast address at this layer. | StatsCounter64 | Read-Only | Not registered |
| 25 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.DiscardPacketsSent` | The total number of outbound Ethernet frames which were chosen to be discarded even though no errors had been detected to prevent their being transmitted. | StatsCounter32 | Read-Only | Not registered |
| 26 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.DiscardPacketsReceived` | The total number of inbound Ethernet frames which were chosen to be discarded even though no errors had been detected to prevent their being delivered. | StatsCounter32 | Read-Only | Not registered |
| 27 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.MulticastPacketsSent` | The total number of Ethernet frames requested for transmission and which were addressed to a multicast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 28 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.MulticastPacketsReceived` | The total number of received Ethernet frames, forwarded by this interface to the UNI(s), which were addressed to a multicast address at this layer. | StatsCounter64 | Read-Only | Not registered |
| 29 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.BroadcastPacketsSent` | The total number of Ethernet frames requested for transmission on the PON and which were addressed to a broadcast address at this layer, including those that were discarded or not sent. | StatsCounter64 | Read-Only | Not registered |
| 30 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.BroadcastPacketsReceived` | The total number of received Ethernet frames, forwarded by this interface to the UNI(s), which were addressed to a broadcast address at this layer. | StatsCounter64 | Read-Only | Not registered |
| 31 | `Device.XPON.ONU.{i}.ANI.{i}.Stats.UnknownProtoPacketsReceived` | The total number of Ethernet frames received via the interface which were discarded because of an unknown or unsupported protocol. | StatsCounter32 | Read-Only | Not registered |

### A.5 ONU.ANI.TC (6)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 32 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Authentication.Password` | All ITU based PON standards specify authentication by PLOAM password or registration ID. | string | Read/Write | Not registered |
| 33 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Authentication.HexadecimalPassword` | If false, `Password` is in ASCII format. | boolean | Read/Write | Not registered |
| 34 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.UnknownProfile` | ONU could not transmit because the specified burst profile was not known. | StatsCounter32 | Read-Only | Not registered |
| 35 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.KeyErrors` | XGEM key errors. XGEM frames discarded because of unknown or invalid encryption key. | StatsCounter32 | Read-Only | Not registered |
| 36 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.RangingTime` | Count of Ranging_Time PLOAM messages sent by OLT. | StatsCounter64 | Read-Only | Not registered |
| 37 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LODS` | Loss of downstream synchronization. *The HAL has no LODS alarm. `LOF` is not an equivalent, so it is not reused.* | boolean | Read-Only | Not registered |

### A.6 ONU.PowerManagement (9)

| # | TR-181 Parameter | BBF Description | BBF Type | BBF Access | Behaviour |
|---|---|---|---|---|---|
| 38 | `Device.XPON.ONU.{i}.PowerManagement.PowerReductionManagementCapability` | This parameter indicates the sleep mode capability of the PowerManagement. | `list<string>` | Read-Only | Not registered |
| 39 | `Device.XPON.ONU.{i}.PowerManagement.OLTSleepAllow` | This parameter indicates that the ONU is allowed, by the OLT, to apply the power reduction mode. | boolean | Read-Only | Not registered |
| 40 | `Device.XPON.ONU.{i}.PowerManagement.PowerReductionManagementStatus` | This parameter indicates the current power reduction management status of the ONU. | string | Read-Only | Not registered |
| 41 | `Device.XPON.ONU.{i}.PowerManagement.ITransInit` | Optical Network Unit (ONU) vendor's statement of the complete transceiver initialization time: the worst-case time required for the ONU to regain full functionality when leaving the asleep state (i.e., turning on both the receiver and the transmitter and acquiring synchronization to the downstream flow), measured in units of 125 µs frames. | unsignedInt | Read-Only | Not registered |
| 42 | `Device.XPON.ONU.{i}.PowerManagement.ITxInit` | This parameter is the Optical Network Unit (ONU) vendor's statement of the transmitter initialization time: the time required for the ONU to regain full functionality when leaving the listen state (i.e., turning on the transmitter), measured in units of 125 µs frames. | unsignedInt | Read-Only | Not registered |
| 43 | `Device.XPON.ONU.{i}.PowerManagement.MaxSleepInterval` | The Isleep/Ilowpower attribute specifies the maximum time the ONU spends in its asleep, listen, or low-power states, as a count of 125 µs frames. | unsignedInt | Read-Only | Not registered |
| 44 | `Device.XPON.ONU.{i}.PowerManagement.MinAwareInterval` | The Iaware attribute specifies the time the ONU spends in its aware state, as a count of 125 µs frames, before it re-enters asleep or listen states. | unsignedInt | Read-Only | Not registered |
| 45 | `Device.XPON.ONU.{i}.PowerManagement.MinActiveHeldInterval` | The Ihold attribute specifies the minimum time during which the ONU remains in the active held state, as a count of 125 µs frames. | unsignedInt | Read-Only | Not registered |
| 46 | `Device.XPON.ONU.{i}.PowerManagement.MaxSleepIntervalExtension` | This parameter designates maximum sleep interval values for doze mode and cyclic sleep mode separately. | unsignedLong | Read-Only | Not registered |

## Appendix B. `Device.XPON` ↔ `Device.X_RDK_ONT` Mapping

Maps each supported `Device.XPON` parameter (§1.1) to the `Device.X_RDK_ONT` parameter that backs it. Both read the same `GPON_DML_DATA` field, so the values are always consistent. Because `Device.XPON` takes precedence, the 58 `X_RDK_ONT` parameters in B.1 are not repeated in §1.2. 25 `Device.XPON` parameters have no single `X_RDK_ONT` source (constants, table counts, row index, JSON-HAL connection state, Linux sysfs counters and sums over all GEM ports). `PhysicalMedia.{i}.Cage` also backs `Transceiver.{i}.Identifier`, but stays in §1.2 because BBF has no value for a bond-on-board (BoB) module.

|  | Parameters |
|---|---|
| `Device.X_RDK_ONT` total | 95 |
|   mapped to a supported `Device.XPON` parameter (B.1) | 58 |
|   RDK extensions, no BBF equivalent (§1.2) | 37 |
| `Device.XPON` supported (§1.1) | 89 |
| `Device.XPON` unsupported (Appendix A) | 46 |
|   of which X_RDK_ONT data exists but isn't wired (B.2) | 0 |

### B.1 Supported `Device.XPON` → `Device.X_RDK_ONT`

| # | `Device.XPON` Parameter | `Device.X_RDK_ONT` Equivalent | Conversion / Notes |
|---|---|---|---|
| 1 | `Device.XPON.ONUNumberOfEntries` | *constant* | Always 1. |
| 2 | `Device.XPON.ONU.{i}.SoftwareImageNumberOfEntries` | *constant* | Always 0 — no software-image rows are registered. |
| 3 | `Device.XPON.ONU.{i}.EthernetUNINumberOfEntries` | *Veip table* | Number of populated `Veip.{i}` rows. |
| 4 | `Device.XPON.ONU.{i}.ANINumberOfEntries` | *constant* | Always 1. |
| 5 | `Device.XPON.ONU.{i}.Enable` | *JSON-HAL client* | `true` while the JSON-HAL client is connected; read-only (BBF: Read/Write). |
| 6 | `Device.XPON.ONU.{i}.Name` | *constant* | Always `ONU<i>`. |
| 7 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Enable` | `Device.X_RDK_ONT.Veip.{i}.AdministrativeState` | *Unlock* → true, *Lock* → false. |
| 8 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Status` | `Device.X_RDK_ONT.Veip.{i}.OperationalState` | Same enumeration. |
| 9 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Name` | `Device.X_RDK_ONT.Veip.{i}.InterfaceName` | Get fails if longer than 64 characters. |
| 10 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.ANIs` | *constant* | Always `Device.XPON.ONU.1.ANI.1`. |
| 11 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainID` | `Device.X_RDK_ONT.Veip.{i}.MeId` | Formatted as `(VEIP,<MeId>)`. |
| 12 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainName` | `Device.X_RDK_ONT.Veip.{i}.InterDomainName` | Direct copy. |
| 13 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Alias` | `Device.X_RDK_ONT.Veip.{i}.InterfaceName` | `cpe-` + upper-case name; read-only (BBF: Read/Write). |
| 14 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Description` | `Device.X_RDK_ONT.Veip.{i}.InterfaceName` | `GPON VEIP WAN interface <Alias>`; read-only (BBF: Read/Write). |
| 15 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.LastChange` | `Device.X_RDK_ONT.Veip.{i}.OperationalState` | Seconds since the last OperationalState change, computed by GPON Manager. |
| 16 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.LowerLayers` | *constant* | Always empty; read-only (BBF: Read/Write). |
| 17 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Upstream` | *constant* | Always `true`. |
| 18 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesSent` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_bytes`. Excludes preamble/FCS. |
| 19 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesReceived` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_bytes`. Excludes preamble/FCS. |
| 20 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsSent` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_packets`. |
| 21 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsReceived` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_packets`. |
| 22 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsSent` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_errors`. |
| 23 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsReceived` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_errors`. |
| 24 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsSent` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/tx_dropped`. |
| 25 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsReceived` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/rx_dropped`. |
| 26 | `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.MulticastPacketsReceived` | *Linux sysfs* | `/sys/class/net/<Veip.{i}.InterfaceName>/statistics/multicast`. |
| 27 | `Device.XPON.ONU.{i}.ANI.{i}.Enable` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Enable` | Direct copy; read-only in GPON Manager. |
| 28 | `Device.XPON.ONU.{i}.ANI.{i}.Status` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Status` | Uses the uniquely active PhysicalMedia row. |
| 29 | `Device.XPON.ONU.{i}.ANI.{i}.Alias` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alias` | Direct copy; read-only in GPON Manager. |
| 30 | `Device.XPON.ONU.{i}.ANI.{i}.LastChange` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Status` | Seconds since the last Status change, computed by GPON Manager. |
| 31 | `Device.XPON.ONU.{i}.ANI.{i}.TransceiverNumberOfEntries` | *PhysicalMedia table* | Number of populated PhysicalMedia rows. |
| 32 | `Device.XPON.ONU.{i}.ANI.{i}.Name` | *constant* | Always `ANI<i>`. |
| 33 | `Device.XPON.ONU.{i}.ANI.{i}.PONMode` | `Device.X_RDK_ONT.PhysicalMedia.{i}.PonMode` | Same mapping as `Transceiver.{i}.PONMode`; `Unknown` if not valid or no unique active row. |
| 34 | `Device.XPON.ONU.{i}.ANI.{i}.SFPReferenceList` | *constant* | Always empty (no `Device.SFPs` table). |
| 35 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUState` | `Device.X_RDK_ONT.Ploam.RegistrationState` | O1–O9 (the BBF combined *O2-3* value is never reported). |
| 36 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.VendorID` | `Device.X_RDK_ONT.Ploam.VendorId` | Get fails if longer than 4 characters. |
| 37 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.SerialNumber` | `Device.X_RDK_ONT.Ploam.SerialNumber` | Get fails if not a valid 12-character (or 16 hex digit) serial. |
| 38 | `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUID` | `Device.X_RDK_ONT.Ploam.OnuId` | Direct copy. |
| 39 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECBytes` | `Device.X_RDK_ONT.Gtc.CorrectedFecBytes` | Direct copy. |
| 40 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECCodewords` | `Device.X_RDK_ONT.Gtc.CorrectedFecCodeWords` | Direct copy. |
| 41 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.UncorrectableFECCodewords` | `Device.X_RDK_ONT.Gtc.UnCorrectedFecCodeWords` | Direct copy. |
| 42 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.TotalFECCodewords` | `Device.X_RDK_ONT.Gtc.TotalFecCodeWords` | Direct copy. |
| 43 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.PSBdHECErrorCount` | `Device.X_RDK_ONT.Gtc.PSBdHecErrors` | Direct copy. |
| 44 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.HeaderHECErrorCount` | `Device.X_RDK_ONT.Gtc.HecErrorCount` | Mapping is a best match; see [09](09_XPON_TR181_BestMatch_Deviations.md). |
| 45 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FrameHeaderHECErrors` | `Device.X_RDK_ONT.Gtc.FrameHecErrors` | Mapping is a best match; see [09](09_XPON_TR181_BestMatch_Deviations.md). |
| 46 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesSent` | Σ `Device.X_RDK_ONT.Gem.{i}.TransmittedFrames` | Sum over all GEM ports. |
| 47 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesReceived` | Σ `Device.X_RDK_ONT.Gem.{i}.ReceivedFrames` | Sum over all GEM ports. |
| 48 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.MICErrors` | `Device.X_RDK_ONT.Ploam.MicErrors` | Direct copy. |
| 49 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.DownstreamMessageCount` | `Device.X_RDK_ONT.Ploam.RxMessageCount` | Direct copy. |
| 50 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.UpstreamMessageCount` | `Device.X_RDK_ONT.Ploam.TxMessageCount` | Direct copy. |
| 51 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.BaselineMessagesReceived` | `Device.X_RDK_ONT.Omci.RxBaseLineMessageCountValid` | Direct copy. |
| 52 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.ExtendedMessagesReceived` | `Device.X_RDK_ONT.Omci.RxExtendedMessageCountValid` | Direct copy. |
| 53 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.MICErrors` | `Device.X_RDK_ONT.Omci.MicErrors` | Direct copy. |
| 54 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.PortNumberOfEntries` | *Gem table* | Number of populated `Gem.{i}` rows. |
| 55 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortID` | `Device.X_RDK_ONT.Gem.{i}.PortId` | Direct copy. |
| 56 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.Direction` | `Device.X_RDK_ONT.Gem.{i}.TrafficType` | *Bidirectional* → `bidirectional`, *Unidirectional* → `unidirectional` (not a BBF value). |
| 57 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortType` | `Device.X_RDK_ONT.Gem.{i}.TrafficType` | *Bidirectional* → `unicast`, *Unidirectional* → `multicast`. Heuristic until the HAL provides `Gem.{i}.Type`. |
| 58 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesSent` | `Device.X_RDK_ONT.Gem.{i}.TransmittedFrames` | Direct copy. |
| 59 | `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesReceived` | `Device.X_RDK_ONT.Gem.{i}.ReceivedFrames` | Direct copy. |
| 60 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalFail` | `Device.X_RDK_ONT.PhysicalMedia.{i}.PerformanceThreshold.SignalFail` | Direct copy. |
| 61 | `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalDegrade` | `Device.X_RDK_ONT.PhysicalMedia.{i}.PerformanceThreshold.SignalDegrade` | Direct copy. |
| 62 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOS` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LOS` | *Active* → true. |
| 63 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOF` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LOF` | *Active* → true. |
| 64 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SF` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SF` | *Active* → true. |
| 65 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SD` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SD` | *Active* → true. |
| 66 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LCDG` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.LCDG` | *Active* → true. |
| 67 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.TF` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.TF` | *Active* → true. |
| 68 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SUF` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.SUF` | *Active* → true. |
| 69 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MEM` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.MEM` | *Active* → true. |
| 70 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DACT` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.DACT` | *Active* → true. |
| 71 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DIS` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.DIS` | *Active* → true. |
| 72 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MIS` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.MIS` | *Active* → true. |
| 73 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.PEE` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.PEE` | *Active* → true. |
| 74 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.RDI` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.RDI` | *Active* → true. |
| 75 | `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.ROGUE` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Alarm.ROGUE` | *Active* → true. |
| 76 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.ID` | *PhysicalMedia row index* | Direct copy. |
| 77 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Identifier` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Cage` | *SFP* → 3; *BoB* is rejected. |
| 78 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorName` | `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleVendor` | Direct copy. |
| 79 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorPartNumber` | `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleName` | Best match: copied as-is; the HAL describes the field as the optical module name, BBF expects the SFF-8472 "Vendor PN". |
| 80 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorRevision` | `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleVersion` | Best match: copied as-is; the HAL describes the field as the module hardware version, BBF expects the SFF-8472 "Vendor rev". |
| 81 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.PONMode` | `Device.X_RDK_ONT.PhysicalMedia.{i}.PonMode` | Mapped to *G-PON*, *XG-PON*, *NG-PON2*, *XGS-PON*; `Unknown` if `PonModeValid` is false. |
| 82 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Connector` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Connector` | Direct copy. |
| 83 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateDownstream` | `Device.X_RDK_ONT.PhysicalMedia.{i}.NominalBitRateDownstream` | Passed through without unit conversion. |
| 84 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateUpstream` | `Device.X_RDK_ONT.PhysicalMedia.{i}.NominalBitRateUpstream` | Passed through without unit conversion. |
| 85 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.RxPower` | `Device.X_RDK_ONT.PhysicalMedia.{i}.RxPower.SignalLevel` | Passed through without unit conversion. |
| 86 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.TxPower` | `Device.X_RDK_ONT.PhysicalMedia.{i}.TxPower.SignalLevel` | Passed through without unit conversion. |
| 87 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Voltage` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Voltage.VoltageLevel` | Negative values are rejected. |
| 88 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Bias` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Bias.CurrentBias` | Passed through without unit conversion. |
| 89 | `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Temperature` | `Device.X_RDK_ONT.PhysicalMedia.{i}.Temperature.CurrentTemp` | 0.1 °C → °C (÷10, rounded). HAL values below −2740 are rejected. |

### B.2 Unsupported `Device.XPON` Source Gaps

No unsupported Appendix A parameter currently has existing, equivalent `X_RDK_ONT` data ready to wire. The three earlier candidates — `ANI.{i}.PONMode`, `ANI.{i}.TC.PM.GEM.FramesSent` and `ANI.{i}.TC.PM.GEM.FramesReceived` — are now supported (§1.1, B.1).

| Required source | Appendix A coverage |
|---|---|
| Explicit GEM port type and G.988 direction; per-port encryption-key errors and payload/byte counters | Port type becomes exact, `Direction` becomes BBF-compliant, `TC.PM.GEM.KeyErrors` and candidate ANI byte counters may be supported. |
| PhysicalMedia `LODS` alarm | `TC.Alarms.LODS`. |
| Framing-aware VEIP/Ethernet PM with direction-specific counters | Missing EthernetUNI statistics and closer byte/error/discard sources. A direction convention and source policy are required. |
| SFF-8472 Vendor PN and Vendor rev | `Transceiver.VendorPartNumber` and `VendorRevision` become exact instead of best matches. |
| ONU identity, software-image inventory and power-management data | ONU identity, software-image table, power capability/status and power-management intervals. |
| ANI-level monotonic GEM/Ethernet counters, `RangingTime` and `UnknownProfile` | Remaining ANI statistics and unsupported PLOAM/PHY counters. |
| Authentication provisioning data | `TC.Authentication.Password` / `HexadecimalPassword`; any future implementation requires an appropriate secure design. |

Broadcom-only diagnostic candidates such as GEM allocation ID, WAN/TC status and additional TR-69 fields have no `Device.XPON` target and remain future RDK-extension work only. A value is not usable until its HAL path, scope, units and DML ownership are defined and verified.

## References

- BBF TR-181 Issue 2 Amendment 21 — Device Data Model (`Device.XPON`)
- ITU-T G.984.3 (GPON TC), G.987.3 (XG-PON TC), G.9807.1 (XGS-PON), G.989.3 (NG-PON2) — activation states and alarms
- RDK T2 Telemetry Framework (`telemetry_busmessage_sender.h`)
- GPON Manager data model `config/RdkGponManager.xml`
- GPON architecture and telemetry design `docs/07_Architecture_Design.md`
