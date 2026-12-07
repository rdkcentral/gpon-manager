# GPON Manager — Telemetry (T2) Acceptance Criteria

User story: GPON Manager sends RDK Telemetry 2.0 (T2) events for GPON/XGS-PON ONU activation, WAN interface link, PhysicalMedia alarms, lifecycle and runtime errors, so field issues can be monitored and correlated from the cloud.

**MoSCoW keys:** **MUST**: required for acceptance. **SHOULD**: expected, but a documented exception is acceptable. **COULD**: optional. **WON'T**: explicitly out of scope for this story.

**Scope:** the 38 supported `XPON_*` events. Event names, priorities and formats are defined in the GPON Manager TR-181 & Telemetry Reference (`docs/08_TR181_Telemetry_Reference.md` §2).

**Calls:** events without a value use `t2_event_d("<marker>", 1)`. Events with a value use `t2_event_s("<marker>", "<value>")`.

---

1. GPON Manager MUST send T2 events to monitor ONU activation (PLOAM) state changes. Events MUST be edge-detected in the HAL push event callback only; polled reads MUST NOT raise them.

1.1. GPON Manager MUST send a T2 event when the ONU activation state changes, for every change. This event MUST be sent first, before any milestone event below.  
1.1.1. Event Name: XPON_ONU_STATE_CHANGE  
1.1.2. Event Arguments(STATE): From=O<a>,To=O<b>, where a and b are 1–9 (e.g. From=O4,To=O5)  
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
2.1.2. Event Arguments(INTERFACE): Interface=<ifname>, `unknown` when the name is empty (e.g. Interface=veip0)  
2.1.3. Example: `t2_event_s("XPON_INTF_LINK_UP", "Interface=veip0")`  
2.1.4. Priority: Info  
2.1.5. Timing: MUST be raised within 1 second of the link state machine transition, after WAN Manager has been told.  

2.2. GPON Manager MUST send a T2 event when a VEIP interface goes down and WAN Manager has been told.  
2.2.1. Event Name: XPON_INTF_LINK_DOWN  
2.2.2. Event Arguments(INTERFACE): Interface=<ifname>, `unknown` when the name is empty (e.g. Interface=veip0)  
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
2.5.2. Event Arguments(INTERFACE,VEIP): Interface=<ifname>,Veip=<n>, where n is the Veip instance and ifname is `unknown` when empty (e.g. Interface=veip0,Veip=1)  
2.5.3. Example: `t2_event_s("XPON_INTF_ADMIN_UNLOCK", "Interface=veip0,Veip=1")`  
2.5.4. Priority: Info  
2.5.5. Timing: MUST be raised within 1 second of the HAL `Device.X_RDK_ONT.Veip.{i}.AdministrativeState` push event (`eventcb_VeipAdministrativeState`).  

2.6. GPON Manager MUST send a T2 event when the OLT locks a VEIP over OMCI (AdministrativeState Unlock→Lock).  
2.6.1. Event Name: XPON_INTF_ADMIN_LOCK  
2.6.2. Event Arguments(INTERFACE,VEIP): Interface=<ifname>,Veip=<n>, where n is the Veip instance and ifname is `unknown` when empty (e.g. Interface=veip0,Veip=1)  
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

The detailed ONU state-to-event mapping is defined in [08_TR181_Telemetry_Reference.md](08_TR181_Telemetry_Reference.md) §2.6. Common telemetry behavior is defined in [07_Telemetry_Design.md](07_Telemetry_Design.md).
