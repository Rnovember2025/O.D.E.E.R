#include "I2C_To_ESP32.h"
#include "pico/stdlib.h"
#include "HotspotDetection.h"

void setup_I2C_0(void) {
    i2c_init(ESP_32_I2C, 100 * 1000);
    gpio_set_function(16, GPIO_FUNC_I2C);
    gpio_set_function(17, GPIO_FUNC_I2C);
    gpio_pull_up(16);
    gpio_pull_up(17);
}

uint8_t Write_ESP32(Coordinate *coords) {
    uint8_t buffer[4] = {(uint8_t)(coords->row >> 8),    (uint8_t)(coords->row & 0x00FF), 
                         (uint8_t)(coords->column >> 8), (uint8_t)(coords->column & 0x00FF)};
    return i2c_write_timeout_us(ESP_32_I2C, ESP_32_ADDRESS, buffer, 4, false, 10000);
}

uint8_t Read_ESP32(Coordinate *coords) {
    uint8_t buffer[4] = {0};
    uint8_t val = i2c_read_timeout_us(ESP_32_I2C, ESP_32_ADDRESS, buffer, 4, false, 10000);
    coords->row = ((uint16_t)buffer[0] << 8) | buffer[1];
    coords->column = ((uint16_t)buffer[2] << 8) | buffer[3];
    return val;
}