# openUEC — Saab 9-3 (2003–2006 / 9440) Underhood Electrical Center Protocol & Emulation Specification

> [!CAUTION]
> **Disclaimer:** This software is provided "as is", without warranty of any kind. I am not responsible for any damage, data loss, or other consequences resulting from your use of this project. Use at your own risk.

## Support

If you find this project useful and want to fuel more 3AM builds, consider [buying me a coffee / donating via PayPal](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD).

---

A hardware-agnostic, clean-room technical specification for understanding, monitoring, or replicating the **UEC (Underhood Electrical Center)** on a 2003–2006 Saab 9-3 (9440 / Trionic 8).

It would be possible to give the UEC its own relay to engage the motor starter instead of using T8 ECU if immobilizer is disabled.  

All CAN IDs, DLCs, RAM buffer addresses, and internal state-machine offsets below are verified directly from GlobalTIS **`01_MOD5402_12783250BE.gbf`** (MY06 Standard All, Lear `0400`, NEC 78K0).

---

## 1. Bus Architecture & Node Identity

The UEC is an **I-Bus-only** module (33.333 kbps Single-Wire CAN) mounted in the engine bay. It drives front exterior lighting, front wipers/washers, horn, and underhood relays, and reports front bulb/relay feedback back onto I-Bus.

> **No Immobilizer Marriage Required:** Unlike the MIU, BCM, and ICM2, the UEC does **not** listen to CIM security challenge `0x040` and does **not** transmit an `0x04x` security response. A replacement or emulated UEC does not need to be married to the car's CIM.

| Parameter | Value |
| :--- | :--- |
| **Physical Bus** | I-Bus (33.333 kbps SWCAN, 11-bit standard IDs) |
| **VNMF Node ID** | `0x0F` (`0x62F` heartbeat) |
| **Immobilizer Marriage** | None (no `0x040` RX / no `0x04x` TX) |
| **GMLAN Diag Request (RX)** | `0x24F` (ISO 15765-2 / ISO-TP) |
| **GMLAN Diag Response (TX)** | `0x64F` (USDT) / `0x54F` (UUDT DTC stream) |
| **Functional Diag (RX)** | `0x101` (`0x28` DisableNormalComm, `0x3E` TesterPresent, `0x20` ReturnToNormal) |

---

## 2. Complete UEC Transmit (TX) Matrix — 8 Frames

Extracted from the UEC split-byte CAN TX descriptor table (`0xD6D0`–`0xD6E7`) and TX RAM pointer table (`0xD6E9`):

| CAN ID | DLC | Rate / Trigger | Role |
| :--- | :---: | :--- | :--- |
| **`0x144`** | 1 | Event / Periodic | **Underhood & Ignition Relay Feedback** (paired with RX `0x143`) |
| **`0x370`** | 4 | Periodic / Event | **Front Body, Relay & Lamp Feedback** |
| **`0x375`** | 1 | Event / Periodic | **Front Lighting / Auxiliary Relay Status** |
| **`0x54F`** | 8 | On `0xA9` / `0xAA` | **GMLAN UUDT DTC & Live Telemetry Stream** |
| **`0x582`** | 1 | Event | **Short UEC Status / Fault Flag** |
| **`0x62F`** | 8 | 3000 ms (Awake) | **VNMF Network Management Heartbeat (Node `0x0F`)** |
| **`0x64F`** | 8 | On `0x24F` Diag | **GMLAN USDT Diagnostic Response** |
| **`0x781`** | 0 | On Diag / Cal | **Engineering / Calibration TX** |

---

## 3. Complete UEC Receive (RX) Matrix — 16 Frames

Extracted from the UEC split-byte CAN RX descriptor table (`0xD753`–`0xD782`) and RX RAM pointer table (`0xD793`):

| CAN ID | DLC | RAM Buffer | Source | Role / Signals Consumed |
| :--- | :---: | :---: | :--- | :--- |
| **`0x060`** | 2 | `0xFCF1` | **CIM** | **Ignition & Bus Sleep State** (`00 00` = Sleep; `b0 & 0x80` gated by power-mode logic) |
| **`0x090`** | 1 | `0xFCF0` | Powertrain | Wake / Powertrain Status |
| **`0x101`** | 0* | `0x0000` | Tech 2 / SPS | **GMLAN Functional Diagnostics** (`0x28` Mute, `0x3E` Keep-Alive, `0x20` Resume) |
| **`0x108`** | 6 | `0xFCEA` | CIM (from T8) | Engine RPM, Vehicle Speed, Coolant Temp (speed-sensitive wipers / DRLs) |
| **`0x143`** | 1 | `0xFCE9` | CIM / Power | **Underhood Power / Relay Coordination** (packed 3-bit mode + 2 handshake flags) |
| **`0x160`** | 4 | `0xFCE5` | Powertrain | A/C Clutch & Cooling Fan Requests |
| **`0x200`** | 2 | `0xFCE3` | Body / CIM | Horn & Washer Command |
| **`0x210`** | 8 | `0xFCDB` | BCM | Body & Comfort Controls |
| **`0x211`** | 4 | `0xFCD7` | BCM | Body Switch Status |
| **`0x24F`** | 0* | `0x0000` | Tech 2 / SPS | **GMLAN Physical Diagnostic Request (ISO-TP)** |
| **`0x290`** | 5 | `0xFCD2` | **CIM** | **Wiper, Washer & Turn Signal Stalks** |
| **`0x300`** | 2 | `0xFCD0` | **BCM** | **Exterior Lights Command** (Parking `0x01`, Low `0x02`, High `0x04`, Front Fogs `0x08`) |
| **`0x310`** | 6 | `0xFCCA` | ICM2 | Settings & ESP Status |
| **`0x380`** | 1 | `0xFCC9` | Body | Auxiliary Lighting Control |
| **`0x490`** | 2 | `0xFCC7` | BCM | Door Ajar & Chime Requests |
| **`0x520`** | 6 | `0xFCC1` | BCM | Master Vehicle Clock & Date |

*\*`DLC = 0` in the firmware table denotes variable-length ISO-TP acceptance.*

---

## 4. Deep-Dive Signal & Output Logic (From 78K0 Disassembly)

### `0x143` (`RAM 0xFCE9`) — Packed Power / Relay Control Byte
Paired with TX `0x144` (DLC `1`). Decoded from routines `0x962F` and `0x9D1C`–`0x9D56`:

| Bit(s) | Mask | Function |
| :--- | :---: | :--- |
| **Bits 2–4** | `0x1C` | **3-bit Mode / State Field (`0`–`7`).** Extracted, evaluated, and updated locally before mirroring state out on `0x144`. |
| **Bit 6** | `0x40` | **Control / Handshake Flag A.** Tested at `0x962F`, cleared/acknowledged at `0x9651`. |
| **Bit 7** | `0x80` | **Control / Handshake Flag B.** Gates the 3-bit state machine in bits 2–4 (`0x9639` / `0x9D26`). |

### End-to-End Ignition & Output Driver Chain
The UEC does **not** fire outputs straight from a raw CAN bit. Every smart high-side FET / relay channel passes through a 4-stage pipeline:

1. **CAN RX (`0x060` → `0xFCF1`):** CIM broadcasts ignition and wake state.
2. **Power-Mode Gate (`0xA8A0`–`0xA960`):** Cross-checks `0xFCF1` Bit 7 (`0x80`), internal power-mode enum `0xFE91` (`0x01` or `0x02`), and interlock flags (`0xFBF8` Bit 0, `0xFEBF` Bit 0, `0xFEB3` Bit 5) to update master ignition state **`RAM 0xFB3C`** (`0x00` = Active, `0x01` = Standby/Off).
3. **Output Shadow Registers (`0xAA0E`–`0xAD6D`):** Reads `0xFB3C`, sets/clears channel bits in **`0xFEC2` / `0xFEC3` / `0xFEC4`**, and invokes the channel dispatcher **`0xAF33`** with channel ID `0`–`7`.
4. **Dispatcher (`0xAF33`) & Hardware Drivers (`0xADEC`–`0xAF09`):**
   * Checks fault/short-circuit lockout byte (`0xFD6A`–`0xFD73`; `== 0x02` forces output OFF).
   * Checks GMLAN `0xAE` DeviceControl override (`0xFE2E`, `0xFE2F`, and bitmask `0xFD53`).
   * Writes `0xFF` (ON) or `0x00` (OFF) directly to NEC 78K0 Timer/PWM SFRs (`0xFFC3`–`0xFFC6`) and latches via `0xFFCC` / `0xFFCD`, reloading inrush-blanking timer `0xFEB4` / `0xFEB5` with `0x05`.

| Channel | Shadow Bit | Lockout Byte | `0xAE` ID (`0xFE2E`) | Driver | Hardware SFR | Latch SFR |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: |
| **0** | `0xFEC2` Bit 0 | `0xFD73` | `0x09` | `0xAE64` | `0xFFC3` | `0xFFCC` |
| **1** | `0xFEC2` Bit 2 | `0xFD72` | `0x08` | `0xAE3D` | `0xFFC4` | `0xFFCC` |
| **2** | `0xFEC2` Bit 4 | `0xFD6C` | `0x02` | `0xAE16` | `0xFFC5` | `0xFFCD` |
| **3** | `0xFEC2` Bit 6 | `0xFD6D` | `0x03` | `0xADEC` | `0xFFC6` | `0xFFCD` |
| **4** | `0xFEC3` Bit 0 | `0xFD6B` | *(`0xAEB5`)* | `0xAEB5` | — | — |
| **5** | `0xFEC3` Bit 2 | `0xFD6A` | *(`0xAE8B`)* | `0xAE8B` | — | — |
| **6** | `0xFEC3` Bit 4 | `0xFD71` | *(`0xAF09`)* | `0xAF09` | — | — |
| **7** | `0xFEC3` Bit 6 | `0xFD70` | *(`0xAEDF`)* | `0xAEDF` | — | — |

---

## 5. Starter Relay (`R8`) & Unused UEC Relay Notes

* **Starter Relay `R8` Is NOT UEC-Controlled:** Although `R8` is physically plugged into the UEC fusebox, its coil is hardwired directly to **Trionic 8 (ECM)**. To command `R8` over GMLAN, send Service **`0xAE` (`DeviceControl`)** to **`0x7E0` (P-Bus, 500 kbps)** with Ignition Relay `R11` ON and `RPM == 0`.
* **Repurposing Unused MCU-Controlled UEC Relays:** On a 2006 2.0t (B207) Sedan/Convertible, **`R10`** (Rear Window Washer, Fuse F12 10A), **`R14`** (Headlamp Washer, Fuse F15 30A, if unequipped), and **`R5`** (Aux High Beam, Fuse F24 20A) are MCU-controlled slots that can be triggered over I-Bus (`0x24F` `0xAE` or stalk spoof).
  * *Safety:* Never run the 40A starter solenoid directly through `R10`—use `R10` pin 87 only to energize `R8`'s coil, and always enforce `RPM == 0` (`0x108`) plus Park/Neutral/Clutch interlocks.

---

## 6. Core TX Behavior & Diagnostic Compliance

* **`0x62F` (VNMF Heartbeat):** Transmit `00 00 00 00 00 00 00 00` every **3000 ms** while `0x060` is awake. Stop immediately when `0x060` drops to `00 00` (or times out > 5 s) so I-Bus can sleep.
* **`0x370` / `0x375` (Feedback):** Mirror active relay/MOSFET states and keep fault bits cleared (`0x00`) to prevent false SID bulb-out warnings.
* **`0x24F` → `0x64F` / `0x54F` (GMLAN):**
  * `0x1A` (`ReadDataByIdentifier`): Reply on `0x64F` with part number `12783250`.
  * `0xA9` (`ReadDiagnosticInformation`): Reply on `0x54F` with `81 00 00 00 7E` (0 DTCs).
  * `0xAA` (`ReadDataByPacketIdentifier`): Streams live relay/input telemetry on `0x54F`.
  * `0xAE` (`DeviceControl`): Directly overrides individual UEC outputs.
  * `0x101` (`0x28` / `0x3E` / `0x20`): Mute all periodic TX on `0x28` (`DisableNormalComm`); resume on `0x20` (`ReturnToNormal`) or after a 5-second `0x3E` timeout.

---

## 7. Factory UEC Firmware Map (`12783250 BE`)

Verified from GlobalTIS **`01_MOD5402_12783250BE.gbf`** (MY06 Standard All):

* **Hardware / Supplier:** Lear Corporation (`UEC` at `0xD534`, `LEAR 0400` at `0xD548`)
* **MCU:** **NEC 78K0** (`uPD78F08xx` series, 8-bit Little-Endian, unbanked 64 KB address space)
* **SPS Flash Driver:** `02_MOD2410_12798092FB.gbf` (Type `0x0002`, loads to `0xF000`, `1,354` bytes, `0x5A` / 90-byte stride)
* **GBF TransferData Chunk Stride:** **`152` bytes (`0x98`)**

| Region | Address Range | Contents |
| :--- | :--- | :--- |
| **Application Flash** | `0x2900`–`0xEC5F` | Single contiguous 50,016-byte image |
| **Power-Mode Gate** | `0xA8A0`–`0xA960` | Evaluates `0x060` (`0xFCF1`) + `0xFE91` → writes master state `0xFB3C` |
| **Output Dispatcher** | `0xAF33`–`0xB006` | Channels 0–7 shadow-bit, lockout, and driver dispatch |
| **Hardware Drivers** | `0xADEC`–`0xAF09` | `0xAE` override check + 78K0 Timer/PWM SFR (`0xFFC3`–`0xFFC6`) writes |
| **Module Metadata** | `0xD530`–`0xD55F` | ASCII identifiers (`UEC`, `LEAR 0400`) & configuration headers |
| **CAN TX Table** | `0xD6D0`–`0xD6F8` | Split 1-byte `id << 5` arrays (`0xD6D0` Hi, `0xD6D8` Lo), DLCs (`0xD6E0`), RAM ptrs (`0xD6E9`) |
| **CAN RX Table** | `0xD753`–`0xD7B2` | Split 1-byte `id << 5` arrays (`0xD753` Hi, `0xD763` Lo), DLCs (`0xD773`), RAM ptrs (`0xD793`) |
| **Interrupt Vectors** | `0xEC03`–`0xEC5F` | Relocated 78K0 `BR !addr16` (`9B <lo> <hi>`) jump table; default unused vector `0x9ECC` |

---

## 8. Clean-Room `openUEC` Reference Emulator (C99)

```c
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    bool     bus_awake;
    bool     comm_muted;
    uint32_t last_060_ms;
    uint32_t last_vnmf_ms;
    uint32_t last_fb_ms;

    // Decoded underhood output commands
    bool     parking_lights;
    bool     low_beam;
    bool     high_beam;
    bool     front_fogs;
    bool     left_turn;
    bool     right_turn;
    uint8_t  power_mode_143;
} openuec_t;

// Hardware-agnostic CAN & output hooks
void ibus_tx(uint32_t id, const uint8_t *data, uint8_t dlc);
void ibus_sleep(bool enable);
void uec_apply_relays(const openuec_t *u);

void openuec_on_rx(openuec_t *u, uint32_t id, const uint8_t *d, uint8_t dlc, uint32_t now_ms) {
    if (id == 0x060 && dlc >= 2) {
        u->last_060_ms = now_ms;
        bool awake = (d[0] != 0x00);
        if (awake != u->bus_awake) {
            u->bus_awake = awake;
            ibus_sleep(!awake);
        }
    }
    else if (id == 0x101 && dlc >= 2) {
        if (d[1] == 0x28) u->comm_muted = true;   // DisableNormalComm
        if (d[1] == 0x20) u->comm_muted = false;  // ReturnToNormal
    }
    else if (id == 0x143 && dlc >= 1) {
        u->power_mode_143 = (d[0] >> 2) & 0x07;
        uint8_t f144[1] = { d[0] };
        ibus_tx(0x144, f144, 1);
    }
    else if (id == 0x300 && dlc >= 2) {
        u->parking_lights = (d[0] & 0x01) != 0;
        u->low_beam       = (d[0] & 0x02) != 0;
        u->high_beam      = (d[0] & 0x04) != 0;
        u->front_fogs     = (d[0] & 0x08) != 0;
        uec_apply_relays(u);
    }
    else if (id == 0x290 && dlc >= 2) {
        u->left_turn  = (d[0] & 0x01) != 0;
        u->right_turn = (d[0] & 0x02) != 0;
        uec_apply_relays(u);
    }
    else if (id == 0x24F && dlc >= 2) {
        if (d[1] == 0xA9) {
            const uint8_t no_dtcs[5] = { 0x81, 0x00, 0x00, 0x00, 0x7E };
            ibus_tx(0x54F, no_dtcs, 5);
        }
    }
}

void openuec_tick(openuec_t *u, uint32_t now_ms) {
    if (u->bus_awake && (now_ms - u->last_060_ms > 5000)) {
        u->bus_awake = false;
        ibus_sleep(true);
        return;
    }
    if (!u->bus_awake || u->comm_muted) return;

    // 1. Front Relay / Lamp Feedback (0x370) every 500 ms
    if (now_ms - u->last_fb_ms >= 500) {
        uint8_t f370[4] = { 0x00, 0x00, 0x00, 0x00 };
        ibus_tx(0x370, f370, 4);
        u->last_fb_ms = now_ms;
    }

    // 2. VNMF Heartbeat (0x62F) every 3000 ms
    if (now_ms - u->last_vnmf_ms >= 3000) {
        const uint8_t vnmf[8] = { 0 };
        ibus_tx(0x62F, vnmf, 8);
        u->last_vnmf_ms = now_ms;
    }
}