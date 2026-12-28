// The two functions of DJI's libraries that the fcc hooks sit in front of, pretended: what reaches them is kept.
#include <stdint.h>
#include <string.h>

uint8_t dji_last_value, dji_calls;
uint16_t dji_last_param;
uint8_t dji_last_cmd;

int _Z17utilSendEventSynchhhhPvjS_Pjhj(uint8_t host, uint8_t index, uint8_t set, uint8_t cmd, void *data, uint32_t len,
                                      void *ack, uint32_t *ack_len, uint8_t tries, uint32_t timeout) {
    (void)host; (void)index; (void)set; (void)ack; (void)ack_len; (void)tries; (void)timeout;
    dji_calls++;
    dji_last_cmd = cmd;
    if (len >= 3) { memcpy(&dji_last_param, data, 2); dji_last_value = ((uint8_t *)data)[2]; }
    return 0;
}

int DeviceVTAbilityHAMEnabled_Push(int on) { return on; }
