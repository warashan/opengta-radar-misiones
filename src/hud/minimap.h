/* Optional OpenGTA addition, not part of the original HUD. */
#pragma once
#include "../map.h"
#include "../surface.h"

typedef struct {
    int32_t x, y;
    bool secondary;
    int32_t z;
} MinimapGoal;

/* North-up map, centred on the selected target (world 16.16).
   Heading 0 points down (+y), 256 right (+x). */
void minimap_draw(Surface *s, const Map *map, int32_t x, int32_t y, int angle,
                  const MinimapGoal *goals, size_t count);

/* Routes are optional and reset on entering a mission. */
void minimap_route_reset(bool enabled);
void minimap_route_position(int32_t z);

void minimap_route_driving(bool driving);
