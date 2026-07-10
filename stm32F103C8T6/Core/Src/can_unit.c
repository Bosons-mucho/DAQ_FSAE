#include "can_unit.h"

static CAN_HandleTypeDef *can_handle;

volatile CAN_UnitDiagnostics can_unit_diag =
{
  .start_status = HAL_ERROR,
  .tx_status = HAL_ERROR,
  .tx_mailbox = 0U,
  .tx_good_count = 0U,
  .tx_bad_count = 0U
};

HAL_StatusTypeDef CAN_Unit_Init(CAN_HandleTypeDef *hcan)
{
  if (hcan == NULL)
  {
    can_unit_diag.start_status = HAL_ERROR;
    return HAL_ERROR;
  }

  can_handle = hcan;
  can_unit_diag.start_status = HAL_CAN_Start(can_handle);
  return can_unit_diag.start_status;
}

HAL_StatusTypeDef CAN_Unit_SendADS1115(int16_t raw_value,
                                      uint8_t reading_valid,
                                      uint8_t sequence)
{
  CAN_TxHeaderTypeDef tx_header = {0};
  uint8_t tx_data[CAN_UNIT_ADS1115_DATA_DLC] = {0};
  int32_t millivolts;
  uint32_t mailbox;

  if ((can_handle == NULL) ||
      (can_unit_diag.start_status != HAL_OK))
  {
    can_unit_diag.tx_status = HAL_ERROR;
    can_unit_diag.tx_bad_count++;
    return HAL_ERROR;
  }

  if (HAL_CAN_GetTxMailboxesFreeLevel(can_handle) == 0U)
  {
    can_unit_diag.tx_status = HAL_BUSY;
    can_unit_diag.tx_bad_count++;
    return HAL_BUSY;
  }

  /* ADS1115 PGA is +/-4.096 V, giving 0.125 mV per raw count. */
  millivolts = ((int32_t)raw_value * 125) / 1000;

  tx_header.StdId = CAN_UNIT_ADS1115_DATA_ID;
  tx_header.IDE = CAN_ID_STD;
  tx_header.RTR = CAN_RTR_DATA;
  tx_header.DLC = CAN_UNIT_ADS1115_DATA_DLC;
  tx_header.TransmitGlobalTime = DISABLE;

  /* Preserve signed values as two's-complement and transmit MSB first. */
  tx_data[0] = (uint8_t)((uint16_t)raw_value >> 8);
  tx_data[1] = (uint8_t)raw_value;
  tx_data[2] = (uint8_t)((uint16_t)millivolts >> 8);
  tx_data[3] = (uint8_t)millivolts;
  tx_data[4] = (reading_valid != 0U) ? 0x01U : 0x00U;
  tx_data[5] = sequence;

  can_unit_diag.tx_status = HAL_CAN_AddTxMessage(can_handle,
                                                 &tx_header,
                                                 tx_data,
                                                 &mailbox);
  if (can_unit_diag.tx_status == HAL_OK)
  {
    can_unit_diag.tx_mailbox = mailbox;
    can_unit_diag.tx_good_count++;
  }
  else
  {
    can_unit_diag.tx_bad_count++;
  }

  return can_unit_diag.tx_status;
}
