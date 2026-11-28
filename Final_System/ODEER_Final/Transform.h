#ifndef Transform_h
#define Transform_h

#include <math.h>
#include "HotspotDetection.h"
#include <stdint.h>

#define start1 0  //Used for shifting the servo angles to a different range.
#define start2 0  //Right now the transform operates from servo angle 0.

void Transform(Coordinate *hotspot_location);

#endif