#include <stdio.h>
#include "pico/stdlib.h"
#include "HotspotDetection.h"
#include "Thermal_Camera_Main.h"
#include "MI48xx.h"
#include "I2C_To_ESP32.h"
#include "Transform.h"
#include "hardware/sync.h"
#include "ImportantDefines.h"

int main() {
    stdio_init_all();
    setup_I2C_0();
    Setup_Capture_GPIO();

    multicore_launch_core1(thermal_camera_main);

    Coordinate hotspot_location = {0};
    Transform_Data tdata;

    uint16_t count_frames = 0;
    uint8_t include_header = INCLUDE_HEADER ? 1 : 0;

    while (true) {
        uint32_t frame_ptr = multicore_fifo_pop_blocking();
        uint16_t *frame = (uint16_t *)(uintptr_t)frame_ptr;  __dmb();

        if (gpio_get(CALIBRATE_PIN) == 0) {
            Get_Transform(&tdata);
        }

        gpio_put(ON_BOARD_LED, 1);
        if (Detect_Hotspot_Average(frame, &hotspot_location)) {
            Transform(&hotspot_location);
            printf("%d\n", Write_ESP32(&hotspot_location));
        }
        gpio_put(ON_BOARD_LED, 0);

        printf("%d, %d, %d\n", hotspot_location.row, hotspot_location.column, ++count_frames);
    }
}