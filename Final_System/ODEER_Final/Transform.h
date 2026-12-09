#ifndef Transform_h
#define Transform_h

#include <math.h>
#include "HotspotDetection.h"
#include <stdint.h>
#include "MI48xx.h"
#include "pico/multicore.h"
#include "hardware/sync.h"
#include "I2C_To_ESP32.h"
#include "ImportantDefines.h"
#include "stdio.h"

#define start1 200  //Used for shifting the servo angles to a different range.
#define start2 300  //Right now the transform operates from servo angle 0.

#define CALIBRATE_PIN 15

typedef struct {
    float a;
    float b;
    float c;
    float d;
    float x2a;
    float y2a;
    float x2i;
    float y2i;
} Transform_Data;

void Transform(Coordinate *hotspot_location);
void Transform_Linear_Algebra(Coordinate *hotspot_location, Transform_Data *tdata);
void Get_Transform(Transform_Data *tdata);
void Setup_Capture_GPIO(void);
float Servo_Angle_To_Real_Angle(float angle);
float Real_Angle_To_Servo_Angle(float angle);


#endif