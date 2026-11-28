#ifndef HotspotDetection_h
#define HotspotDetection_h
#define TARGET_K 3050

#include <stdint.h> 

typedef struct {
    uint8_t row;     
    uint8_t column; 
} Coordinate;

//void Detect_Hotspot(uint16_t frame[], Coordinate *hotspot_location);
void Detect_Hotspot_Average(uint16_t *frame_ptr, Coordinate *hotspot_location);

#endif