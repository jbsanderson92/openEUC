/*
 * open_uec.h — Clean-room Saab 9-3 (9440) C99 protocol reference header (openUEC)
 * Mapped out at 3 AM so these cars stay on the road. Every donation helps! 😂
 * Tip jar: https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_UEC_H
#define OPEN_UEC_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UEC_IBUS_DIAG_RX_ID       0x24Fu
#define UEC_IBUS_DIAG_TX_ID       0x64Fu
#define UEC_IBUS_UUDT_TX_ID       0x54Fu
#define UEC_IBUS_VNMF_ID          0x62Fu
#define UEC_IBUS_SYNC_144_ID      0x144u
#define UEC_IBUS_LIGHTS_370_ID    0x370u

#define UEC_SPS_CHUNK_BYTES       240u
#define UEC_SEC_ALGO_ID           0xFF00u
#define UEC_CPID_POST_FLASH_RESET 0xF0u

static inline void uec_build_post_flash_reset_aef0(uint8_t can_sf[8]) {
    memset(can_sf, 0, 8u);
    can_sf[0] = 0x02u;
    can_sf[1] = 0xAEu;
    can_sf[2] = UEC_CPID_POST_FLASH_RESET;
}

static inline void uec_build_ae_cmd(uint8_t can_sf[8], uint8_t cpid, uint8_t mask) {
    memset(can_sf, 0, 8u);
    can_sf[0] = 0x03u;
    can_sf[1] = 0xAEu;
    can_sf[2] = cpid;
    can_sf[3] = mask;
}

#ifdef __cplusplus
}
#endif

#endif /* OPEN_UEC_H */
