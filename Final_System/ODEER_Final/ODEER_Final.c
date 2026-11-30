#include <stdio.h>
#include "pico/stdlib.h"
#include "HotspotDetection.h"
#include "Thermal_Camera_Main.h"
#include "MI48xx.h"
#include "I2C_To_ESP32.h"
#include "Transform.h"
#include "hardware/sync.h"

int main() {
    stdio_init_all();
    setup_I2C_0();

    multicore_launch_core1(thermal_camera_main);

    Coordinate hotspot_location;
    hotspot_location.row = 0;
    hotspot_location.column = 0;

    uint16_t count_frames = 0;

    while (true) {
        uint32_t frame_ptr = multicore_fifo_pop_blocking();
        uint16_t *frame = (uint16_t *)(uintptr_t)frame_ptr;
        __dmb();

        gpio_put(ON_BOARD_LED, 1);
        if (Detect_Hotspot_Average(frame, &hotspot_location)) {
            Transform(&hotspot_location);
            Write_ESP32(&hotspot_location);
        }
        gpio_put(ON_BOARD_LED, 0);

        printf("%d, %d, %d\n", hotspot_location.row, hotspot_location.column, ++count_frames);
    }
}

// //print the whole frame to the console
// for (int i = 0; i < 62; i++) {
//     for (int j = 0; j < 80; j++) {
//         uint16_t temp = frame[i*80 + j];
//         printf("%d ", temp);
//     }
//     printf("\n");
// }
// printf("\n\n");