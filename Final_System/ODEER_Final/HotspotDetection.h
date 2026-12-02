#ifndef HotspotDetection_h
#define HotspotDetection_h
#define TARGET_K 3000

#include <stdint.h>
#include "ImportantDefines.h"

typedef struct {
    uint16_t row;     
    uint16_t column; 
} Coordinate;

uint8_t Detect_Hotspot_Average(uint16_t frame[], Coordinate *hotspot_location);

#endif