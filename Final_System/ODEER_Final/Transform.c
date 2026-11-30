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

void GetTransform(Transform_Data *tdata) {
    //Stop other core

    //get first point
    float x1a = 0;
    float y1a = 0;
    float x1i = 0;
    float y1i = 0;

    //get second point
    float x2a = 0;
    float y2a = 0;
    float x2i = 0;
    float y2i = 0;

    //get third point
    float x3a = 0;
    float y3a = 0;
    float x3i = 0;
    float y3i = 0;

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

    //enable other core.
}