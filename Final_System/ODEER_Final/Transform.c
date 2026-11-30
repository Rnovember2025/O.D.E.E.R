#include "Transform.h"

void Transform(Coordinate *hotspot_location) {
    uint16_t pos_x = 0;
    uint16_t pos_y = 0;    
    pos_x = start1 + (uint16_t)roundf(((589.0f - 435.0f) / 79.0f) * hotspot_location->column);
    pos_y = start2 + (uint16_t)roundf(((572.0f - 452.0f) / 61.0f) * hotspot_location->row);
    hotspot_location->column = pos_x;
    hotspot_location->row = pos_y;
}