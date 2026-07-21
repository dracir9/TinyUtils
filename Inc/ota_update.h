/**
 * @file   ota_update.h
 * @author Ricard Bitriá Ribes (https://github.com/dracir9)
 * Created Date: 15-10-2025
 * -----
 * Last Modified: 21-07-2026
 * Modified By: Ricard Bitriá Ribes
 * -----
 */

#ifndef OTA_UPDATE_H
#define OTA_UPDATE_H

#ifdef __cplusplus
extern "C" {
#endif

void OTA_SetFlag(volatile uint32_t *magic_addr);

void OTA_ClearFlag(volatile uint32_t *magic_addr);

uint8_t OTA_CheckFlag(volatile uint32_t *magic_addr);

void JumpToBootloader(void);

#ifdef __cplusplus
}
#endif

#endif // OTA_UPDATE_H
