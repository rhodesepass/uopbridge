#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>
#include <stdbool.h>
#include "ch32_platform.h"
#define ESP_EN_PIN 12u
#define ESP_BOOT_PIN 13u
bool uart_set_line(uint32_t baud, uint8_t stop, uint8_t parity, uint8_t bits);
void esp_control(uint16_t bits);
void bridge_esp_download(void);
void bridge_finish(bool reset_esp);
void bridge_reset(void);
#endif
