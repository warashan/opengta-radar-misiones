/* Optional read-only driver navigation. Independent of the traffic AI's path slots. */
#pragma once
#include "../map.h"
enum { RADAR_PATH_MAX = 4096 };
typedef struct { int x,y,z; } RadarTile;
typedef struct { int length; RadarTile tile[RADAR_PATH_MAX]; } RadarPath;
bool radar_snap_road(const Map *m, int32_t x, int32_t y, int32_t z, RadarTile *out);
bool radar_find_route(const Map *m, RadarTile from,RadarTile goal,RadarPath *out);
bool radar_route_anchor(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out);
bool radar_route_goal(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out);
bool radar_find_practical_route(const Map *m,RadarTile from,RadarTile goal,bool driving,RadarPath *out);
