#ifndef HotspotDetection_h
#define HotspotDetection_h
#define TARGET_K 3050

#include "Thermal_Camera_Main.h"

typedef struct {
    uint16_t row;     
    uint16_t column; 
} Coordinate;

void Detect_Hotspot(Frame *frame, Coordinate *hotspot_location);

#endif