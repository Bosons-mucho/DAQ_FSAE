#ifndef INC_CAN_UNIT_H_
#define INC_CAN_UNIT_H_

#include "main.h"
#include <stdint.h>

/* ADS1115 measurement message: standard 11-bit CAN identifier. */
#define CAN_UNIT_ADS1115_DATA_ID        0x001U
#define CAN_UNIT_ADS1115_TX_PERIOD_MS   10U
#define CAN_UNIT_ADS1115_DATA_DLC       6U

/* Byte layout for CAN_UNIT_ADS1115_DATA_ID (all 16-bit values big-endian):
 *   0..1: signed ADS1115 raw counts
 *   2..3: signed millivolts
 *   4:    bit 0 = reading valid
 *   5:    rolling successful-read counter
 */
typedef struct
{
  HAL_StatusTypeDef start_status;
  HAL_StatusTypeDef tx_status;
  uint32_t tx_mailbox;
  uint32_t tx_good_count;
  uint32_t tx_bad_count;
} CAN_UnitDiagnostics;

extern volatile CAN_UnitDiagnostics can_unit_diag;

HAL_StatusTypeDef CAN_Unit_Init(CAN_HandleTypeDef *hcan);
HAL_StatusTypeDef CAN_Unit_SendADS1115(int16_t raw_value,
                                      uint8_t reading_valid,
                                      uint8_t sequence);

#endif /* INC_CAN_UNIT_H_ */
