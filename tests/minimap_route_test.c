#include "hud/minimap_route.h"
#include "hud/minimap.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Map map;
static RadarPath p;
static uint32_t road_data[MAP_Z][MAP_H][MAP_W];
static uint32_t screen[640*480];
uint32_t map_get_type_map(const Map *m,int x,int y,int z){
 (void)m; return (unsigned)x<MAP_W&&(unsigned)y<MAP_H&&(unsigned)z<MAP_Z?road_data[z][y][x]:0;
}
int path_is_up_ramp(uint32_t t,int dir){return ((t>>8)&63)==40 && dir==8;}
int path_is_down_ramp(uint32_t t,int dir){return ((t>>8)&63)==40 && dir==4;}
static void set(int x,int y,int z,uint32_t bits){road_data[z][y][x]=0x20|bits;}
int main(void){
 const RadarTile a={20,20,4}, b={24,20,4};
 for(int x=20;x<=24;x++)set(x,20,4,12);
 assert(radar_find_route(&map,a,b,&p)&&p.length==5);
 assert(p.tile[2].x==22&&p.tile[2].y==20);
 for(int x=20;x<=24;x++)set(x,20,4,8);
 assert(!radar_find_route(&map,b,a,&p)&&!p.length);
 road_data[4][20][22]=0x50;
 set(21,20,4,9);set(21,19,4,10);set(22,19,4,8);set(23,19,4,10);set(23,20,4,8);
 assert(radar_find_route(&map,a,b,&p)&&p.length==7);
 assert(p.tile[2].x==21&&p.tile[2].y==19);
 for(int i=0;i<p.length;i++)assert((road_data[p.tile[i].z][p.tile[i].y][p.tile[i].x]&0x70)==0x20);
 RadarTile snap;
 assert(radar_snap_road(&map,20<<22,21<<22,4<<22,&snap)&&snap.x==20&&snap.y==20);
 assert(!radar_snap_road(&map,20<<22,21<<22,3<<22,&snap));
 Surface s={screen,640,480,640}; MinimapGoal g={24<<22,20<<22,false,4<<22};
 minimap_route_reset(true);minimap_route_position(4<<22);
 minimap_draw(&s,&map,20<<22,20<<22,256,&g,1);
 int blue=0;for(int i=0;i<640*480;i++)if(screen[i]==surface_rgb(57,191,255))blue++;
 assert(blue>1);
 minimap_draw(&s,&map,20<<22,20<<22,256,NULL,0);
 for(int i=0;i<640*480;i++)assert(screen[i]!=surface_rgb(57,191,255));
 /* A bridge crossing on a different level is not a road connection. */
 memset(road_data,0,sizeof road_data);
 for(int x=30;x<=34;x++)set(x,34,4,12);
 for(int y=33;y<=36;y++)set(32,y,3,3);
 assert(!radar_find_route(&map,(RadarTile){30,34,4},(RadarTile){32,36,3},&p));
 /* The same layer change becomes possible with an oriented ramp. */
 set(31,34,4,8|(40<<8));set(32,34,3,10);
 assert(radar_find_route(&map,(RadarTile){30,34,4},(RadarTile){32,36,3},&p));
 /* Four shortest alternatives on this grid; the selected one uses one turn. */
 for(int x=70;x<=76;x++)for(int y=70;y<=76;y++)set(x,y,4,15);
 assert(radar_find_route(&map,(RadarTile){70,70,4},(RadarTile){76,76,4},&p)&&p.length==13);
 int turns=0;
 for(int i=2;i<p.length;i++)if(p.tile[i].x-p.tile[i-1].x!=p.tile[i-1].x-p.tile[i-2].x)turns++;
 assert(turns==1);
 /* A pavement shortcut is valid on foot, but cannot replace a long drive. */
 memset(road_data,0,sizeof road_data);
 for(int x=10;x<=25;x++)road_data[3][10][x]=0x30;
 for(int x=10;x<=25;x++)set(x,15,3,12);
 for(int y=10;y<=15;y++){set(10,y,3,3);set(25,y,3,3);}
 assert(radar_find_practical_route(&map,(RadarTile){10,10,3},(RadarTile){25,10,3},false,&p)&&p.length==16);
 assert(radar_find_practical_route(&map,(RadarTile){10,10,3},(RadarTile){25,10,3},true,&p)&&p.length==26);
 road_data[3][10][17]=0x10; /* Water forces a detour even on foot. */
 assert(radar_find_practical_route(&map,(RadarTile){10,10,3},(RadarTile){25,10,3},false,&p)&&p.length==26);
 assert(radar_route_anchor(&map,10<<22,10<<22,2<<22,&snap)&&snap.z==3);
 road_data[2][10][10]=0x50;
 assert(!radar_find_practical_route(&map,(RadarTile){10,10,3},(RadarTile){25,10,3},false,&p));
 /* Near an objective a short paved approach beats a longer drive
    even when the old scoring favored the all-road detour. */
 memset(road_data,0,sizeof road_data);
 for(int x=20;x<=25;x++){
   road_data[3][20][x]=0x30;
   set(x,21,3,15);
 }
 set(20,20,3,15); set(25,20,3,15);
 assert(radar_find_practical_route(&map,(RadarTile){20,20,3},(RadarTile){25,20,3},true,&p));
 assert(p.length==6);
 for(int i=0;i<p.length;i++)assert(p.tile[i].y==20);
 road_data[3][20][22]=0x10;
 assert(radar_find_practical_route(&map,(RadarTile){20,20,3},(RadarTile){25,20,3},true,&p)&&p.length==8);
 puts("PASS: sentido vial, desvio por edificacion, cruces a distinto nivel, rampa, prioridad de giros, dibujo y retiro.");
}
