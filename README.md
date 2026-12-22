# openUEC — 2003–2011 Saab 9-3 (9440) Underhood Electrical Center Protocol & Specification

<p>
  <a href="https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD"><img src="https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate via PayPal" /></a>
  <a href="#table-of-contents"><img src="https://img.shields.io/badge/Docs-Table_of_Contents-1f6feb?style=for-the-badge" alt="Table of Contents" /></a>
  <a href="include/open_uec.h"><img src="https://img.shields.io/badge/C99_Header-open__uec.h-238636?style=for-the-badge" alt="C99 Reference Header" /></a>
  <a href="images/ng93_bus_architecture.jpg"><img src="https://img.shields.io/badge/Bus_Diagram-Click_to_Zoom-8957e5?style=for-the-badge" alt="Zoomable Bus Architecture Diagram" /></a>
  <a href="https://github.com/jbsanderson92/openLAN93ng"><img src="https://img.shields.io/badge/Suite-27_Open_Specs-30363d?style=for-the-badge" alt="openLAN93ng 27-Repo Suite" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-d29922?style=for-the-badge" alt="MIT License" /></a>
</p>

> ### A Quick Note From My Workbench
>
> Hey everyone — if you've ever chased a weird electrical gremlin on a 2003–2011 Saab 9-3, stared at a dead module wishing these networks weren't locked inside a black box, or wanted to build your own hardware for this platform, you already know why I started mapping all of this out. Every bitfield, memory table, pinout, and C99 header across these 27 `open*` repositories came out of hundreds of late nights and 3 AM sessions in the garage and at the bench—probing harnesses, logging CAN frames one switch press at a time, and buying spare modules from salvage yards so the Saab community never loses these cars to undocumented electronics.
>
> Everything here is 100% free and open-source—no paywalls, no gatekeeping, just the real numbers. If these specs saved your weekend, helped you rescue a car, or gave your own build a head start, please consider tossing a few bucks into the tip jar below. It goes straight toward coffee, spare bench modules, test leads, and keeping more 3 AM Saab projects coming. Seriously—thank you for reading, tinkering, and helping keep these cars on the road.
>
> [![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

---

Open-source, clean-room technical specification for the **Underhood Electrical Center (`UEC`, I-Bus `0x24F`)** on the **2003–2011 Saab 9-3 (`9440`)** (`SW Rev. 12783250 BE`, Lear, NEC `78K0`). Defines all `8` I-Bus TX & `16` RX handles, `0x370` exterior lighting gate & front bulb-out monitoring, the 4-stage `78K0` shadow-register output pipeline (`0xAF33`), `UEC_12783250BE_SPS` flash manifest (`240 B` chunks, opaque `$27` ID `0xFF00`) with post-flash **`$AE F0` module reset**, `36` verified `$1A` DIDs, `20` `$AE` lamp/horn/washer/relay actuators, and `13` `$3B` `THALIS` configurations.

> [!CAUTION]
> **Safety & High-Current Relay Warning:** This specification is provided "as is" without warranty of any kind; use at your own risk. The `UEC` controls headlamps (dipped/main/Xenon shutter), front turn signals, horn, windshield wipers/washers, and underhood power relays while routing the I-Bus loop. Verify bench loads and fusing before issuing `$AE` output overrides.

---

## Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)

<p align="center">
  <a href="images/ng93_bus_architecture.jpg">
    <img src="images/ng93_bus_architecture.jpg" alt="Saab 9-3 (9440) Complete P-Bus, I-Bus, and O-Bus Vehicle Network Architecture Diagram" width="100%" />
  </a>
  <br />
  <sub><b>Saab 9-3 (9440) Master Vehicle Bus Architecture (<code>P-BUS</code> · <code>I-BUS</code> · <code>O-BUS</code>)</b> — <a href="images/ng93_bus_architecture.jpg"><b>Click the diagram (or click here) to open the full-resolution zoomable view</b></a></sub>
</p>

---

## Table of Contents

- [Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)](#vehicle-network-architecture-diagram-click-to-blow-up--zoom)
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
- [7. SPS Flash Layout, Post-Flash `$AE F0` Reset & Complete GMLAN Catalog (`0x24F` → `0x64F`)](#7-sps-flash-layout-post-flash-ae-f0-reset--complete-gmlan-catalog-0x24f--0x64f)
  - [7.1 NEC `78K0` SPS Flash Memory Map & Post-Flash `$AE F0` Reset (`12783250 BE`)](#71-nec-78k0-sps-flash-memory-map--post-flash-ae-f0-reset-12783250-be)
  - [7.2 Verified `$1A` Live-Data & Identification DIDs (`36` Entries)](#72-verified-1a-live-data--identification-dids-36-entries)
  - [7.3 Verified `$AE` (`DeviceControl`) Front Lighting, Wiper, Horn & Relay CPIDs (`20` Entries)](#73-verified-ae-devicecontrol-front-lighting-wiper-horn--relay-cpids-20-entries)
  - [7.4 Verified `$3B` (`THALIS`) Headlamp, DRL & Washer Configurations (`13` Entries)](#74-verified-3b-thalis-headlamp-drl--washer-configurations-13-entries)
- [8. Saab 9-3 (9440) Open-Source Ecosystem](#8-saab-9-3-9440-open-source-ecosystem)
- [9. Support, Legal Notice & Disclaimer](#9-support-legal-notice--disclaimer)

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 5. Starter Relay (`R8`), Diagnostics & Behavioral Rules

### 5.1 Starter Relay (`R8`) vs. Unused UEC Relays (`R10`, `R14`, `R5`)
- **`R8` Is Hardwired to Trionic 8:** Although Starter Relay `R8` plugs into the UEC housing, its coil is driven directly by **Trionic 8 (`Pin B50`)**, not the UEC's NEC `78K0` MCU. Over CAN, `R8` is commanded via GMLAN `0xAE` on P-Bus `0x7E0` (with `+15` ON and `RPM == 0`).
- **Unused UEC MCU Relay Slots:** On Sedan/Convertible cars (no rear wiper), **`R10`** (Rear Washer, Fuse F12 `10A`), **`R14`** (Headlamp Washer, if unequipped), and **`R5`** (Aux High Beam) are driven by the UEC MCU and can be actuated via I-Bus `0x24F` `0xAE` or stalk commands (pilot duty only—never pass raw starter current through `R10`).

### 5.2 Sleep Compliance (`0x62F`) & GMLAN Diagnostics (`0x24F` → `0x64F` / `0x54F`)
- Broadcast `0x62F` (`3000 ms`), `0x582` (`0x20`), and `0x370` (`500 ms`) while `0x060` is awake; stop immediately when `0x060 == 00 00`.
- Answer `0x24F` `0xA9` (`03 A9 81 10`) on `0x54F` with **`81 00 00 00 7E`** (0 DTCs) and keep `0x370` fault bits zeroed when emulating UEC to suppress SID bulb warnings.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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



<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 7. SPS Flash Layout, Post-Flash `$AE F0` Reset & Complete GMLAN Catalog (`0x24F` → `0x64F`)

### 7.1 NEC `78K0` SPS Flash Memory Map & Post-Flash `$AE F0` Reset (`12783250 BE`)

| SPS Package | Part Number | Bus & CAN IDs (`TX` / `RX`) | Diag Addr | Protocol | Chunk (B) | `$27` Algo ID | Segments (Order: Role @ Base, Size) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `UEC_12783250BE_SPS` | **`12783250BE`** | `I-BUS` (`0x24F` / `0x64F`) | `0x42` | `HCS12_GBF_STREAM` | `240` | **`0xFF00`** | `M0` utility (`1954 B`); `M2` driver @ `0x00F000` (`1354 B`); `M1` app @ `0x002900` (`50016 B`) |

- **Post-Flash `$AE F0` Soft Reset:** After streaming the NEC `78K0` RAM driver and `0x2900`–`0xEC5F` application image (`240 B` `$36 80` chunks, post-`$A5` `$27` opaque ID **`0xFF00`**) and writing `$3B $98`/`$99`, the SPS utility issues **`02 AE F0`** (`CPID 0xF0` controller reset) to reboot cleanly into normal `0x370`/`0x62F` operation. *(Note: `0x24F` on I-Bus is `UEC`, whereas `0x24F` on `500 kbps` P-Bus is `RDCM` Haldex XWD; see [`openRDCM`](https://github.com/jbsanderson92/openRDCM).)*

### 7.2 Verified `$1A` Live-Data & Identification DIDs (`36` Entries)

| Service | DID / PID | Parameter Name | Byte.Bit | Width (b) | Sign | Scaling / Decode | Unit |
| :---: | :---: | :--- | :---: | :---: | :---: | :--- | :---: |
| `0x1A` | **`0x90`** | Vehicle Identification Number (VIN) | `0.0` | `136` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x97`** | System Name / Engine Type | `0.0` | `128` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xC1`** | Hardware Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCB`** | End Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xC2`** | Software Module Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCC`** | Base Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xDB`** | Calibration Alpha Code | `0.0` | `16` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x99`** | Programming Date | `0.0` | `32` | `U` | `bcd_date` | — |
| `0x1A` | **`0x98`** | Repair Shop / Tester Serial | `0.0` | `80` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x9A`** | Diagnostic Data / State | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB0`** | ECU GMLAN Diagnostic Address | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x1F`** | UEC Underhood Power State ($1F) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x4D`** | UEC Underhood Live IO Flags ($4D) | `0.0` | `40` | `U` | `hex` | — |
| `0x1A` | **`0x4F`** | UEC Fluid Level Sensor Mask ($4F) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x44`** | UEC Front Lamp PWM Block ($44) | `0.0` | `80` | `U` | `hex` | — |
| `0x1A` | **`0x45`** | UEC Relay Enable Block ($45) | `0.0` | `24` | `U` | `hex` | — |
| `0x1A` | **`0x46`** | UEC Exterior Lighting Block ($46) | `0.0` | `80` | `U` | `hex` | — |
| `0x1A` | **`0x47`** | UEC Wiper & Rain Sensor Block ($47) | `0.0` | `48` | `U` | `hex` | — |
| `0x1A` | **`0x48`** | UEC Cooling Fan & Relay Block ($48) | `0.0` | `40` | `U` | `hex` | — |
| `0x1A` | **`0x4A`** | UEC Horn & Aux Output Config ($4A) | `0.0` | `24` | `U` | `hex` | — |
| `0x1A` | **`0x4B`** | UEC DRL Lighting Config ($4B) | `0.0` | `56` | `U` | `hex` | — |
| `0x1A` | **`0x4C`** | UEC Underhood Variant Byte ($4C) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x52`** | UEC Secondary Relay Word ($52) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x41`** | UEC Fog Light Front ($41) | `0.2` | `2` | `U` | `enum` | — |
| `0x1A` | **`0x41`** | UEC Headlamp washers ($41) | `1.5` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x49`** | UEC Headlamp washers ($49) | `1.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x40`** | UEC Head Lamp Type ($40) | `0.6` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x41`** | UEC Head Lamp Type ($41) | `0.7` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x41`** | UEC Head Lamp Type ($41) | `0.6` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x42`** | UEC Head Lamp Type ($42) | `3.1` | `2` | `U` | `enum` | — |
| `0x1A` | **`0x40`** | UEC Daylight Driving Lights ($40) | `0.3` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x40`** | UEC Daylight Driving Lights ($40) | `4.0` | `8` | `U` | `enum` | — |
| `0x1A` | **`0x42`** | UEC Daylight Driving Lights ($42) | `3.3` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x41`** | UEC Model Year ($41) | `0.1` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x92`** | ECU Supplier Code ($92) | `0.0` | `72` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xB2`** | ECU Manufacturing Data ($B2) | `0.0` | `40` | `U` | `hex` | — |

### 7.3 Verified `$AE` (`DeviceControl`) Front Lighting, Wiper, Horn & Relay CPIDs (`20` Entries)

| CPID | Actuator / Control Function | `param_len` | Activate Bytes | Release Bytes | Session | `$27` Gate | `0x3E` Keep-Alive |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`0x02`** | UEC Low Beam Headlamp Left | `4` | `0x80008000` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Low Beam Headlamp Right | `4` | `0x40004000` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC High Beam Headlamp Left | `4` | `0x20002000` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC High Beam Headlamp Right | `4` | `0x10001000` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Parking Light Left Front | `4` | `0x08000800` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Parking Light Right Front | `4` | `0x04000400` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Turn Signal Left Front | `4` | `0x02000200` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Turn Signal Right Front | `4` | `0x01000100` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Side Repeater Lamp Left | `4` | `0x00800080` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Side Repeater Lamp Right | `4` | `0x00400040` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Side Marker Lamp Left Front | `4` | `0x00200020` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Side Marker Lamp Right Front | `4` | `0x00100010` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Front Fog Lamp Left | `4` | `0x00080008` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x02`** | UEC Front Fog Lamp Right | `4` | `0x00040004` | `0x00000000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Horn Relay | `2` | `0x4040` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Windshield Washer Pump Relay | `2` | `0x1010` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Headlamp Washer Pump Relay | `2` | `0x0808` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Auxiliary / Extra Lights Relay | `2` | `0x0404` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Front Wiper Low Speed Relay | `2` | `0x0101` | `0x0000` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | UEC Front Wiper High Speed Relay | `2` | `0x0303` | `0x0000` | `0x10:0x02` | No | `2000 ms` |

### 7.4 Verified `$3B` (`THALIS`) Headlamp, DRL & Washer Configurations (`13` Entries)

| DID | Len (B) | Byte | Mask (`Shift`) | Configuration Parameter | Encoded Option Values | Session | `$27` Gate |
| :---: | :---: | :---: | :---: | :--- | :--- | :---: | :---: |
| **`0x41`** | `3` | `0` | `0x0C` (`>>2`) | UEC Fog Light Front | `0x00` = Without, `0x04` = With | `0x10:0x02` | No |
| **`0x41`** | `3` | `1` | `0x20` (`>>5`) | UEC Headlamp washers | `0x00` = Without / Fixed nozzle headlamp, `0x20` = Pop-up headlamp washers | `0x10:0x02` | No |
| **`0x49`** | `7` | `1` | `0xFF` (`>>0`) | UEC Headlamp washers | `0x00` = Without / Pop-up headlamp washers, `0x01` = Fixed nozzle headlamp | `0x10:0x02` | No |
| **`0x40`** | `5` | `0` | `0x40` (`>>6`) | UEC Head Lamp Type | `0x00` = Xenon type 2 / Halogen, `0x40` = Xenon | `0x10:0x02` | No |
| **`0x41`** | `3` | `0` | `0x80` (`>>7`) | UEC Head Lamp Type | `0x00` = Halogen, `0x80` = Xenon type 2 / Xenon | `0x10:0x02` | No |
| **`0x41`** | `3` | `0` | `0x40` (`>>6`) | UEC Head Lamp Type | `0x00` = Halogen / Xenon type 2, `0x40` = Xenon | `0x10:0x02` | No |
| **`0x42`** | `10` | `3` | `0x06` (`>>1`) | UEC Head Lamp Type | `0x00` = Xenon, `0x02` = Halogen | `0x10:0x02` | No |
| **`0x40`** | `5` | `0` | `0x08` (`>>3`) | UEC Daylight Driving Lights | `0x00` = Without, `0x08` = Alternative 2 | `0x10:0x02` | No |
| **`0x40`** | `5` | `4` | `0xFF` (`>>0`) | UEC Daylight Driving Lights | `0x00` = Without, `0x01` = Alternative 2 | `0x10:0x02` | No |
| **`0x42`** | `10` | `3` | `0x08` (`>>3`) | UEC Daylight Driving Lights | `0x00` = Without, `0x08` = Alternative 2 | `0x10:0x02` | No |
| **`0x41`** | `3` | `0` | `0x80` (`>>7`) | UEC Market | `0x00` = US, `0x80` = CA | `0x10:0x02` | No |
| **`0x41`** | `3` | `0` | `0x0C` (`>>2`) | UEC Market | `0x00` = EU / US, `0x04` = GB / CA, `0x08` = ME, `0x0C` = AU | `0x10:0x02` | No |
| **`0x41`** | `3` | `0` | `0x02` (`>>1`) | UEC Model Year | `0x00` = 2006, `0x02` = 2007 | `0x10:0x02` | No |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 8. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite (27 public repositories):

| Repository | Target Module / Specification | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | Master Vehicle Network & Diagnostic Guide | P + I + O + HPD | Topology, Tech 2 / CANdi architecture, GMLAN timing, `$27` flow & full CAN signal matrix |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `0x310` customization, `0x535` fuel & Virtual O-Bus coexistence |
| **[`openSID`](https://github.com/jbsanderson92/openSID)** | Saab Information Display (`SID` / `SID-HPD`) | I-Bus + HPD | Pre-MOST `0x241` I-Bus SID & `115.2 kbps` differential UART `SID-HPD` display protocol |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | P/I gateway, `M16C` 3-bank CRC, `93LC66A` NVM architecture, SAS `0x130` & stalks |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 Engine Control Module (`55569581`) | P-Bus | Dual-`MC68332` T8 telemetry, `0x301` boost, `$23` SRAM / Mode `$01` polling & `$AE` CPIDs |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` / `AF40` TCM (`55560822 AA`) | P-Bus | `SH7055` 512 KB map, `0x070000` shift/TCC calibration spec, `0x020B60` checksum & Module-03 flash |
| **[`openTCS`](https://github.com/jbsanderson92/openTCS)** | ABS / TCS / ESP Stability Module (`0x243`) | P-Bus | `0x280` wheel speeds, `0x380`/`0x091` brake/ESP telemetry & `0x210`/`0x310` ESP-OFF handshake |
| **[`openEHPS`](https://github.com/jbsanderson92/openEHPS)** | Electro-Hydraulic Power Steering (`0x244`) | P-Bus | Vehicle-speed & steering-angle pump current/RPM regulation & 15 `$1A` DIDs |
| **[`openAHL`](https://github.com/jbsanderson92/openAHL)** | Automatic Headlamp Leveling / AFL (`0x249`) | P-Bus | Bi-Xenon axle height & steering swivel telemetry, `CPID 0x01` (`0x0102` release) & `$3B` coding |
| **[`openRDCM`](https://github.com/jbsanderson92/openRDCM)** | Haldex XWD Rear Diff & `SCM` (`0x24F` / `0x7E3`) | P-Bus | XWD clutch / eLSD hydraulic pressure telemetry, 17+17 `$1A` DIDs & `$3B` coding |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I + P | Exterior lamps `0x300`, blink master `0x211`, RTC `0x520`, active-low `0xFF` `$AE` release & 20 `$3B` |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer `0x450`, `0x535` `2.6 mL/tick` fuel integration, 8 `$AE` & 67 `$3B` |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | *(This repository)* Front lamps `0x370`, 4-stage `78K0` output pipeline, 20 `$AE` (`$AE F0` reset) & 13 `$3B` |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake `0x380`, `PROFET` PWM banks, 22 `$AE` (`$AE F0` reset) & 4 `$3B` |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | `0x310` `DLC=7` getters, auto heated-seat engine (`0x070` SRS), `0x400`/`0x545` & 63-entry `$AE` table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master window/mirror/lock arbitration `0x320`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger window/curb-mirror/lock status `0x330`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openRDM`](https://github.com/jbsanderson92/openRDM)** | Rear Left & Right Door Modules (`0x24A` / `0x24B`) | I-Bus | `RLDM` (`0x340`) & `RRDM` (`0x350`) anti-pinch window/lock nodes, 31/30 DIDs & 6 `$AE` CPIDs |
| **[`openDSM`](https://github.com/jbsanderson92/openDSM)** | Driver & Passenger Seat Modules (`0x244` / `0x25A`) | I-Bus | Memory/power seat hall positioning, `AC3=0x20` 2-byte `$34` SPS quirk & 10 `$AE` motor CPIDs |
| **[`openSPA`](https://github.com/jbsanderson92/openSPA)** | Saab Parking Assistance (`12782474 AA`) | I-Bus | HCS12 `rd34_size=0`/`td36_sub=0x00` GBF stream, `0x500`/`0x183` distance/chime & `$AE` actuators |
| **[`openACM`](https://github.com/jbsanderson92/openACM)** | Airbag / Sensing & Diagnostic Module (`0x257`) | I-Bus | `0x070` SRS telltale & `b0[5]` passenger occupancy, 36 squib/sensor DIDs & 52 `$3B` `THALIS` configs |
| **[`openSRM`](https://github.com/jbsanderson92/openSRM)** | Sunroof Module (`12755983 EA`, `0x24D`) | I-Bus | `0x470` roof position/comfort-close broadcast, 28 `$1A` DIDs, 5 `$AE` CPIDs & HCS12 SPS map |
| **[`openSTC`](https://github.com/jbsanderson92/openSTC)** | Convertible Soft-Top Controller (`0x24E`) | I-Bus | Hydraulic pump/tonneau/bow latch state machine, 20 `$1A` DIDs, 2 `$AE` CPIDs & 7 `$3B` configs |
| **[`openTPMM`](https://github.com/jbsanderson92/openTPMM)** | Tire Pressure Monitoring Module (`0x25F`) | I-Bus | `0x530` 4-corner RF sensor ID/pressure/temp/battery telemetry, 24 `$1A` DIDs & 9 `$3B` placard configs |
| **[`openSLM`](https://github.com/jbsanderson92/openSLM)** | Shift Lock / Selector Lever Module (`0x25C`) | I-Bus | `0x230` PRNDM & Sentronic `M`/`+`/`-` gate broadcast, key/shift-lock solenoids & 2 `$AE` CPIDs |
| **[`openEHU`](https://github.com/jbsanderson92/openEHU)** | Entertainment Head Unit & Telematics (`0x258`+) | I-Bus + O-Bus | MY07+ `EHU` (`0x258`), `UHP` (`0x259`), `SDAR` (`0x253`), `OnStar` (`0x24D`/`0x25D`) & MOST coexistence |
| **[`openAHM`](https://github.com/jbsanderson92/openAHM)** | Additional / Parking Heater Module (`0x25E`) | I-Bus | Fuel-fired combustion fan/glow-pin/metering-pump/coolant-pump telemetry, ACC wake & 15 `$1A` DIDs |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 9. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **License:** Released under the **[MIT License](LICENSE)** — free to use, study, modify, and redistribute with attribution.
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, seed-to-key algorithms, and immobilizer access-control secrets are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `TIS2000`, `GlobalTIS`, `Trionic`, `Aisin`, `Haldex`, `Valeo`, `Delphi`, `Bosch`, `Lear`, `Continental`, `Hella`, `Webasto`, `Eberspächer`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/restraint/brake regulations, and off-road or bench validation before operation. Always verify front headlamp, turn-signal, and wiper operation before driving.
