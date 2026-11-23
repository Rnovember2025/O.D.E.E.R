#include <stdio.h>
#include "pico/stdlib.h"
#include "HotspotDetection.h"
#include "Thermal_Camera_Main.h"
#include "MI48xx.h"
#include "I2C_To_ESP32.h"
#include "Transform.h"

int main()
{
    stdio_init_all();

    setup_I2C_0();

    multicore_launch_core1(thermal_camera_main);

    Coordinate hotspot_location;
    hotspot_location.row = 0;
    hotspot_location.column = 0;
    
    uint8_t success = 0;

    while (true) {
        Frame *frame_ptr = (Frame *)multicore_fifo_pop_blocking();

        // //print the whole frame to the console
        // for (int i = 0; i < 62; i++) {
        //     for (int j = 0; j < 80; j++) {
        //         uint16_t temp = (*frame_ptr)[i][j];
        //         printf("%d ", temp);
        //     }
        //     printf("\n");
        // }
        // printf("\n\n");

        gpio_put(ON_BOARD_LED, 1);

        Detect_Hotspot(frame_ptr, &hotspot_location);

        Transform(&hotspot_location);

        success = Write_ESP32(&hotspot_location);

        printf("%d, %d, %d\n\n", hotspot_location.row, hotspot_location.column, success);

        gpio_put(ON_BOARD_LED, 0);
    }
}
