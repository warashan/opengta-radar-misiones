/* Optional renderer-only HUD, with no input or saved-data changes. */
#include "minimap.h"
#include "minimap_route.h"
#include <math.h>
#include <stdlib.h>

static bool route_enabled;
static int32_t driver_z;
static RadarPath path;
static RadarTile last_from, last_to;
static bool attempted, is_driving, cached_driving;
static unsigned retry;
static bool same(RadarTile a,RadarTile b){return a.x==b.x && a.y==b.y && a.z==b.z;}
void minimap_route_reset(bool enabled){route_enabled=enabled;attempted=false;path.length=0;retry=0;}
void minimap_route_position(int32_t z){driver_z=z;}
void minimap_route_driving(bool driving){is_driving=driving;}

static int update_path(const Map *map,int32_t x,int32_t y,const MinimapGoal *goals,size_t n)
{
    if(!route_enabled || !goals || !n){path.length=0;attempted=false;return -1;}
    RadarTile a,b;
    if(!radar_route_anchor(map,x,y,driver_z,&a) ||
       !radar_route_goal(map,goals[0].x,goals[0].y,goals[0].z,&b)){path.length=0;attempted=false;return -1;}
    if(attempted && cached_driving==is_driving && same(last_to,b)){
        for(int i=0;i<path.length;i++)if(same(path.tile[i],a))return i;
        if(same(last_from,a)&&++retry<35)return -1;
    }
    last_from=a;last_to=b;cached_driving=is_driving;attempted=true;retry=0;
    return radar_find_practical_route(map,a,b,is_driving,&path)?0:-1;
}
static void route_line(Surface *s,int start,int cx,int cy,int r,int scale,double wx,double wy,double zoom)
{
    if(start<0)return;
    const int rr=(r-5*scale)*(r-5*scale);
    for(int j=start+1;j<path.length;j++){
        RadarTile a=path.tile[j-1],b=path.tile[j];
        double ax=(a.x+.5-wx)*zoom,ay=(a.y+.5-wy)*zoom;
        double bx=(b.x+.5-wx)*zoom,by=(b.y+.5-wy)*zoom;
        if((ax < -r && bx < -r)||(ax > r && bx > r)||(ay < -r && by < -r)||(ay > r && by > r))continue;
        int steps=(int)ceil(zoom);
        for(int k=0;k<=steps;k++){
            int px=(int)lround(ax+(bx-ax)*k/steps),py=(int)lround(ay+(by-ay)*k/steps);
            for(int yy=-scale;yy<=scale;yy++)for(int xx=-scale;xx<=scale;xx++){
                int u=px+xx,v=py+yy;
                if(u*u+v*v<=rr)s->px[surface_offset(s,cx+u,cy+v)]=surface_rgb(57,191,255);
            }
        }
    }
}

static int tile_type(const Map *m, int x, int y)
{
    if (x < 0 || x >= MAP_W || y < 0 || y >= MAP_H) return 0;
    int first = 0;
    for (int z = 0; z < MAP_Z; ++z) {
        int type = (m->type_cache[z][y][x] >> 4) & 7;
        if (type == 2) return 2; /* bridge traffic above water */
        if (!first && type) first = type;
    }
    return first;
}

static double edge(double ax, double ay, double bx, double by, double x, double y)
{
    return (x - ax) * (by - ay) - (y - ay) * (bx - ax);
}

static void marker(Surface *s, int x, int y, int scale, double ux, double uy,
                   bool at_rim, bool secondary)
{
    int r = 6 * scale;
    uint32_t hue = secondary ? surface_rgb(255,116,113) : surface_rgb(255,207,99);
    uint32_t ink = surface_rgb(35,25,19);
    for (int j = -r; j <= r; ++j) for(int i = -r; i <= r; ++i) {
        double rx = (i*uy-j*ux)/scale, ry = (i*ux+j*uy)/scale;
        if (at_rim) {
            /* Arrowhead pointing toward an objective outside the radar. */
            if (ry > 5 || ry < -5 || fabs(rx) > (5-ry)*0.58) continue;
            bool border = ry < -3.7 || fabs(rx) > (5-ry)*0.58-1.2;
            s->px[surface_offset(s,x+i,y+j)] = border ? ink : hue;
        } else {
            int d = abs(i) + abs(j);
            if (d <= r) s->px[surface_offset(s,x+i,y+j)] = d > r-scale*2 ? ink : hue;
        }
    }
}

void minimap_draw(Surface *s, const Map *map, int32_t x, int32_t y, int angle,
                  const MinimapGoal *goals, size_t count)
{
    if (!s || !s->px || !map || s->w < 200 || s->h < 160 || s->stride < s->w ||
        x < 0 || y < 0 || (x >> 22) >= MAP_W || (y >> 22) >= MAP_H) return;
    int scale = s->h / 480;
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;
    const int side = 118 * scale, r = side / 2, margin = 15 * scale;
    const int cx = s->w - r - margin, cy = s->h - r - margin;
    if (cx - r < 0 || cy - r < 0) return;

    enum { SPAN = 34 };
    uint32_t palette[] = {
        surface_rgb(18, 23, 29), surface_rgb(32, 101, 136), surface_rgb(205, 217, 218),
        surface_rgb(104, 114, 124), surface_rgb(47, 91, 65), surface_rgb(51, 59, 68),
        surface_rgb(38, 47, 53), surface_rgb(38, 47, 53)
    };
    const uint32_t rim = surface_rgb(17, 28, 33), rimlight = surface_rgb(150, 181, 174);
    const double wx = (double)x / 4194304.0, wy = (double)y / 4194304.0;
    for (int j = -r; j <= r; ++j) {
        int ty = (int)floor(wy + (double)j * SPAN / side);
        for (int i = -r; i <= r; ++i) {
            int d = i*i + j*j;
            if (d > r*r) continue;
            uint32_t c = rim;
            if (d <= (r - 4*scale)*(r - 4*scale)) {
                int tx = (int)floor(wx + (double)i * SPAN / side);
                c = palette[tile_type(map, tx, ty)];
            } else if (d < (r - scale)*(r - scale) && d >= (r - 2*scale)*(r - 2*scale)) {
                c = rimlight;
            }
            s->px[surface_offset(s, cx+i, cy+j)] = c;
        }
    }
    route_line(s,update_path(map,x,y,goals,count),cx,cy,r,scale,wx,wy,(double)side/SPAN);
    for (size_t k=0; goals && k<count && k<2; ++k) {
        const MinimapGoal *g = &goals[k];
        if (g->x<0 || g->y<0 || (g->x>>22)>=MAP_W || (g->y>>22)>=MAP_H) continue;
        const double dx=((double)g->x-x) * side / (4194304.0*SPAN);
        const double dy=((double)g->y-y) * side / (4194304.0*SPAN);
        const double d=hypot(dx,dy), edge_r=r-9*scale;
        if (d < 4*scale) { /* destination overlaps the player: show a ring around it */
            const uint32_t c=g->secondary?surface_rgb(255,116,113):surface_rgb(255,207,99);
            for (int j=-12*scale;j<=12*scale;++j) for(int i=-12*scale;i<=12*scale;++i)
                if (i*i+j*j>=100*scale*scale && i*i+j*j<=144*scale*scale)
                    s->px[surface_offset(s,cx+i,cy+j)]=c;
            continue;
        }
        const double f=d>edge_r?edge_r/d:1.0;
        marker(s,cx+(int)lround(dx*f),cy+(int)lround(dy*f),scale,dx/d,dy/d,d>edge_r,g->secondary);
    }
    const double a = (angle & 1023) * (6.283185307179586 / 1024.0);
    const double ux = sin(a), uy = cos(a);
    const uint32_t ink = surface_rgb(10, 32, 28), tip = surface_rgb(103, 255, 165);
    for (int j = -9*scale; j <= 9*scale; ++j) {
        for (int i = -9*scale; i <= 9*scale; ++i) {
            double f = (i*ux + j*uy) / scale, sidep = (i*uy - j*ux) / scale;
            int d = i*i + j*j;
            if (d <= 81*scale*scale) s->px[surface_offset(s, cx+i, cy+j)] = ink;
            const double v0 = edge(0,7,-4,-4,sidep,f);
            const double v1 = edge(-4,-4,4,-4,sidep,f);
            const double v2 = edge(4,-4,0,7,sidep,f);
            if ((v0 <= 0 && v1 <= 0 && v2 <= 0) || (v0 >= 0 && v1 >= 0 && v2 >= 0))
                s->px[surface_offset(s, cx+i, cy+j)] = tip;
        }
    }
}
