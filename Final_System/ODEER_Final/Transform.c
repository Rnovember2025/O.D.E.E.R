#include "Transform.h"
#include <math.h>

void Transform(Coordinate *hotspot_location) {
    int pos_x = 0;
    int pos_y = 0;
    pos_x = 435 + round(((589-435)/80)*(hotspot_location->row));
    pos_y = 452 + round(((572-452)/62)*(hotspot_location->column));
    hotspot_location->row = pos_x;
    hotspot_location->column = pos_y;
}