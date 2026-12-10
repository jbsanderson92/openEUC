# openUEC — 2003–2006 Saab 9-3 (9440) Underhood Electrical Center Protocol & Specification

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

Open-source, clean-room technical specification for the **Underhood Electrical Center (UEC)** on the **2003–2006 Saab 9-3 (9440)** (`SW Rev. 12783250 BE`, Lear `0400`, NEC `78K0`), documented from bench diagnostics and observable I-Bus telemetry. Defines all 8 I-Bus transmit frames, 16 receive frames, the 4-stage output driver pipeline, GMLAN `0xAE` (`DeviceControl`) channel overrides, and notes on Starter Relay `R8` vs. MCU-controlled underhood relays.

> [!CAUTION]
> **Safety & Hardware Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. The UEC switches high-current front exterior lighting, wipers, horn, cooling/power relays, and carries physical pass-through pins for both I-Bus (`Pins 3 ↔ 2 / 50F`) and P-Bus (`Pins 44/45 & 17 → 1/30` to Trionic 8). Never route 40A starter solenoid current directly through low-amp auxiliary relays, and always enforce Park/Neutral and `RPM == 0` interlocks when testing relay overrides.

---

## Table of Contents

- [1. System Architecture & Node Identity](#1-system-architecture--node-identity)
- [2. MCU Architecture & Memory Map (`12783250 BE`)](#2-mcu-architecture--memory-map-12783250-be)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Transmit Matrix — UEC → I-Bus (`0xD6D0`, 8 Handles)](#31-transmit-matrix--uec--i-bus-0xd6d0-8-handles)
  - [3.2 Receive Matrix — I-Bus → UEC (`0xD753`, 16 Handles)](#32-receive-matrix--i-bus--uec-0xd753-16-handles)
- [4. Bit-Level Frame & Output Driver Pipeline](#4-bit-level-frame--output-driver-pipeline)
  - [4.1 `0x143` ↔ `0x144` — Underhood Power & Relay Synchronization (`DLC = 1`)](#41-0x143--0x144--underhood-power--relay-synchronization-dlc--1)
  - [4.2 `0x370` — Exterior Lighting Gate & Front Bulb-Out Status (`DLC = 4`)](#42-0x370--exterior-lighting-gate--front-bulb-out-status-dlc--4)
  - [4.3 4-Stage Hardware Output Pipeline (`0xAF33`)](#43-4-stage-hardware-output-pipeline-0xaf33)
- [5. Starter Relay (`R8`), Diagnostics & Behavioral Rules](#5-starter-relay-r8-diagnostics--behavioral-rules)
  - [5.1 Starter Relay (`R8`) vs. Unused UEC Relays (`R10`, `R14`, `R5`)](#51-starter-relay-r8-vs-unused-uec-relays-r10-r14-r5)
  - [5.2 Sleep Compliance (`0x62F`) & GMLAN Diagnostics (`0x24F` → `0x64F` / `0x54F`)](#52-sleep-compliance-0x62f--gmlan-diagnostics-0x24f--0x64f--0x54f)
- [6. Platform-Agnostic C99 Reference Implementation](#6-platform-agnostic-c99-reference-implementation)
- [7. Saab 9-3 (9440) Open-Source Ecosystem](#7-saab-9-3-9440-open-source-ecosystem)
- [8. Support, Legal Notice & Disclaimer](#8-support-legal-notice--disclaimer)

---

## 1. System Architecture & Node Identity

The UEC is an **I-Bus-only** smart fuse/relay box (`33.333 kbps` SWCAN) mounted in the engine bay. *(Although P-Bus wires pass physically through UEC bulkhead connectors en route to Trionic 8, the UEC's NEC `78K0` MCU only connects to I-Bus.)*

| Parameter | Value |
| :--- | :--- |
| **Component Reference** | `342` (UEC) |
| **Supplier / Hardware** | Lear Corporation (`LEAR 0400`) |
| **MCU** | **NEC `78K0`** (`uPD78F08xx`, 8-bit Little-Endian, unbanked `64 KB` address space) |
| **Software Revision** | **`12783250 BE`** (MY06 Standard All) |
| **Physical Bus** | **I-Bus** (`33.333 kbps` GMLAN SWCAN + HVWU, 11-bit standard IDs) |
| **VNMF Node ID** | `0x0F` (`0x62F` heartbeat) |
| **Node-Alive ID** | `0x582` (`DLC = 1`, `0x20` healthy) |
| **GMLAN Diagnostics** | Physical RX **`0x24F`** → USDT **`0x64F`**, UUDT **`0x54F`**; Functional **`0x101`** |

---

## 2. MCU Architecture & Memory Map (`12783250 BE`)

On the NEC `78K0` (`0x2900`–`0xEC5F` application region), standard 11-bit CAN IDs are stored left-shifted by 5 bits across split High/Low byte arrays (`CAN_ID = ((hi << 8) | lo) >> 5`):

| Region | Address Range | Contents |
| :--- | :--- | :--- |
| **Application Flash** | `0x2900`–`0xEC5F` | Contiguous `50,016 B` NEC `78K0` region |
| **Power-Mode Gate** | `0xA8A0`–`0xA960` | Evaluates `0x060` (`0xFCF1`) + `0xFE91` → writes master ignition state `0xFB3C` |
| **Hardware Drivers** | `0xADEC`–`0xAF09` | GMLAN `0xAE` override mux + `78K0` Timer/PWM SFR (`0xFFC3`–`0xFFC6`) drivers |
| **Output Dispatcher** | `0xAF33`–`0xB006` | Channels `0`–`7` shadow-bit, short-circuit lockout, and driver dispatch |
| **Module Metadata** | `0xD530`–`0xD55F` | ASCII tags (`UEC`, `LEAR 0400`) & configuration tables |
| **CAN TX Table** | `0xD6D0`–`0xD6F8` | Split `hi[8]` (`0xD6D0`), `lo[8]` (`0xD6D8`), DLCs (`0xD6E0`), RAM ptrs (`0xD6E9`) |
| **CAN RX Table** | `0xD753`–`0xD7B2` | Split `hi[16]` (`0xD753`), `lo[16]` (`0xD763`), DLCs (`0xD773`), RAM ptrs (`0xD793`) |
| **Interrupt Vectors** | `0xEC03`–`0xEC5F` | Relocated `78K0` `BR !addr16` (`9B <lo> <hi>`) jump table |

---

## 3. CAN Protocol Specification (TX & RX Matrices)

### 3.1 Transmit Matrix — UEC → I-Bus (`0xD6D0`, 8 Handles)

| CAN ID | DLC | Period / Trigger | Role & Consumers | Example Payload (Hex) |
| :--- | :---: | :--- | :--- | :--- |
| **`0x144`** | 1 | Event / Periodic | **Underhood Power & Relay State Feedback** (paired with RX `0x143`) | `04` |
| **`0x370`** | 3–4 | `500 ms` + Event | **Exterior Lights Gate (`b1[7]=1`), Reverse (`b0[3]`), Fog & Front Bulb-Out Flags** | `00 80 00 00` |
| **`0x375`** | 1 | Event / Periodic | **Auxiliary Front Lighting / Relay Status** | `00` |
| **`0x54F`** | 8 | On `0xA9` / `0xAA` | **GMLAN UUDT Diagnostic Stream** (DTCs & live relay DPIDs) | `81 00 00 00 7E 00 00 00` |
| **`0x582`** | 1 | Periodic | **UEC Node-Alive Monitor** (`b0 >> 5 == 1` → `0x20` healthy) | `20` |
| **`0x62F`** | 8 | `3000 ms` (Awake) | **VNMF Network Management Heartbeat** — Node `0x0F` | `00 00 00 00 00 00 00 00` |
| **`0x64F`** | 8 | On `0x24F` RX | **GMLAN USDT Diagnostic Response** | `01 7E 00 00 00 00 00 00` |
| `0x781` | 0–8 | On Cal / Eng | Engineering / calibration frame | *(event)* |

### 3.2 Receive Matrix — I-Bus → UEC (`0xD753`, 16 Handles)

| CAN ID | DLC | RAM Buffer | Source | Role & Signals Consumed | Example Payload (Hex) |
| :--- | :---: | :---: | :--- | :--- | :--- |
| **`0x060`** | 2–3 | `0xFCF1` | CIM | **Master Ignition & Sleep State** (`00 00` = Sleep; `b0`/`b1` wake power gate) | `00 60 8A` |
| `0x090` | 1 | `0xFCF0` | ISM | Ignition Switch Module status *(distinct from `726 SLM`)* | `80` |
| `0x101` | 0* | `0x0000` | Tester | Functional GMLAN diagnostic broadcast (`FE 01 28`, `FE 01 3E`, `FE 01 20`) | `FE 01 3E 00 00 00 00 00` |
| **`0x108`** | 6 | `0xFCEA` | CIM | Bridged RPM & vehicle speed (speed-sensitive intermittent wipers & DRLs) | `01 03 52 00 00 00` |
| **`0x143`** | 1 | `0xFCE9` | REC / CIM | **Packed Underhood / Rear Power Coordination** (bits `7, 6, 4:2`) | `04` |
| **`0x160`** | 4 | `0xFCE5` | CIM | **A/C Compressor Clutch & Cooling Fan Relay Commands** | `00 00 00 00` |
| **`0x200`** | 2–5 | `0xFCE3` | CIM / ICM2 | **Horn & Windshield Washer Pump Commands** | `00 00` |
| `0x210` | 8 | `0xFCDB` | BCM / CIM | Body comfort settings & LHD/RHD orientation (`b5[7]`) | `00 00 00 00 00 00 00 00` |
| **`0x211`** | 4 | `0xFCD7` | BCM | **Front & Side Turn-Signal / Hazard Blink Command** (`b2` L/R/Haz) | `00 00 A8 43` |
| **`0x24F`** | 0* | `0x0000` | Tester | **Physical GMLAN Diagnostic Request to UEC** (ISO-TP) | `01 3E 00 00 00 00 00 00` |
| **`0x290`** | 5 | `0xFCD2` | CIM | **Front Wiper, Washer & High-Beam Flash Stalks** | `00 00 00 80 00` |
| **`0x300`** | 2 | `0xFCD0` | BCM | **Exterior Lights Command** (`0x01` Park, `0x02` Low, `0x04` High, `0x08` Front Fog) | `02 10` |
| `0x310` | 6–8 | `0xFCCA` | ICM2 | User lighting / DRL / rain-sensor customizations | `00 00 00 42 40 00` |
| `0x380` | 1–6 | `0xFCC9` | REC | Brake & rear lamp coordination | `00` |
| `0x490` | 2 | `0xFCC7` | BCM | Hood / door ajar & alarm horn triggers | `00 00` |
| `0x520` | 6 | `0xFCC1` | BCM | Master vehicle clock & date (fault freeze-frame timestamping) | `1A 0C 06 0E 1E 2D` |

---

## 4. Bit-Level Frame & Output Driver Pipeline

### 4.1 `0x143` ↔ `0x144` — Underhood Power & Relay Synchronization (`DLC = 1`)

Decoded from `0x962F` and `0x9D1C`–`0x9D56` (`RAM 0xFCE9`):
- **Bits `4:2` (`0x1C`):** 3-bit power/relay coordination state (`0`–`7`), mirrored back onto `0x144` after local evaluation.
- **Bit `6` (`0x40`):** Coordination flag A (tested at `0x962F`, acknowledged at `0x9651`).
- **Bit `7` (`0x80`):** Coordination gate B (enables state transition at `0x9639` / `0x9D26`).

### 4.2 `0x370` — Exterior Lighting Gate & Front Bulb-Out Status (`DLC = 4`)
- **`b0[3]` (`0x08`):** Reverse lamp / backup state.
- **`b1[7]` (`0x80`):** **Parking / Headlights Active Gate** (consumed by ICM2 to enable `0x460` cluster/switch dimming and by MIU for scale illumination).
- **`b1[2:0]` & `b2[7:5]`:** Front fog (`0x04`), rear fog (`0x02`), and front low/high/turn/fog bulb-out warning flags for SID.

### 4.3 4-Stage Hardware Output Pipeline (`0xAF33`)

Every smart high-side FET / PWM lamp channel passes through four stages (`0x060` RX → Power Gate `0xFB3C` → Shadow Bits `0xFEC2`–`0xFEC4` → Dispatcher `0xAF33`):

| Channel | Shadow Bit | Short-Circuit Lockout | `0xAE` ID (`0xFE2E`) | Driver VA | PWM SFR | Latch SFR |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: |
| **0** | `0xFEC2.0` | `0xFD73` (`== 0x02` off) | `0x09` | `0xAE64` | `0xFFC3` | `0xFFCC` |
| **1** | `0xFEC2.2` | `0xFD72` | `0x08` | `0xAE3D` | `0xFFC4` | `0xFFCC` |
| **2** | `0xFEC2.4` | `0xFD6C` | `0x02` | `0xAE16` | `0xFFC5` | `0xFFCD` |
| **3** | `0xFEC2.6` | `0xFD6D` | `0x03` | `0xADEC` | `0xFFC6` | `0xFFCD` |
| **4–7** | `0xFEC3.0,2,4,6` | `0xFD6A`–`0xFD71` | Discrete | `0xAE8B`–`0xAF09` | Port SFRs | — |

---

## 5. Starter Relay (`R8`), Diagnostics & Behavioral Rules

### 5.1 Starter Relay (`R8`) vs. Unused UEC Relays (`R10`, `R14`, `R5`)
- **`R8` Is Hardwired to Trionic 8:** Although Starter Relay `R8` plugs into the UEC housing, its coil is driven directly by **Trionic 8 (`Pin B50`)**, not the UEC's NEC `78K0` MCU. Over CAN, `R8` is commanded via GMLAN `0xAE` on P-Bus `0x7E0` (with `+15` ON and `RPM == 0`).
- **Unused UEC MCU Relay Slots:** On Sedan/Convertible cars (no rear wiper), **`R10`** (Rear Washer, Fuse F12 `10A`), **`R14`** (Headlamp Washer, if unequipped), and **`R5`** (Aux High Beam) are driven by the UEC MCU and can be actuated via I-Bus `0x24F` `0xAE` or stalk commands (pilot duty only—never pass raw starter current through `R10`).

### 5.2 Sleep Compliance (`0x62F`) & GMLAN Diagnostics (`0x24F` → `0x64F` / `0x54F`)
- Broadcast `0x62F` (`3000 ms`), `0x582` (`0x20`), and `0x370` (`500 ms`) while `0x060` is awake; stop immediately when `0x060 == 00 00`.
- Answer `0x24F` `0xA9` (`03 A9 81 10`) on `0x54F` with **`81 00 00 00 7E`** (0 DTCs) and keep `0x370` fault bits zeroed when emulating UEC to suppress SID bulb warnings.

---

## 6. Platform-Agnostic C99 Reference Implementation

```c
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    bool     bus_awake;
    bool     comm_muted;
    uint32_t last_060_ms;
    uint32_t last_500ms;
    uint32_t last_3000ms;

    bool     parking_lights;
    bool     low_beam;
    bool     high_beam;
    bool     front_fogs;
    bool     left_turn;
    bool     right_turn;
    uint8_t  power_mode_143;
} openuec_t;

extern void ibus_tx(uint16_t id, const uint8_t *data, uint8_t dlc);
extern void ibus_sleep(bool enable);
extern void uec_apply_outputs(const openuec_t *u);

static inline void openuec_on_rx(openuec_t *u, uint16_t id,
                                 const uint8_t *d, uint8_t dlc, uint32_t now_ms) {
    if (id == 0x060u && dlc >= 2u) {
        u->last_060_ms = now_ms;
        bool awake = (d[0] != 0x00u || d[1] != 0x00u);
        if (awake != u->bus_awake) {
            u->bus_awake = awake;
            ibus_sleep(!awake);
        }
    } else if (id == 0x101u && dlc >= 3u && d[0] == 0xFEu && (d[1] & 0xF0u) == 0x00u) {
        if (d[2] == 0x28u) u->comm_muted = true;
        if (d[2] == 0x20u) u->comm_muted = false;
    } else if (id == 0x143u && dlc >= 1u) {
        u->power_mode_143 = (d[0] >> 2) & 0x07u;
        ibus_tx(0x144u, d, 1u);
    } else if (id == 0x300u && dlc >= 2u) {
        u->parking_lights = (d[0] & 0x01u) != 0u;
        u->low_beam       = (d[0] & 0x02u) != 0u;
        u->high_beam      = (d[0] & 0x04u) != 0u;
        u->front_fogs     = (d[0] & 0x08u) != 0u;
        uec_apply_outputs(u);
    } else if (id == 0x211u && dlc >= 3u) {
        u->left_turn  = (d[2] == 0xA8u || d[2] == 0xFCu);
        u->right_turn = (d[2] == 0x54u || d[2] == 0xFCu);
        uec_apply_outputs(u);
    } else if (id == 0x24Fu && dlc >= 2u && d[1] == 0xA9u) {
        const uint8_t no_dtcs[5] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu };
        ibus_tx(0x54Fu, no_dtcs, 5u);
    }
}

static inline void openuec_tick(openuec_t *u, uint32_t now_ms) {
    if (u->bus_awake && (now_ms - u->last_060_ms) > 5000u) {
        u->bus_awake = false;
        ibus_sleep(true);
        return;
    }
    if (!u->bus_awake || u->comm_muted) return;

    if ((now_ms - u->last_500ms) >= 500u) {
        uint8_t b1 = (uint8_t)(((u->parking_lights || u->low_beam) ? 0x80u : 0x00u) |
                               (u->front_fogs ? 0x04u : 0x00u));
        uint8_t f370[4] = { 0x00u, b1, 0x00u, 0x00u };
        ibus_tx(0x370u, f370, 4u);
        const uint8_t alive = 0x20u;
        ibus_tx(0x582u, &alive, 1u);
        u->last_500ms = now_ms;
    }
    if ((now_ms - u->last_3000ms) >= 3000u) {
        const uint8_t vnmf[8] = {0};
        ibus_tx(0x62Fu, vnmf, 8u);
        u->last_3000ms = now_ms;
    }
}
```

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite:

| Repository | Target Module / Tool | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | **Master Vehicle Network & DIY Guide** | P + I + O + HPD | Topology, complete CAN ID directory & clean-room analysis / memory-map guide |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `SID-HPD` UART protocol & Virtual O-Bus emulation |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P↔I gateway, `SAS` (`0x130`), stalks (`0x290`/`0x2B0`/`0x2F0`) & ignition (`0x060`) |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 ECM (`55569581`) | P-Bus | Dual-`MC68332` architecture, powertrain telemetry & GMLAN diagnostics |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` TCM (`55560822 AA`) | P-Bus | `SH7055` CAN tables, Sentronic `+/-` shifting & manual-swap emulation |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I-Bus | Exterior lights (`0x300`), blink master (`0x211`), chimes (`0x490`) & RTC (`0x520`) |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer (`0x450`), telltales & `openmiu.h` reference |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | *(This repository)* Front lights (`0x370`), 4-stage `78K0` output pipeline & underhood relays |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake (`0x380`), `PROFET` PWM banks & `0xAE` CPID bitmaps |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | Climate requests (`0x400`) & 63-entry `0xAE` CPID table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master door switches (`0x320`), LHD/RHD adaptation & `CPID 0x01` window control |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger door (`0x330`), curb-tilt mirror & `CPID 0x01` window control |
| **[`Saab93miuPCemu`](https://github.com/jbsanderson92/Saab93miuPCemu)** | Standalone MIU Sim-Rig Controller | I-Bus | `ESP32-S3` + `TH8056` `SWCAN` bench wiring, Arduino `TWAI` & SimHub/Python |

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, and access-control protocols are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `Trionic`, `Aisin`, `Valeo`, `Delphi`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, `ESP32`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/odometer regulations, and off-road or bench validation before operation. Verify fusing, wire gauge, and lighting safety before testing on a vehicle.
