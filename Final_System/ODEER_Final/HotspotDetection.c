#include "HotspotDetection.h"

// void Detect_Hotspot(Frame *frame, Coordinate *hotspot_location) {
//     uint16_t hotspot = 0;
//     uint8_t found_hotspot = 0;

//     for (int i = 0; i < 62; i++) {
//         for (int j = 0; j < 80; j++) {
//             uint16_t temp = (*frame)[i][j];

//             //identify hotspot                 
//             if (temp > TARGET_K) {
//                 if (temp > hotspot){
//                     hotspot = temp;
//                     hotspot_location->row = j;
//                     hotspot_location->column = i;
//                     found_hotspot = 1;
//                 } 
//             }
//         }        
//     }

//     if (found_hotspot == 0) {
//         hotspot_location->row = 31;
//         hotspot_location->column = 39;
//     }
// }

void Detect_Hotspot_Average(uint16_t frame[], Coordinate *hotspot_location) {
    //Weighted average of the points in the frame. Works by finding all the points hotter than TARGET_K,
    //and multiplying their position by how hot they are. It sums all these values up, and in the end
    //divides them by the total amount of heat, if there was something hot detected. If nothing was detected,
    //the coordinates are not chaged. 

    uint16_t frame_val = 0;
    uint16_t weight = 0;
    uint32_t total_weight = 0;
    uint32_t xbar = 0;
    uint32_t ybar = 0;

    for (int i = 0; i < 62; i++) { //Loop through all image rows
        for (int j = 0; j < 80; j++) { //Loop through all image columns.
            frame_val = frame[i*80 + j];
            weight = frame_val > TARGET_K ? frame_val - TARGET_K : 0; //Find how much hotter a point is than TARGET_K
            total_weight += weight;       //Sum all the heat (this is the weights in the weighted average)
            xbar += (i+1)*weight;         //Sum the weighted row values
            ybar += (j+1)*weight;         //Sum the weigthed column values
        }
    }

    if (xbar > 0) {  //If a hot spot was found, set the coordinates to the weighted average.
        hotspot_location->row = xbar/total_weight;
        hotspot_location->column = ybar/total_weight;
    } else {
        // hotspot_location->row = 0;
        // hotspot_location->column = 0;
    }
}
