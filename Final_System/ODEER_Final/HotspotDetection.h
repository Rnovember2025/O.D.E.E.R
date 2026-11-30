#ifndef HotspotDetection_h
#define HotspotDetection_h
#define TARGET_K 3050

#include <stdint.h> 
#include <stdio.h>

typedef struct {
    uint16_t row;     
    uint16_t column; 
} Coordinate;

//void Detect_Hotspot(uint16_t frame[], Coordinate *hotspot_location);
uint8_t Detect_Hotspot_Average(uint16_t *frame_ptr, Coordinate *hotspot_location);

#endif