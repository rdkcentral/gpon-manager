# GPON Manager — TR-181 and Telemetry Acceptance Criteria

**MoSCoW keys:** **MUST**: required for acceptance. **SHOULD**: expected, but a documented exception is acceptable. **COULD**: optional. **WON'T**: explicitly out of scope for this story.

## Part 1 — Telemetry (T2) Acceptance Criteria

User story: GPON Manager sends RDK Telemetry 2.0 (T2) events for GPON/XGS-PON ONU activation, WAN interface link, PhysicalMedia alarms, lifecycle and runtime errors, so field issues can be monitored and correlated from the cloud.

**Scope:** the 38 supported `XPON_*` events. Event names, priorities and formats are defined in the GPON Manager TR-181 & Telemetry Reference (`docs/08_TR181_Telemetry_Reference.md` §2).

**Calls:** events without a value use `t2_event_d("<marker>", 1)`. Events with a value use `t2_event_s("<marker>", "<value>")`.

**Formatting:** DML paths, event values, and identifiers use `inline code`.

---

1. GPON Manager MUST send T2 events to monitor ONU activation (PLOAM) state changes. Events MUST be edge-detected in the HAL push event callback only; polled reads MUST NOT raise them.

1.1. GPON Manager MUST send a T2 event when the ONU activation state changes, for every change. This event MUST be sent first, before any milestone event below.  
1.1.1. Event Name: XPON_ONU_STATE_CHANGE  
1.1.2. Event Arguments(STATE): `From=O<a>,To=O<b>`, where a and b are 1–9 (e.g. From=O4,To=O5)  
1.1.3. Example: `t2_event_s("XPON_ONU_STATE_CHANGE", "From=O4,To=O5")`  
1.1.4. Priority: Info  
1.1.5. Timing: MUST be raised within 1 second of the HAL `Device.X_RDK_ONT.Ploam.RegistrationState` push event (`eventcb_PloamRegistrationState`).  

1.2. GPON Manager MUST send the applicable ONU milestone T2 event for supported PLOAM state transitions. The milestone event MUST follow `XPON_ONU_STATE_CHANGE` and MUST be raised within 1 second of the HAL `Device.X_RDK_ONT.Ploam.RegistrationState` push event (`eventcb_PloamRegistrationState`).  
1.2.1. Example milestone events:
* `XPON_ONU_LOS`
* `XPON_ONU_DOWNSTREAM_SIGNAL_DETECTED`
* `XPON_ONU_REGISTRATION`
* `XPON_ONU_DEREGISTRATION`
* `XPON_ONU_EMERGENCY_STOP`
* `XPON_ONU_EMERGENCY_STOP_CLEARED`
1.2.2. Event Arguments: None. Example: `t2_event_d("XPON_ONU_REGISTRATION", 1)`.  
1.2.3. Detailed transition rules, event meanings and priorities are defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.1 and §2.6.  

2. GPON Manager MUST send T2 events to monitor GPON WAN (VEIP) interface link and administrative status.

2.1. GPON Manager MUST send a T2 event when a VEIP interface comes up and WAN Manager has been told.  
2.1.1. Event Name: XPON_INTF_LINK_UP  
2.1.2. Event Arguments(INTERFACE): `Interface=<ifname>`, `unknown` when the name is empty (e.g. Interface=veip0)  
2.1.3. Example: `t2_event_s("XPON_INTF_LINK_UP", "Interface=veip0")`  
2.1.4. Priority: Info  
2.1.5. Timing: MUST be raised within 1 second of the link state machine transition, after WAN Manager has been told.  

2.2. GPON Manager MUST send a T2 event when a VEIP interface goes down and WAN Manager has been told.  
2.2.1. Event Name: XPON_INTF_LINK_DOWN  
2.2.2. Event Arguments(INTERFACE): `Interface=<ifname>`, `unknown` when the name is empty (e.g. Interface=veip0)  
2.2.3. Example: `t2_event_s("XPON_INTF_LINK_DOWN", "Interface=veip0")`  
2.2.4. Priority: Warning  
2.2.5. Timing: MUST be raised within 1 second of the link state machine transition, after WAN Manager has been told.  

2.3. GPON Manager MUST send a T2 event when the first VEIP interface comes up after all were down (0→1 links up).  
2.3.1. Event Name: XPON_PHY_STATUS_UP  
2.3.2. Event Arguments: None  
2.3.3. Example: `t2_event_d("XPON_PHY_STATUS_UP", 1)`  
2.3.4. Priority: Info  
2.3.5. Timing: MUST be raised within 1 second of the link state machine transition, after WAN Manager has been told.  

2.4. GPON Manager MUST send a T2 event when the last VEIP interface goes down (1→0 links up). The ONU has no WAN connectivity.  
2.4.1. Event Name: XPON_PHY_STATUS_DOWN  
2.4.2. Event Arguments: None  
2.4.3. Example: `t2_event_d("XPON_PHY_STATUS_DOWN", 1)`  
2.4.4. Priority: Critical  
2.4.5. Timing: MUST be raised within 1 second of the link state machine transition, after WAN Manager has been told.  

2.5. GPON Manager MUST send a T2 event when the OLT unlocks a VEIP over OMCI (AdministrativeState Lock→Unlock). The first event is compared with the state read from the HAL at start-up, so the first Unlock after a cold boot MUST raise this event, and a GponManager restart with the VEIP already Unlock MUST NOT.  
2.5.1. Event Name: XPON_INTF_ADMIN_UNLOCK  
2.5.2. Event Arguments(INTERFACE,VEIP): `Interface=<ifname>,Veip=<n>`, where n is the Veip instance and ifname is `unknown` when empty (e.g. `Interface=veip0,Veip=1`)  
2.5.3. Example: `t2_event_s("XPON_INTF_ADMIN_UNLOCK", "Interface=veip0,Veip=1")`  
2.5.4. Priority: Info  
2.5.5. Timing: MUST be raised within 1 second of the HAL `Device.X_RDK_ONT.Veip.{i}.AdministrativeState` push event (`eventcb_VeipAdministrativeState`).  

2.6. GPON Manager MUST send a T2 event when the OLT locks a VEIP over OMCI (AdministrativeState Unlock→Lock).  
2.6.1. Event Name: XPON_INTF_ADMIN_LOCK  
2.6.2. Event Arguments(INTERFACE,VEIP): `Interface=<ifname>,Veip=<n>`, where n is the Veip instance and ifname is `unknown` when empty (e.g. `Interface=veip0,Veip=1`)  
2.6.3. Example: `t2_event_s("XPON_INTF_ADMIN_LOCK", "Interface=veip0,Veip=1")`  
2.6.4. Priority: Warning  
2.6.5. Timing: MUST be raised within 1 second of the HAL `Device.X_RDK_ONT.Veip.{i}.AdministrativeState` push event (`eventcb_VeipAdministrativeState`).  

3. GPON Manager MUST send one T2 event for each supported PhysicalMedia alarm transition.

3.1. GPON Manager MUST report both RAISED (Inactive→Active) and CLEARED (Active→Inactive) edges independently for every alarm and MUST NOT emit an event for an unchanged alarm. The event MUST be raised within 1 second of the PhysicalMedia alarm HAL push event.  
3.1.1. Event Arguments: `RAISED,PM=<n>` or `CLEARED,PM=<n>`.  
3.1.2. Example events: `XPON_ALARM_LOS`, `XPON_ALARM_LOF`, `XPON_ALARM_SF`, `XPON_ALARM_SD`, `XPON_ALARM_LCDG`, `XPON_ALARM_TF`, `XPON_ALARM_SUF`, `XPON_ALARM_MEM`, `XPON_ALARM_DACT`, `XPON_ALARM_DIS`, `XPON_ALARM_MIS`, `XPON_ALARM_PEE`, `XPON_ALARM_RDI`, and `XPON_ALARM_ROGUE`.  
3.1.3. Example: `t2_event_s("XPON_ALARM_LOS", "RAISED,PM=1")`.  
3.1.4. Detailed alarm meanings and priorities are defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.3.  

4. GPON Manager MUST send the applicable T2 event for each supported system lifecycle transition, condition, or runtime error.

4.1. GPON Manager MUST emit the matching lifecycle event once at the relevant initialization, shutdown or PON-mode condition.  
4.1.1. Example events: `XPON_SYSTEM_INIT_SUCCESS`, `XPON_SYSTEM_INIT_FAILURE`, `XPON_SYSTEM_SHUTDOWN`, and `XPON_SYSTEM_HAL_WRONG_PON_MODE`.  
4.1.2. Event behavior: initialization events cover successful or failed component initialization, shutdown covers the graceful interactive shutdown path, and wrong-PON-mode reporting MUST be latched until a valid ITU PON mode re-arms it.  
4.1.3. Event Arguments: None. Example: `t2_event_d("XPON_SYSTEM_INIT_SUCCESS", 1)`.  
4.1.4. Detailed lifecycle event meanings and priorities are defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.4.  

4.2. GPON Manager MUST report each HAL, RBUS, or VEIP state-machine failure with its corresponding error marker. Repeating failure paths MUST be latched so a persistent failure emits one event per failure streak.  
4.2.1. Example events:
* `XPON_ERROR_HAL_CALL_FAILED` — JSON-HAL client or HAL operation failure.
* `XPON_ERROR_HAL_EVENT_SUBSCRIBE_FAILED` — HAL event subscription failure.
* `XPON_ERROR_HAL_EVENT_PARSE_FAILED` — HAL event parsing or mapping failure.
* `XPON_ERROR_STATS_COLLECTION_FAILED` — bulk HAL data read failure.
* `XPON_ERROR_RBUS_PUBLISH_FAILED` — WAN Manager PHY status publication failure.
* `XPON_ERROR_RBUS_REGISTER_FAILED` — optional `Device.XPON` RBUS provider registration failure.
* `XPON_ERROR_STATE_MACHINE_START_FAILED` — VEIP link state-machine startup failure.
4.2.2. Event Arguments: None. Example: `t2_event_d("XPON_ERROR_HAL_CALL_FAILED", 1)`.  
4.2.3. Detailed failure conditions, priorities and latch behavior are defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.5.  

The detailed ONU state-to-event mapping is defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.6. Common telemetry behavior is defined in [07_Architecture_Design.md](07_Architecture_Design.md).

---

## Part 2 — TR-181 Data Model Acceptance Criteria

User story: GPON Manager exposes the GPON/XGS-PON ONU state, statistics and configuration through the BBF TR-181 `Device.XPON` data model, with the RDK optical module name and hardware version exposed through their existing parameters.

**Scope:** 86 supported BBF `Device.XPON` parameters and the RDK `PhysicalMedia.{i}.ModuleName` and `PhysicalMedia.{i}.ModuleVersion` parameters are covered. Unsupported `Device.XPON` parameters and all other RDK parameters are out of scope.

**Field meanings:** *Factory Default Value* is the value GPON Manager reports before the HAL provides data.

---

5. GPON Manager MUST implement the supported BBF TR-181 `Device.XPON` data model and the RDK optical module name and hardware version criteria identified in this document.

5.1. GPON Manager MUST register the supported BBF TR-181 2.21 `Device.XPON` parameters as an RBUS data provider (`GponManager.XPON`) at start-up. Unsupported parameters MUST NOT be registered and MUST remain listed in the TR-181 reference.  
5.1.1. Registration failure MUST NOT stop GPON Manager, and `XPON_ERROR_RBUS_REGISTER_FAILED` MUST be raised.

5.2. GPON Manager MUST read the vendor HAL through the JSON-HAL client and cache each HAL table for at most `XPON_CACHE_TTL_SEC` (default 10 s).  

6. GPON Manager MUST implement the following BBF `Device.XPON` parameters: XPON Root, ONU & EthernetUNI.

6.1. GPON Manager MUST report `ONUNumberOfEntries`: number of entries in the ONU table.  
6.1.1. Data Model Name: `Device.XPON.ONUNumberOfEntries`  
6.1.2. Type: unsignedInt  
6.1.3. Access: Read  
6.1.4. Persistence: No  
6.1.5. Factory Default Value: 1  
6.1.6. Valid Range: Fixed value  
6.1.7. Example: 1  
6.1.8. Usage: Number of entries in the ONU table. Always 1.  

6.2. GPON Manager MUST report `SoftwareImageNumberOfEntries`: number of entries in the SoftwareImage table.  
6.2.1. Data Model Name: `Device.XPON.ONU.{i}.SoftwareImageNumberOfEntries`  
6.2.2. Type: unsignedInt  
6.2.3. Access: Read  
6.2.4. Persistence: No  
6.2.5. Factory Default Value: 0  
6.2.6. Valid Range: Fixed value  
6.2.7. Example: 0  
6.2.8. Usage: Number of entries in the SoftwareImage table. Always 0 — no software-image rows are registered.  

6.3. GPON Manager MUST report `EthernetUNINumberOfEntries`: number of entries in the EthernetUNI table.  
6.3.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNINumberOfEntries`  
6.3.2. Type: unsignedInt  
6.3.3. Access: Read  
6.3.4. Persistence: No  
6.3.5. Factory Default Value: 0  
6.3.6. Valid Range: 0 – 2  
6.3.7. Example: 1  
6.3.8. Usage: Number of entries in the EthernetUNI table. Number of VEIP interfaces.  

6.4. GPON Manager MUST report `ANINumberOfEntries`: number of entries in the ANI table.  
6.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANINumberOfEntries`  
6.4.2. Type: unsignedInt  
6.4.3. Access: Read  
6.4.4. Persistence: No  
6.4.5. Factory Default Value: 1  
6.4.6. Valid Range: Fixed value  
6.4.7. Example: 1  
6.4.8. Usage: Number of entries in the ANI table. Always 1.  

6.5. GPON Manager MUST report `Enable`: enables or disables this ONU.  
6.5.1. Data Model Name: `Device.XPON.ONU.{i}.Enable`  
6.5.2. Type: boolean  
6.5.3. Access: Read (Note: BBF defines Read/Write; a set returns RBUS_ERROR_NOT_WRITABLE)
6.5.4. Persistence: No  
6.5.5. Factory Default Value: false (until the JSON-HAL client connects)  
6.5.6. Valid Range: true | false  
6.5.7. Example: true  
6.5.8. Usage: Enables or disables this ONU. true while GPON Manager is connected to the PON stack, otherwise false. Note: Read-only (BBF: Read/Write).  

6.6. GPON Manager MUST report `Name`: the textual name of the ONU as assigned by the CPE.  
6.6.1. Data Model Name: `Device.XPON.ONU.{i}.Name`  
6.6.2. Type: string  
6.6.3. Access: Read  
6.6.4. Persistence: No  
6.6.5. Factory Default Value: ONU1  
6.6.6. Valid Range: Fixed value  
6.6.7. Example: ONU1  
6.6.8. Usage: The textual name of the ONU as assigned by the CPE. Always `ONU<i>`.  

6.7. GPON Manager MUST report `Enable`: indicates whether this interface is enabled or not.  
6.7.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Enable`  
6.7.2. Type: boolean  
6.7.3. Access: Read  
6.7.4. Persistence: No  
6.7.5. Factory Default Value: false (VEIP AdministrativeState Lock)  
6.7.6. Valid Range: true (Unlock) | false (Lock)  
6.7.7. Example: true  
6.7.8. Usage: Indicates whether this interface is enabled or not. Unlock → true, Lock → false. Telemetry: Every change raises XPON_INTF_ADMIN_LOCK / _UNLOCK.  

6.8. GPON Manager MUST report `Status`: the current operational state of the interface.  
6.8.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Status`  
6.8.2. Type: string  
6.8.3. Access: Read  
6.8.4. Persistence: No  
6.8.5. Factory Default Value: Unknown  
6.8.6. Valid Range: Up, Down, Unknown, Dormant, NotPresent, LowerLayerDown, Error  
6.8.7. Example: Up  
6.8.8. Usage: The current operational state of the interface. Telemetry: Up/Down changes raise the XPON_INTF_LINK_* / XPON_PHY_STATUS_* events.  

6.9. GPON Manager MUST report `Name`: the textual name of the interface as assigned by the CPE.  
6.9.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Name`  
6.9.2. Type: string  
6.9.3. Access: Read  
6.9.4. Persistence: No  
6.9.5. Factory Default Value: Empty string  
6.9.6. Valid Range: ≤ 64 chars  
6.9.7. Example: veip0  
6.9.8. Usage: The textual name of the interface as assigned by the CPE. Telemetry: Carried as `Interface=<name>` in XPON_INTF_LINK_*.  

6.10. GPON Manager MUST report `ANIs`: references all associated ANI interfaces.  
6.10.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.ANIs`  
6.10.2. Type: `list<string>`  
6.10.3. Access: Read  
6.10.4. Persistence: No  
6.10.5. Factory Default Value: Device.XPON.ONU.1.ANI.1  
6.10.6. Valid Range: Fixed value  
6.10.7. Example: Device.XPON.ONU.1.ANI.1  
6.10.8. Usage: References all associated ANI interfaces. Always Device.XPON.ONU.1.ANI.1.  

6.11. GPON Manager MUST report `InterdomainID`: string to identify the associated service in the ONU management domain to the TR-181 management domain.  
6.11.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainID`  
6.11.2. Type: string  
6.11.3. Access: Read  
6.11.4. Persistence: No  
6.11.5. Factory Default Value: (VEIP,0)  
6.11.6. Valid Range: ≤ 256 chars, formatted `(VEIP,<MeId>)`  
6.11.7. Example: (VEIP,1025)  
6.11.8. Usage: String to identify the associated service in the ONU management domain to the TR-181 management domain. Formatted as `(VEIP,<MeId>)`.  

6.12. GPON Manager MUST report `InterdomainName`: string that provides an additional way to identify the associated service to the TR-181 management domain.  
6.12.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.InterdomainName`  
6.12.2. Type: string  
6.12.3. Access: Read  
6.12.4. Persistence: No  
6.12.5. Factory Default Value: Empty string  
6.12.6. Valid Range: ≤ 25 chars  
6.12.7. Example: VEIP_1  
6.12.8. Usage: String that provides an additional way to identify the associated service to the TR-181 management domain.  

6.13. GPON Manager MUST report `Alias`: unique, non-volatile alias for this instance.  
6.13.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Alias`  
6.13.2. Type: _AliasCWMP  
6.13.3. Access: Read (Note: BBF defines Read/Write; a set returns RBUS_ERROR_NOT_WRITABLE)
6.13.4. Persistence: No  
6.13.5. Factory Default Value: `cpe-VEIP<i>` (VEIP interface name not yet known)  
6.13.6. Valid Range: Maximum string length: 64 bytes  
6.13.7. Example: cpe-VEIP0  
6.13.8. Usage: Unique, non-volatile alias for this instance. cpe- + upper-case VEIP interface name; `cpe-VEIP<i>` if the name is empty. Note: Read-only (BBF: Read/Write).  

6.14. GPON Manager MUST report `Description`: a user-friendly description of the interface.  
6.14.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Description`  
6.14.2. Type: string  
6.14.3. Access: Read (Note: BBF defines Read/Write; a set returns RBUS_ERROR_NOT_WRITABLE)
6.14.4. Persistence: No  
6.14.5. Factory Default Value: GPON VEIP WAN interface `cpe-VEIP<i>`  
6.14.6. Valid Range: Maximum string length: 256 bytes  
6.14.7. Example: GPON VEIP WAN interface cpe-VEIP0  
6.14.8. Usage: A user-friendly description of the interface. GPON VEIP WAN interface `<Alias>`. Note: Read-only (BBF: Read/Write).  

6.15. GPON Manager MUST report `LastChange`: the accumulated time in seconds since the interface entered its current operational state.  
6.15.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.LastChange`  
6.15.2. Type: unsignedInt  
6.15.3. Access: Read  
6.15.4. Persistence: No  
6.15.5. Factory Default Value: 0  
6.15.6. Valid Range: Seconds, 0 – 2^32−1  
6.15.7. Example: 3600  
6.15.8. Usage: The accumulated time in seconds since the interface entered its current operational state. Seconds since Status last changed, or since the row was created. Starts again from 0 when GPON Manager restarts.  

6.16. GPON Manager MUST report `LowerLayers`: comma-separated list of references to the interface objects stacked immediately below this one.  
6.16.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.LowerLayers`  
6.16.2. Type: `list<string>`  
6.16.3. Access: Read (Note: BBF defines Read/Write; a set returns RBUS_ERROR_NOT_WRITABLE)
6.16.4. Persistence: No  
6.16.5. Factory Default Value: Empty string  
6.16.6. Valid Range: Fixed value  
6.16.7. Example: Empty string  
6.16.8. Usage: Comma-separated list of references to the interface objects stacked immediately below this one. Always empty: BBF expects LowerLayers not to be used for EthernetUNI. Note: Read-only (BBF: Read/Write).  

6.17. GPON Manager MUST report `Upstream`: indicates whether the interface points towards the Internet (true) or towards End Devices (false).  
6.17.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Upstream`  
6.17.2. Type: boolean  
6.17.3. Access: Read  
6.17.4. Persistence: No  
6.17.5. Factory Default Value: true  
6.17.6. Valid Range: Fixed value  
6.17.7. Example: true  
6.17.8. Usage: Indicates whether the interface points towards the Internet (true) or towards End Devices (false). Always true: the VEIP is the gateway WAN interface.  

6.18. GPON Manager MUST report `BytesSent`: the total number of bytes transmitted out of the interface, including framing characters.  
6.18.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesSent`  
6.18.2. Type: StatsCounter64  
6.18.3. Access: Read  
6.18.4. Persistence: No  
6.18.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.18.6. Valid Range: 0 – 2^64−1 (cumulative)  
6.18.7. Example: 123456789  
6.18.8. Usage: The total number of bytes transmitted out of the interface, including framing characters. Linux counters exclude the Ethernet preamble and FCS, so values are slightly lower than a framing-inclusive count.  

6.19. GPON Manager MUST report `BytesReceived`: the total number of bytes received on the interface, including framing characters.  
6.19.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.BytesReceived`  
6.19.2. Type: StatsCounter64  
6.19.3. Access: Read  
6.19.4. Persistence: No  
6.19.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.19.6. Valid Range: 0 – 2^64−1 (cumulative)  
6.19.7. Example: 987654321  
6.19.8. Usage: The total number of bytes received on the interface, including framing characters. Linux counters exclude the Ethernet preamble and FCS, so values are slightly lower than a framing-inclusive count.  

6.20. GPON Manager MUST report `PacketsSent`: the total number of packets transmitted out of the interface.  
6.20.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsSent`  
6.20.2. Type: StatsCounter64  
6.20.3. Access: Read  
6.20.4. Persistence: No  
6.20.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.20.6. Valid Range: 0 – 2^64−1 (cumulative)  
6.20.7. Example: 120000  
6.20.8. Usage: The total number of packets transmitted out of the interface.  

6.21. GPON Manager MUST report `PacketsReceived`: the total number of packets received on the interface.  
6.21.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.PacketsReceived`  
6.21.2. Type: StatsCounter64  
6.21.3. Access: Read  
6.21.4. Persistence: No  
6.21.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.21.6. Valid Range: 0 – 2^64−1 (cumulative)  
6.21.7. Example: 450000  
6.21.8. Usage: The total number of packets received on the interface.  

6.22. GPON Manager MUST report `ErrorsSent`: the total number of outbound packets that could not be transmitted because of errors.  
6.22.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsSent`  
6.22.2. Type: StatsCounter32  
6.22.3. Access: Read  
6.22.4. Persistence: No  
6.22.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.22.6. Valid Range: 0 – 2^32−1 (cumulative, wraps)  
6.22.7. Example: 0  
6.22.8. Usage: The total number of outbound packets that could not be transmitted because of errors. 32-bit counter; wraps.  

6.23. GPON Manager MUST report `ErrorsReceived`: the total number of inbound packets that contained errors preventing them from being delivered to a higher-layer protocol.  
6.23.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.ErrorsReceived`  
6.23.2. Type: StatsCounter32  
6.23.3. Access: Read  
6.23.4. Persistence: No  
6.23.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.23.6. Valid Range: 0 – 2^32−1 (cumulative, wraps)  
6.23.7. Example: 0  
6.23.8. Usage: The total number of inbound packets that contained errors preventing them from being delivered to a higher-layer protocol. 32-bit counter; wraps.  

6.24. GPON Manager MUST report `DiscardPacketsSent`: the total number of outbound packets which were chosen to be discarded even though no errors had been detected to prevent their being transmitted.  
6.24.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsSent`  
6.24.2. Type: StatsCounter32  
6.24.3. Access: Read  
6.24.4. Persistence: No  
6.24.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.24.6. Valid Range: 0 – 2^32−1 (cumulative, wraps)  
6.24.7. Example: 0  
6.24.8. Usage: The total number of outbound packets which were chosen to be discarded even though no errors had been detected to prevent their being transmitted. 32-bit counter; wraps.  

6.25. GPON Manager MUST report `DiscardPacketsReceived`: the total number of inbound packets which were chosen to be discarded even though no errors had been detected to prevent their being delivered.  
6.25.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.DiscardPacketsReceived`  
6.25.2. Type: StatsCounter32  
6.25.3. Access: Read  
6.25.4. Persistence: No  
6.25.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.25.6. Valid Range: 0 – 2^32−1 (cumulative, wraps)  
6.25.7. Example: 0  
6.25.8. Usage: The total number of inbound packets which were chosen to be discarded even though no errors had been detected to prevent their being delivered. 32-bit counter; wraps.  

6.26. GPON Manager MUST report `MulticastPacketsReceived`: the total number of received packets, delivered by this layer to a higher layer, which were addressed to a multicast address at this layer.  
6.26.1. Data Model Name: `Device.XPON.ONU.{i}.EthernetUNI.{i}.Stats.MulticastPacketsReceived`  
6.26.2. Type: StatsCounter64  
6.26.3. Access: Read  
6.26.4. Persistence: No  
6.26.5. Factory Default Value: None. The get is rejected until the VEIP interface exists in Linux  
6.26.6. Valid Range: 0 – 2^64−1 (cumulative)  
6.26.7. Example: 1500  
6.26.8. Usage: The total number of received packets, delivered by this layer to a higher layer, which were addressed to a multicast address at this layer.  

7. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.

7.1. GPON Manager MUST report `Enable`: enables or disables the interface.  
7.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Enable`  
7.1.2. Type: boolean  
7.1.3. Access: Read (Note: BBF defines Read/Write; a set returns RBUS_ERROR_NOT_WRITABLE)
7.1.4. Persistence: No  
7.1.5. Factory Default Value: false  
7.1.6. Valid Range: true | false  
7.1.7. Example: true  
7.1.8. Usage: Enables or disables the interface. If disabled, the device should force the ONU state of this ANI to O1 (Initial state). Note: Read-only (BBF: Read/Write) because writing false would switch the PON link off.  

7.2. GPON Manager MUST report `Status`: the current operational state of the interface.  
7.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Status`  
7.2.2. Type: string  
7.2.3. Access: Read  
7.2.4. Persistence: No  
7.2.5. Factory Default Value: NotPresent  
7.2.6. Valid Range: Up, Down, Unknown, Dormant, NotPresent, Error, NotAllowed. NotAllowed is never reported; a HAL LowerLayerDown fails the get.  
7.2.7. Example: Up  
7.2.8. Usage: The current operational state of the interface. Taken from the active optical module.  

7.3. GPON Manager MUST report `Alias`: unique, non-volatile alias for this instance.  
7.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Alias`  
7.3.2. Type: _AliasCWMP  
7.3.3. Access: Read (Note: BBF defines writeOnceReadOnly; a set returns RBUS_ERROR_NOT_WRITABLE)
7.3.4. Persistence: No  
7.3.5. Factory Default Value: Empty string  
7.3.6. Valid Range: ≤ 64 chars  
7.3.7. Example: cpe-ani-1  
7.3.8. Usage: Unique, non-volatile alias for this instance. Note: Read-only (BBF: writeOnceReadOnly).  

7.4. GPON Manager MUST report `LastChange`: the accumulated time in seconds since the interface entered its current operational state.  
7.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.LastChange`  
7.4.2. Type: unsignedInt  
7.4.3. Access: Read  
7.4.4. Persistence: No  
7.4.5. Factory Default Value: 0  
7.4.6. Valid Range: Seconds, 0 – 2^32−1  
7.4.7. Example: 3600  
7.4.8. Usage: The accumulated time in seconds since the interface entered its current operational state. Seconds since Status last changed, or since the row was created. Starts again from 0 when GPON Manager restarts.  

7.5. GPON Manager MUST report `TransceiverNumberOfEntries`: number of entries in the Transceiver table.  
7.5.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TransceiverNumberOfEntries`  
7.5.2. Type: unsignedInt  
7.5.3. Access: Read  
7.5.4. Persistence: No  
7.5.5. Factory Default Value: 0  
7.5.6. Valid Range: 0 – 2  
7.5.7. Example: 1  
7.5.8. Usage: Number of entries in the Transceiver table. Number of optical modules.  

7.6. GPON Manager MUST report `Name`: the textual name of the ANI entry as assigned by the CPE.  
7.6.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Name`  
7.6.2. Type: string  
7.6.3. Access: Read  
7.6.4. Persistence: No  
7.6.5. Factory Default Value: ANI1  
7.6.6. Valid Range: Fixed value  
7.6.7. Example: ANI1  
7.6.8. Usage: The textual name of the ANI entry as assigned by the CPE. Always `ANI<i>`.  

7.7. GPON Manager MUST report `PONMode`: PON mode, defines the detected or configured PON mode of the ANI.  
7.7.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.PONMode`  
7.7.2. Type: string  
7.7.3. Access: Read  
7.7.4. Persistence: No  
7.7.5. Factory Default Value: Unknown  
7.7.6. Valid Range: Unknown | G-PON | XG-PON | NG-PON2 | XGS-PON  
7.7.7. Example: XGS-PON  
7.7.8. Usage: PON mode, defines the detected or configured PON mode of the ANI. Same mapping as Transceiver.{i}.PONMode, taken from the active optical module; Unknown if there is no single active module or the PON mode is not valid.  

7.8. GPON Manager MUST report `SFPReferenceList`: small-form Factor Pluggable (SFP) entries associated with this interface.  
7.8.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.SFPReferenceList`  
7.8.2. Type: `list<string>`  
7.8.3. Access: Read  
7.8.4. Persistence: No  
7.8.5. Factory Default Value: Empty string  
7.8.6. Valid Range: Fixed value  
7.8.7. Example: Empty string  
7.8.8. Usage: Small-form Factor Pluggable (SFP) entries associated with this interface. Always empty: Device.SFPs.SFPCage.{i} is not implemented on this platform.  

8. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.TC — ONU Activation.

8.1. GPON Manager MUST report `ONUState`: ONU activation state.  
8.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUState`  
8.1.2. Type: string  
8.1.3. Access: Read  
8.1.4. Persistence: No  
8.1.5. Factory Default Value: O1  
8.1.6. Valid Range: O1, O2, O3, O2-3, O4, O5, O6, O7, O8, O9. O2-3 is never reported  
8.1.7. Example: O5 (Operation)  
8.1.8. Usage: ONU activation state. O1–O9 (the BBF combined O2-3 value is never reported). Telemetry: Every change raises `XPON_ONU_STATE_CHANGE` (`From=O<a>,To=O<b>`). Milestone transitions (leaving O1, falling back to O1, entering O6/O7, leaving O7, entering/leaving O5) also raise the specific `XPON_ONU_*` events.  

8.2. GPON Manager MUST report `VendorID`: identifies the vendor of the ONU.  
8.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.VendorID`  
8.2.2. Type: string  
8.2.3. Access: Read  
8.2.4. Persistence: No  
8.2.5. Factory Default Value: Empty string  
8.2.6. Valid Range: 4 chars  
8.2.7. Example: ALCL  
8.2.8. Usage: Identifies the vendor of the ONU.  

8.3. GPON Manager MUST report `SerialNumber`: represents the combination of the Vendor-ID and the Vendor-specific serial number (VSSN).  
8.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.SerialNumber`  
8.3.2. Type: string  
8.3.3. Access: Read  
8.3.4. Persistence: No  
8.3.5. Factory Default Value: None. The get is rejected until the HAL reports a serial number  
8.3.6. Valid Range: 12 chars (4-char VendorID + 8 hex-digit VSSN)  
8.3.7. Example: ALCLB1234567  
8.3.8. Usage: Represents the combination of the Vendor-ID and the Vendor-specific serial number (VSSN).  

8.4. GPON Manager MUST report `ONUID`: identifier that the OLT assigns to this ANI during the activation.  
8.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.ONUActivation.ONUID`  
8.4.2. Type: unsignedInt  
8.4.3. Access: Read  
8.4.4. Persistence: No  
8.4.5. Factory Default Value: 0  
8.4.6. Valid Range: 0 – 1022 (G-PON uses 0 – 253)  
8.4.7. Example: 1  
8.4.8. Usage: Identifier that the OLT assigns to this ANI during the activation.  

9. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.TC — Performance Monitoring (PHY / GEM / PLOAM / OMCI).

9.1. GPON Manager MUST report `CorrectedFECBytes`: the number of bytes that were corrected by the FEC function.  
9.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECBytes`  
9.1.2. Type: StatsCounter64  
9.1.3. Access: Read  
9.1.4. Persistence: No  
9.1.5. Factory Default Value: 0  
9.1.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.1.7. Example: 1048576  
9.1.8. Usage: The number of bytes that were corrected by the FEC function.  

9.2. GPON Manager MUST report `CorrectedFECCodewords`: count of FEC codewords that contained errors but were corrected by the FEC function.  
9.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.CorrectedFECCodewords`  
9.2.2. Type: StatsCounter64  
9.2.3. Access: Read  
9.2.4. Persistence: No  
9.2.5. Factory Default Value: 0  
9.2.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.2.7. Example: 1048576  
9.2.8. Usage: Count of FEC codewords that contained errors but were corrected by the FEC function.  

9.3. GPON Manager MUST report `UncorrectableFECCodewords`: count of FEC codewords that contained errors and could not be corrected by the FEC function.  
9.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.UncorrectableFECCodewords`  
9.3.2. Type: StatsCounter64  
9.3.3. Access: Read  
9.3.4. Persistence: No  
9.3.5. Factory Default Value: 0  
9.3.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.3.7. Example: 1048576  
9.3.8. Usage: Count of FEC codewords that contained errors and could not be corrected by the FEC function.  

9.4. GPON Manager MUST report `TotalFECCodewords`: count of total received FEC codewords.  
9.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.TotalFECCodewords`  
9.4.2. Type: StatsCounter64  
9.4.3. Access: Read  
9.4.4. Persistence: No  
9.4.5. Factory Default Value: 0  
9.4.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.4.7. Example: 1048576  
9.4.8. Usage: Count of total received FEC codewords.  

9.5. GPON Manager MUST report `PSBdHECErrorCount`: HEC error in any of the fields of PSBd.  
9.5.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.PSBdHECErrorCount`  
9.5.2. Type: StatsCounter32  
9.5.3. Access: Read  
9.5.4. Persistence: No  
9.5.5. Factory Default Value: 0  
9.5.6. Valid Range: 0 – 2^32−1 (cumulative)  
9.5.7. Example: 12  
9.5.8. Usage: HEC error in any of the fields of PSBd.  

9.6. GPON Manager MUST report `HeaderHECErrorCount`: HEC errors received in the DS XGTC or FS header.  
9.6.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PHY.HeaderHECErrorCount`  
9.6.2. Type: StatsCounter32  
9.6.3. Access: Read  
9.6.4. Persistence: No  
9.6.5. Factory Default Value: 0  
9.6.6. Valid Range: 0 – 2^32−1 (cumulative)  
9.6.7. Example: 12  
9.6.8. Usage: HEC errors received in the DS XGTC or FS header. Best-match mapping.  

9.7. GPON Manager MUST report `FrameHeaderHECErrors`: XGEM frame header HEC errors.  
9.7.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FrameHeaderHECErrors`  
9.7.2. Type: StatsCounter32  
9.7.3. Access: Read  
9.7.4. Persistence: No  
9.7.5. Factory Default Value: 0  
9.7.6. Valid Range: 0 – 2^32−1 (cumulative)  
9.7.7. Example: 12  
9.7.8. Usage: XGEM frame header HEC errors. Number of events involving loss of XGEM channel delineation. Best-match mapping.  

9.8. GPON Manager MUST report `FramesSent`: total number of (X)GEM frames transmitted.  
9.8.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesSent`  
9.8.2. Type: StatsCounter64  
9.8.3. Access: Read  
9.8.4. Persistence: No  
9.8.5. Factory Default Value: 0  
9.8.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.8.7. Example: 120000  
9.8.8. Usage: Total number of (X)GEM frames transmitted. Sum over all GEM ports.  

9.9. GPON Manager MUST report `FramesReceived`: total number of (X)GEM frames received.  
9.9.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.GEM.FramesReceived`  
9.9.2. Type: StatsCounter64  
9.9.3. Access: Read  
9.9.4. Persistence: No  
9.9.5. Factory Default Value: 0  
9.9.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.9.7. Example: 450000  
9.9.8. Usage: Total number of (X)GEM frames received. Sum over all GEM ports.  

9.10. GPON Manager MUST report `MICErrors`: PLOAM MIC errors.  
9.10.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.MICErrors`  
9.10.2. Type: StatsCounter32  
9.10.3. Access: Read  
9.10.4. Persistence: No  
9.10.5. Factory Default Value: 0  
9.10.6. Valid Range: 0 – 2^32−1 (cumulative)  
9.10.7. Example: 12  
9.10.8. Usage: PLOAM MIC errors. Counter of received PLOAM messages with MIC errors.  

9.11. GPON Manager MUST report `DownstreamMessageCount`: downstream PLOAM message count.  
9.11.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.DownstreamMessageCount`  
9.11.2. Type: StatsCounter64  
9.11.3. Access: Read  
9.11.4. Persistence: No  
9.11.5. Factory Default Value: 0  
9.11.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.11.7. Example: 1048576  
9.11.8. Usage: Downstream PLOAM message count. Count of PLOAM messages sent by OLT, received by ONU, either broadcast or directed to the specific ONU-ID.  

9.12. GPON Manager MUST report `UpstreamMessageCount`: upstream PLOAM message count.  
9.12.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.PLOAM.UpstreamMessageCount`  
9.12.2. Type: StatsCounter64  
9.12.3. Access: Read  
9.12.4. Persistence: No  
9.12.5. Factory Default Value: 0  
9.12.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.12.7. Example: 1048576  
9.12.8. Usage: Upstream PLOAM message count. Count of messages (other than Acknowledgement) sent by ONU to OLT.  

9.13. GPON Manager MUST report `BaselineMessagesReceived`: OMCI baseline message count.  
9.13.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.BaselineMessagesReceived`  
9.13.2. Type: StatsCounter64  
9.13.3. Access: Read  
9.13.4. Persistence: No  
9.13.5. Factory Default Value: 0  
9.13.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.13.7. Example: 1048576  
9.13.8. Usage: OMCI baseline message count.  

9.14. GPON Manager MUST report `ExtendedMessagesReceived`: OMCI extended message count.  
9.14.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.ExtendedMessagesReceived`  
9.14.2. Type: StatsCounter64  
9.14.3. Access: Read  
9.14.4. Persistence: No  
9.14.5. Factory Default Value: 0  
9.14.6. Valid Range: 0 – 2^64−1 (cumulative)  
9.14.7. Example: 1048576  
9.14.8. Usage: OMCI extended message count.  

9.15. GPON Manager MUST report `MICErrors`: count of received OMCI messages with MIC errors.  
9.15.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PM.OMCI.MICErrors`  
9.15.2. Type: StatsCounter32  
9.15.3. Access: Read  
9.15.4. Persistence: No  
9.15.5. Factory Default Value: 0  
9.15.6. Valid Range: 0 – 2^32−1 (cumulative)  
9.15.7. Example: 12  
9.15.8. Usage: Count of received OMCI messages with MIC errors.  

10. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.TC — GEM Ports.

10.1. GPON Manager MUST report `PortNumberOfEntries`: number of entries in the Port table.  
10.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.PortNumberOfEntries`  
10.1.2. Type: unsignedInt  
10.1.3. Access: Read  
10.1.4. Persistence: No  
10.1.5. Factory Default Value: 0  
10.1.6. Valid Range: 0 – 32  
10.1.7. Example: 4  
10.1.8. Usage: Number of entries in the Port table. Number of GEM ports.  

10.2. GPON Manager MUST report `PortID`: identifies a GEM port.  
10.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortID`  
10.2.2. Type: unsignedInt  
10.2.3. Access: Read  
10.2.4. Persistence: No  
10.2.5. Factory Default Value: 0  
10.2.6. Valid Range: 0 – 65534 (G-PON uses 0 – 4095)  
10.2.7. Example: 1024  
10.2.8. Usage: Identifies a GEM port.  

10.3. GPON Manager MUST report `PortType`: GEM port type.
10.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PortType`
10.3.2. Type: string  
10.3.3. Access: Read  
10.3.4. Persistence: No  
10.3.5. Factory Default Value: multicast
10.3.6. Valid Range: unicast | multicast
10.3.7. Example: unicast
10.3.8. Usage: GEM port type. unicast for a Bidirectional port, multicast for a Unidirectional (downstream-only) port; broadcast is never reported until the HAL provides the GEM port type.

10.4. GPON Manager MUST report `FramesSent`: (X)GEM frames transmitted by this (X)GEM port.
10.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesSent`
10.4.2. Type: StatsCounter64
10.4.3. Access: Read  
10.4.4. Persistence: No  
10.4.5. Factory Default Value: 0
10.4.6. Valid Range: 0 – 2^64−1 (cumulative)
10.4.7. Example: 1048576
10.4.8. Usage: (X)GEM frames transmitted by this (X)GEM port.

10.5. GPON Manager MUST report `FramesReceived`: (X)GEM frames received by this (X)GEM port.
10.5.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.GEM.Port.{i}.PM.FramesReceived`
10.5.2. Type: StatsCounter64  
10.5.3. Access: Read  
10.5.4. Persistence: No  
10.5.5. Factory Default Value: 0  
10.5.6. Valid Range: 0 – 2^64−1 (cumulative)  
10.5.7. Example: 1048576  
10.5.8. Usage: (X)GEM frames received by this (X)GEM port.

11. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.TC — Performance Thresholds.

11.1. GPON Manager MUST report `SignalFail`: signal fail (SF) threshold.  
11.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalFail`  
11.1.2. Type: unsignedInt  
11.1.3. Access: Read  
11.1.4. Persistence: No  
11.1.5. Factory Default Value: None. The get is rejected until the HAL reports a value in range  
11.1.6. Valid Range: 3 – 8 (BER 10^−x)  
11.1.7. Example: 5  
11.1.8. Usage: Signal fail (SF) threshold. This parameter specifies the downstream bit error rate (BER) threshold to detect the SF alarm.  

11.2. GPON Manager MUST report `SignalDegrade`: signal degrade (SD) threshold.  
11.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.PerformanceThresholds.SignalDegrade`  
11.2.2. Type: unsignedInt  
11.2.3. Access: Read  
11.2.4. Persistence: No  
11.2.5. Factory Default Value: None. The get is rejected until the HAL reports a value in range  
11.2.6. Valid Range: 4 – 10 (BER 10^−x), must be > SignalFail  
11.2.7. Example: 9  
11.2.8. Usage: Signal degrade (SD) threshold. This parameter specifies the downstream BER threshold to detect the SD alarm.  

12. GPON Manager MUST implement the following BBF `Device.XPON` parameters: ANI.TC — Alarms.

12.1. GPON Manager MUST report `LOS`: loss of signal.  
12.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOS`  
12.1.2. Type: boolean  
12.1.3. Access: Read  
12.1.4. Persistence: No  
12.1.5. Factory Default Value: false  
12.1.6. Valid Range: true (Active) | false (Inactive)  
12.1.7. Example: true  
12.1.8. Usage: Loss of signal. Active = true. Telemetry: Raise/clear sends XPON_ALARM_LOS.  

12.2. GPON Manager MUST report `LOF`: loss of frame.  
12.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LOF`  
12.2.2. Type: boolean  
12.2.3. Access: Read  
12.2.4. Persistence: No  
12.2.5. Factory Default Value: false  
12.2.6. Valid Range: true (Active) | false (Inactive)  
12.2.7. Example: true  
12.2.8. Usage: Loss of frame. Active = true. Telemetry: Raise/clear sends XPON_ALARM_LOF.  

12.3. GPON Manager MUST report `SF`: signal failed.  
12.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SF`  
12.3.2. Type: boolean  
12.3.3. Access: Read  
12.3.4. Persistence: No  
12.3.5. Factory Default Value: false  
12.3.6. Valid Range: true (Active) | false (Inactive)  
12.3.7. Example: true  
12.3.8. Usage: Signal failed. Active = true. Telemetry: Raise/clear sends XPON_ALARM_SF.  

12.4. GPON Manager MUST report `SD`: signal degraded.  
12.4.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SD`  
12.4.2. Type: boolean  
12.4.3. Access: Read  
12.4.4. Persistence: No  
12.4.5. Factory Default Value: false  
12.4.6. Valid Range: true (Active) | false (Inactive)  
12.4.7. Example: true  
12.4.8. Usage: Signal degraded. Active = true. Telemetry: Raise/clear sends XPON_ALARM_SD.  

12.5. GPON Manager MUST report `LCDG`: loss of GEM channel delineation.  
12.5.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.LCDG`  
12.5.2. Type: boolean  
12.5.3. Access: Read  
12.5.4. Persistence: No  
12.5.5. Factory Default Value: false  
12.5.6. Valid Range: true (Active) | false (Inactive)  
12.5.7. Example: true  
12.5.8. Usage: Loss of GEM channel delineation. Active = true. Telemetry: Raise/clear sends XPON_ALARM_LCDG.  

12.6. GPON Manager MUST report `TF`: transmitter failure.  
12.6.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.TF`  
12.6.2. Type: boolean  
12.6.3. Access: Read  
12.6.4. Persistence: No  
12.6.5. Factory Default Value: false  
12.6.6. Valid Range: true (Active) | false (Inactive)  
12.6.7. Example: true  
12.6.8. Usage: Transmitter failure. Active = true. Telemetry: Raise/clear sends XPON_ALARM_TF.  

12.7. GPON Manager MUST report `SUF`: start-up failure.  
12.7.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.SUF`  
12.7.2. Type: boolean  
12.7.3. Access: Read  
12.7.4. Persistence: No  
12.7.5. Factory Default Value: false  
12.7.6. Valid Range: true (Active) | false (Inactive)  
12.7.7. Example: true  
12.7.8. Usage: Start-up failure. Active = true. Telemetry: Raise/clear sends XPON_ALARM_SUF.  

12.8. GPON Manager MUST report `MEM`: message error message.  
12.8.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MEM`  
12.8.2. Type: boolean  
12.8.3. Access: Read  
12.8.4. Persistence: No  
12.8.5. Factory Default Value: false  
12.8.6. Valid Range: true (Active) | false (Inactive)  
12.8.7. Example: true  
12.8.8. Usage: Message error message. Active = true. Telemetry: Raise/clear sends XPON_ALARM_MEM.  

12.9. GPON Manager MUST report `DACT`: deactivate ONU-ID.  
12.9.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DACT`  
12.9.2. Type: boolean  
12.9.3. Access: Read  
12.9.4. Persistence: No  
12.9.5. Factory Default Value: false  
12.9.6. Valid Range: true (Active) | false (Inactive)  
12.9.7. Example: true  
12.9.8. Usage: Deactivate ONU-ID. Active = true. Telemetry: Raise/clear sends XPON_ALARM_DACT.  

12.10. GPON Manager MUST report `DIS`: disabled ONU.  
12.10.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.DIS`  
12.10.2. Type: boolean  
12.10.3. Access: Read  
12.10.4. Persistence: No  
12.10.5. Factory Default Value: false  
12.10.6. Valid Range: true (Active) | false (Inactive)  
12.10.7. Example: true  
12.10.8. Usage: Disabled ONU. Active = true. Telemetry: Raise/clear sends XPON_ALARM_DIS.  

12.11. GPON Manager MUST report `MIS`: link mismatching.  
12.11.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.MIS`  
12.11.2. Type: boolean  
12.11.3. Access: Read  
12.11.4. Persistence: No  
12.11.5. Factory Default Value: false  
12.11.6. Valid Range: true (Active) | false (Inactive)  
12.11.7. Example: true  
12.11.8. Usage: Link mismatching. Active = true. Telemetry: Raise/clear sends XPON_ALARM_MIS.  

12.12. GPON Manager MUST report `PEE`: when the ONU receives a PEE message.  
12.12.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.PEE`  
12.12.2. Type: boolean  
12.12.3. Access: Read  
12.12.4. Persistence: No  
12.12.5. Factory Default Value: false  
12.12.6. Valid Range: true (Active) | false (Inactive)  
12.12.7. Example: true  
12.12.8. Usage: When the ONU receives a PEE message. Active = true. Telemetry: Raise/clear sends XPON_ALARM_PEE.  

12.13. GPON Manager MUST report `RDI`: remote defect indication.  
12.13.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.RDI`  
12.13.2. Type: boolean  
12.13.3. Access: Read  
12.13.4. Persistence: No  
12.13.5. Factory Default Value: false  
12.13.6. Valid Range: true (Active) | false (Inactive)  
12.13.7. Example: true  
12.13.8. Usage: Remote defect indication. Active = true. Telemetry: Raise/clear sends XPON_ALARM_RDI.  

12.14. GPON Manager MUST report `ROGUE`: the ANI behaves rogue: it is not transmitting in a manner consistent with parameters specified in the ITU-T PON standards.  
12.14.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.TC.Alarms.ROGUE`  
12.14.2. Type: boolean  
12.14.3. Access: Read  
12.14.4. Persistence: No  
12.14.5. Factory Default Value: false  
12.14.6. Valid Range: true (Active) | false (Inactive)  
12.14.7. Example: true  
12.14.8. Usage: The ANI behaves rogue: it is not transmitting in a manner consistent with parameters specified in the ITU-T PON standards. Active = true. Telemetry: Raise/clear sends XPON_ALARM_ROGUE.  

13. GPON Manager MUST implement the following parameters for ANI.Transceiver and the corresponding RDK optical module mappings.

13.1. GPON Manager MUST report `ID`: the ID as assigned by the CPE to this Transceiver entry.  
13.1.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.ID`  
13.1.2. Type: unsignedInt  
13.1.3. Access: Read  
13.1.4. Persistence: No  
13.1.5. Factory Default Value: 0  
13.1.6. Valid Range: 0 – 1  
13.1.7. Example: 0  
13.1.8. Usage: The ID as assigned by the CPE to this Transceiver entry.  

13.2. GPON Manager MUST report `Identifier`: transceiver type as an SFF-8024 Table 4-1 identifier.  
13.2.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Identifier`  
13.2.2. Type: unsignedInt  
13.2.3. Access: Read  
13.2.4. Persistence: No  
13.2.5. Factory Default Value: None. The get is rejected until the HAL reports Cage = SFP  
13.2.6. Valid Range: Fixed value  
13.2.7. Example: 3  
13.2.8. Usage: Transceiver type as an SFF-8024 Table 4-1 identifier. 3 (SFP/SFP+/SFP28) when the module cage is SFP; not available for bond-on-board (BoB) optics.  

13.3. GPON Manager MUST report `VendorName`: vendor name.  
13.3.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorName`  
13.3.2. Type: string  
13.3.3. Access: Read  
13.3.4. Persistence: No  
13.3.5. Factory Default Value: Empty string  
13.3.6. Valid Range: ≤ 256 chars  
13.3.7. Example: ACME Optics  
13.3.8. Usage: Vendor name.  

13.4. GPON Manager MUST report `ModuleName`: optical module name.
13.4.1. Data Model Name: `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleName`
13.4.2. Type: string  
13.4.3. Access: Read  
13.4.4. Persistence: No  
13.4.5. Factory Default Value: Empty string  
13.4.6. Valid Range: ≤ 256 chars  
13.4.7. Example: XGSPON-SFP-20  
13.4.8. Usage: Optical module name as reported by the HAL.
13.4.9. BBF mapping: This value is used as the closest available mapping for `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorPartNumber`; the HAL module name is not guaranteed to be the SFF-8472 "Vendor PN".

13.5. GPON Manager MUST report `ModuleVersion`: optical module hardware version.
13.5.1. Data Model Name: `Device.X_RDK_ONT.PhysicalMedia.{i}.ModuleVersion`
13.5.2. Type: string  
13.5.3. Access: Read  
13.5.4. Persistence: No  
13.5.5. Factory Default Value: Empty string  
13.5.6. Valid Range: ≤ 256 chars  
13.5.7. Example: A1  
13.5.8. Usage: Optical module hardware version as reported by the HAL.
13.5.9. BBF mapping: This value is used as the closest available mapping for `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.VendorRevision`; the HAL module hardware version is not guaranteed to be the SFF-8472 "Vendor rev".

13.6. GPON Manager MUST report `PONMode`: PON mode, reports the PON mode of the transceiver.  
13.6.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.PONMode`  
13.6.2. Type: string  
13.6.3. Access: Read  
13.6.4. Persistence: No  
13.6.5. Factory Default Value: Unknown  
13.6.6. Valid Range: Unknown, G-PON, XG-PON, NG-PON2, XGS-PON. Unknown when the HAL reports PonModeValid = false  
13.6.7. Example: XGS-PON  
13.6.8. Usage: PON mode, reports the PON mode of the transceiver. Mapped to G-PON, XG-PON, NG-PON2, XGS-PON. Telemetry: An EPON module raises XPON_SYSTEM_HAL_WRONG_PON_MODE. Unknown when the PON mode is not valid.  

13.7. GPON Manager MUST report `Connector`: connector type.  
13.7.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Connector`  
13.7.2. Type: string  
13.7.3. Access: Read  
13.7.4. Persistence: No  
13.7.5. Factory Default Value: LC  
13.7.6. Valid Range: Unknown, LC, SC, ST, FC, MT-RJ. Unknown is never reported  
13.7.7. Example: SC  
13.7.8. Usage: Connector type.  

13.8. GPON Manager MUST report `NominalBitRateDownstream`: nominal data rate downstream in kbps.  
13.8.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateDownstream`  
13.8.2. Type: unsignedInt  
13.8.3. Access: Read  
13.8.4. Persistence: No  
13.8.5. Factory Default Value: 0  
13.8.6. Valid Range: kbps  
13.8.7. Example: 2488320 (G-PON), 9953280 (XGS-PON)  
13.8.8. Usage: Nominal data rate downstream in kbps.  

13.9. GPON Manager MUST report `NominalBitRateUpstream`: nominal data rate upstream in kbps.  
13.9.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.NominalBitRateUpstream`  
13.9.2. Type: unsignedInt  
13.9.3. Access: Read  
13.9.4. Persistence: No  
13.9.5. Factory Default Value: 0  
13.9.6. Valid Range: kbps  
13.9.7. Example: 1244160 (G-PON), 9953280 (XGS-PON)  
13.9.8. Usage: Nominal data rate upstream in kbps.  

13.10. GPON Manager MUST report `RxPower`: measured RX power in 0.1 dBm.  
13.10.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.RxPower`  
13.10.2. Type: int  
13.10.3. Access: Read  
13.10.4. Persistence: No  
13.10.5. Factory Default Value: 0  
13.10.6. Valid Range: 0.1 dBm. Typical −280 – −80  
13.10.7. Example: -185 (−18.5 dBm)  
13.10.8. Usage: Measured RX power in 0.1 dBm.  

13.11. GPON Manager MUST report `TxPower`: measured TX power in 0.1 dBm.  
13.11.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.TxPower`  
13.11.2. Type: int  
13.11.3. Access: Read  
13.11.4. Persistence: No  
13.11.5. Factory Default Value: 0  
13.11.6. Valid Range: 0.1 dBm. Typical 5 – 90  
13.11.7. Example: 25 (2.5 dBm)  
13.11.8. Usage: Measured TX power in 0.1 dBm.  

13.12. GPON Manager MUST report `Voltage`: measured supply voltage in mV.  
13.12.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Voltage`  
13.12.2. Type: unsignedInt  
13.12.3. Access: Read  
13.12.4. Persistence: No  
13.12.5. Factory Default Value: 0  
13.12.6. Valid Range: mV, ≥ 0  
13.12.7. Example: 3300 (3.3 V)  
13.12.8. Usage: Measured supply voltage in mV.  

13.13. GPON Manager MUST report `Bias`: measured bias current in µA.  
13.13.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Bias`  
13.13.2. Type: unsignedInt  
13.13.3. Access: Read  
13.13.4. Persistence: No  
13.13.5. Factory Default Value: 0  
13.13.6. Valid Range: µA  
13.13.7. Example: 12000 (12 mA)  
13.13.8. Usage: Measured bias current in µA.  

13.14. GPON Manager MUST report `Temperature`: measured temperature in °C.  
13.14.1. Data Model Name: `Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}.Temperature`  
13.14.2. Type: int  
13.14.3. Access: Read  
13.14.4. Persistence: No  
13.14.5. Factory Default Value: 0  
13.14.6. Valid Range: °C, ≥ −274  
13.14.7. Example: 47  
13.14.8. Usage: Measured temperature in °C. Rounded to the nearest whole degree.
