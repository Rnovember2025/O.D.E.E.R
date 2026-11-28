#include "Thermal_Camera_Main.h"

void thermal_camera_main(void)
{
    sleep_ms(2000);

    Start_SPI();
    Setup_GPIO();
    Start_I2C();

    uint8_t status;
    uint32_t millis = 0;
    uint32_t last_millis = 0;

    gpio_put(ON_BOARD_LED, 1);
    Reset_Camera();
    //wait for booting up bit to be set
    while(true) {
        status = I2C_Read(STATUS);
        if (status & BOOTING_UP) {break;}
        sleep_ms(50);
    }
    //wait for booting up bit to be cleared
    while(true) {
        status = I2C_Read(STATUS);
        if (!(status & BOOTING_UP)) {break;}
        sleep_ms(50);
    }
    gpio_put(ON_BOARD_LED, 0);

    Enable_Median_Filter();
    Set_Temporal_Filter(0xFFFF);
    Enable_Temporal_Filter();
    Set_Frame_Rate_Divider(1);

    sleep_ms(50); //Give time for camera to apply changes.
    
    static uint16_t frames[3][4960];

    uint8_t frame_number = 0;

    uint16_t *frame_ptr;

    I2C_Write(FRAME_MODE, CONTINUOUS_STREAM | NO_HEADER); //Single frame mode for now, eventually will need to do continuous mode. (if it works).

    while (true) {
        //wait for the Data Ready GPIO pin READY_PIN to go high, indicating that the camera has finished capturing a frame
        uint64_t wait_high_timer = time_us_64();
        while (!gpio_get(READY_PIN)) { //could use interupts here eventually.
            if (time_us_64() - wait_high_timer > 250000) {  //Need to restart continuous mode, cause something went wrong...
                I2C_Write(FRAME_MODE, CONTINUOUS_STREAM | NO_HEADER);
                wait_high_timer = time_us_64();
            }
            sleep_us(50);
        }

        SPI_Read(false, frames[frame_number]);
        frame_ptr = frames[frame_number];
        __dmb();

        multicore_fifo_push_blocking((uint32_t)(uintptr_t)frame_ptr);

        if (++frame_number >= 3) { //Cycles through the ten places to store frames. This hopefully makes it so that the main core doesn't use it at the same time.
            frame_number = 0;
        }
        
        uint64_t wait_low_timer = time_us_64();
        while (gpio_get(READY_PIN)) {
            if (time_us_64() - wait_low_timer > 2000) { break; }
            sleep_us(20);
        }
    }
}
