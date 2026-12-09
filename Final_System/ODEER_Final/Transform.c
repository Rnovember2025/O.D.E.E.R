#include "Transform.h"

void Transform(Coordinate *hotspot_location) {
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;    
    pos_x = start1 + (uint16_t)roundf(((589.0f - 435.0f) / 79.0f) * hotspot_location->column);
    pos_y = start2 + (uint16_t)roundf(((572.0f - 452.0f) / 61.0f) * hotspot_location->row);
    hotspot_location->column = pos_x;
    hotspot_location->row = pos_y;
}

void Transform_Linear_Algebra(Coordinate *hotspot_location, Transform_Data *tdata) {
    hotspot_location->row = tdata->a*(hotspot_location->row - tdata->x2i) +
                            tdata->b*(hotspot_location->column - tdata->y2i) +
                            tdata->x2a;
    hotspot_location->column = tdata->c*(hotspot_location->row - tdata->x2i) +
                               tdata->d*(hotspot_location->column - tdata->y2i) +
                               tdata->y2a;
}

float Servo_Angle_To_Real_Angle(float angle) {
    return (3.141592f/180.0f)*(300.0f/1023.0f)*angle;
}

float Real_Angle_To_Servo_Angle(float angle) {
    return (180.0f/3.141592f)*(1023.0f/300.0f)*angle;
}

void Get_Transform(Transform_Data *tdata) {
    uint8_t torque_off[] = {0xFF, 0xFF, 0xFF, 0xFF};
    i2c_write_timeout_us(ESP_32_I2C, ESP_32_ADDRESS, torque_off, 4, false, 1000);
    Coordinate hotspot_location;
    uint8_t point_index = 0;
    uint8_t debounce = 1;
    uint8_t released = 0;
    uint8_t include_header = INCLUDE_HEADER ? 1 : 0;

    float x1a;
    float y1a;
    float x1i;
    float y1i;
    float x2a;
    float y2a;
    float x2i;
    float y2i;
    float x3a;
    float y3a;
    float x3i;
    float y3i;

    for (;;) {
        uint32_t frame_ptr = multicore_fifo_pop_blocking();
        uint16_t *frame = (uint16_t *)(uintptr_t)frame_ptr;
        __dmb();

        debounce = (debounce << 1) | gpio_get(CALIBRATE_PIN);
        if (debounce == 0xFF) {
            released = 1;
            gpio_put(ON_BOARD_LED, 0);
        }
        
        if ((debounce == 0) && (released == 1)) {
            gpio_put(ON_BOARD_LED, 1);
            released = 0;
            Coordinate angles;
            Read_ESP32(&angles);
            printf("Angle1: %d, Angle2: %d\n", angles.row, angles.column);
            switch (point_index) {
            case 0: //get first point
                x1a = angles.row;
                y1a = angles.column;
                x1i = hotspot_location.row;
                y1i = hotspot_location.column;
                break;
            case 1: //get second point
                x2a = angles.row;
                y2a = angles.column;
                x2i = hotspot_location.row;
                y2i = hotspot_location.column;
                break;
            case 2: //get third point
                x3a = angles.row;
                y3a = angles.column;
                x3i = hotspot_location.row;
                y3i = hotspot_location.column;
                break;
            default:
                break;
            }
            point_index = point_index < 3 ? point_index+1 : point_index;
        }

        if ((point_index > 2) && (released == 1)) {break;}

        if (!Detect_Hotspot_Average(frame, &hotspot_location)) {
            hotspot_location.row = 0;
            hotspot_location.column = 0;
        }
    }

    float x1amx2a = x1a-x2a;
    float x3amx2a = x3a-x2a;

    float x1imx2i = x1i-x2i;
    float x2imx3i = x2i-x3i;

    float y1amy2a = y1a-y2a;
    float y3amy2a = y3a-y2a;

    float y2imy1i = y2i-y1i;
    float y3imy2i = y3i-y2i;

    float det = (x1imx2i * y3imy2i) - (x2imx3i * y2imy1i);

    tdata->a = (x1amx2a * y3imy2i + x3amx2a * y2imy1i) / det;
    tdata->b = (x1amx2a * x2imx3i + x3amx2a * x1imx2i) / det;
    tdata->c = (y1amy2a * y3imy2i + y3amy2a * y2imy1i) / det;
    tdata->d = (y1amy2a * x2imx3i + y3amy2a * x1imx2i) / det;
    tdata->x2a = x2a;
    tdata->y2a = y2a;
    tdata->x2i = x2i;
    tdata->y2i = y2i;
    uint8_t torque_on[] = {0xFA, 0xFF, 0xFF, 0xFF};
    i2c_write_timeout_us(ESP_32_I2C, ESP_32_ADDRESS, torque_on, 4, false, 1000);
}

void Setup_Capture_GPIO(void) {
    gpio_init(CALIBRATE_PIN);
    gpio_set_dir(CALIBRATE_PIN, GPIO_IN);
    gpio_pull_up(CALIBRATE_PIN);
}