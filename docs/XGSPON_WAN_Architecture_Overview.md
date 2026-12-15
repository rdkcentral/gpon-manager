# XGSPON WAN Architecture Overview

This document gives a simple overview of how XGSPON is used as a WAN interface: how GPON Manager and WAN Manager interact, and the flow for bring-up, failover and restoration.

## Scope of this User Story

This is a **test-only** user story. No new feature code is delivered. The acceptance criteria validate XGSPON as a WAN interface end to end:

- **End-to-end WAN bring-up:** XGSPON readiness, DHCPv4/DHCPv6, routing, firewall/NAT and DNS, through to LAN client connectivity (DHCP, DNS, ping, IPv4/IPv6 traffic).
- **Failover and restoration:** transition to the next WAN (DOCSIS, DSL, LTE, ETHWAN) on link loss or provisioning failure, and return to XGSPON after the existing restoration delay.
- **Regression:** no change in behaviour for the existing WAN interfaces (DOCSIS, DSL, ETHWAN, LTE).
- **Coexistence with EPON:** XGSPON and EPON are both configured as WAN interfaces and must coexist without affecting each other's selection, bring-up or failover.

Based on the GPON Manager link state machine ([gponmgr_link_state_machine.c](../source/GponManager/gponmgr_link_state_machine.c)) and the WAN Manager hand-off ([gponmgr_dml_eth_iface.c](../source/TR-181/middle_layer_src/gponmgr_dml_eth_iface.c)). WAN Manager internals (DHCP, routing, firewall, failover) are shown as generic RDK behaviour.

## 1. Component Architecture

```mermaid
flowchart LR
    subgraph PON["PON Access"]
        OLT["OLT / XGS-PON Network"]
        ONU["ONU Optical Module / SoC"]
    end

    subgraph GW["Gateway (RDK-B)"]
        HAL["GPON HAL"]
        GM["GPON Manager<br/>Link State Machine<br/>Device.XPON / X_RDK_ONT"]
        WM["WAN Manager<br/>Interface selection and failover"]
        subgraph SVC["WAN Services"]
            DHCP["DHCPv4 / DHCPv6 clients"]
            RT["Routing"]
            FW["Firewall / NAT"]
            DNS["DNS config"]
        end
    end

    LAN["LAN Clients"]
    INET(("Internet"))

    OLT <--> ONU
    ONU <--> HAL
    HAL -->|"ONU state / VEIP status"| GM
    GM -->|"Phy status Up/Down<br/>BaseInterfaceStatus"| WM
    WM --> DHCP
    WM --> RT
    WM --> FW
    WM --> DNS
    LAN <--> RT
    RT <--> INET
```

## 2. Overall Flow

```mermaid
flowchart TD
    A([Start]) --> B["ONU registers on OLT<br/>(XGS-PON activation)"]
    B --> C{"XPON ANI Status = Up<br/>and VEIP enabled and up?"}
    C -- No --> B
    C -- Yes --> D["GPON Manager: GSM_LINK_DOWN to GSM_LINK_UP"]
    D --> E["Set WAN Manager Phy status = Up"]
    E --> F{"XGSPON selected as active WAN<br/>per pre-defined config?"}
    F -- No --> G["Stay standby"]
    F -- Yes --> H["WAN bring-up on XGSPON"]
    H --> I["DHCPv4 and DHCPv6"]
    I --> J["Routes, firewall/NAT, DNS"]
    J --> K(["End-to-end LAN connectivity"])
    K --> L{"Link lost or provisioning failed?"}
    L -- No --> K
    L -- Yes --> M["Phy status = Down<br/>WAN Manager fails over to DOCSIS / DSL / LTE / ETHWAN"]
    M --> N{"XGSPON available again?"}
    N -- Yes --> O["Wait existing restoration delay"]
    O --> H
    N -- No --> M
```

## 3. Sequence: WAN Bring-up

```mermaid
sequenceDiagram
    participant OLT
    participant HAL as GPON HAL
    participant GM as GPON Manager
    participant WM as WAN Manager
    participant SVC as DHCP/Routing/FW/DNS
    participant LAN as LAN Client

    OLT->>HAL: ONU activation complete
    HAL->>GM: ONU state / VEIP up
    GM->>GM: Link SM: LINK_DOWN to LINK_UP
    GM->>WM: Set Phy status Up (BaseInterfaceStatus)
    WM->>WM: Select XGSPON (pre-defined config)
    WM->>SVC: Start DHCPv4 / DHCPv6
    SVC-->>WM: IPv4 lease, IPv6 address / prefix
    WM->>SVC: Install routes, firewall/NAT, DNS
    LAN->>SVC: DHCP request, DNS query, ping
    SVC-->>LAN: Lease, DNS reply, ICMP reply (via XGSPON)
```

## 4. Sequence: Failover and Restoration

```mermaid
sequenceDiagram
    participant HAL as GPON HAL
    participant GM as GPON Manager
    participant WM as WAN Manager
    participant ALT as Next WAN (DOCSIS/DSL/LTE/ETHWAN)

    HAL->>GM: PON link down
    GM->>GM: Link SM: LINK_UP to LINK_DOWN
    GM->>WM: Set Phy status Down
    WM->>WM: Tear down XGSPON WAN
    WM->>ALT: Bring up next WAN per priority
    Note over WM,ALT: Traffic continues on backup WAN

    HAL->>GM: PON link restored
    GM->>WM: Set Phy status Up
    WM->>WM: Apply restoration delay (existing logic)
    WM->>ALT: Tear down backup WAN
    WM->>WM: Switch back to XGSPON
```

## 5. Test Observation Points

| Stage | Where to check |
|---|---|
| PON ready | `Device.XPON.ONU.{i}.ANI.{i}.Status` = `Up` |
| Hand-off to WAN Manager | `Device.X_RDK_WanManager.Interface.{i}.BaseInterfaceStatus` = `Up` |
| WAN bring-up | DHCPv4/DHCPv6 lease, default routes, firewall/NAT rules, DNS |
| Failover | Active WAN changes to the next interface, then back after the restoration delay |
