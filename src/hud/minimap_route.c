#include "minimap_route.h"
#include "../game/path.h"
#include <stdlib.h>
#include <string.h>

enum { STATES = MAP_W*MAP_H*MAP_Z*4, LIMIT = 55000 };
/* For the HUD, distance dominates the combined lane/surface/turn preference
   of any simple path. Keep the original strict lane graph for its callers. */
#define DISTANCE_UNIT ((uint64_t)STATES * 80u + 1u)
static uint64_t costs[STATES], step_cost;
static int parent[STATES], where[STATES], heap[STATES+1], top;
static RadarTile dest, origin;
static const int dx[4]={0,0,-1,1},dy[4]={-1,1,0,0};
static bool inside(RadarTile p){return (unsigned)p.x<MAP_W&&(unsigned)p.y<MAP_H&&(unsigned)p.z<MAP_Z;}
static int id(RadarTile p,int d){return ((p.z*MAP_H+p.y)*MAP_W+p.x)*4+d;}
static RadarTile tile(int s){s/=4;return (RadarTile){s%MAP_W,s/MAP_W%MAP_H,s/(MAP_W*MAP_H)};}
static uint32_t bits(const Map *m,RadarTile p){return inside(p)?map_get_type_map(m,p.x,p.y,p.z):0;}
static bool road(uint32_t t){return (t&0x70)==0x20 && (t&15)!=0;}
static int dist(RadarTile a,RadarTile b){return abs(a.x-b.x)+abs(a.y-b.y);}
static bool public_surface(const Map *m,RadarTile p) {
    unsigned kind=(bits(m,p)>>4)&7;
    if(kind<2||kind>4)return false;
    RadarTile above={p.x,p.y,p.z-1};
    return ((bits(m,above)>>4)&7)!=5;
}
static bool endpoint(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out) {
    RadarTile p={x>>22,y>>22,z>>22};
    if(!inside(p))return false;
    if(public_surface(m,p)){*out=p;return true;}
    /* Some dynamic markers sit just above a surface. Do not snap down
       through walls or a second occupied level. */
    RadarTile below={p.x,p.y,p.z+1};
    if(!(bits(m,p)&0x70)&&public_surface(m,below)){*out=below;return true;}
    return radar_snap_road(m,x,y,z,out);
}
bool radar_snap_road(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out){
    if(!m||!out||x<0||y<0||z<0)return false;
    RadarTile b={x>>22,y>>22,z>>22};
    if(!inside(b))return false;
    int best=99;
    /* Stay on the current floor. Roads at different elevations may cross here. */
    for(int i=-6;i<=6;i++)for(int j=-6;j<=6;j++){
        int d=abs(i)+abs(j);
        RadarTile p={b.x+i,b.y+j,b.z};
        if(d<=6&&d<best&&road(bits(m,p))){*out=p;best=d;}
    }
    return best!=99;
}
/* Scripted garage doors can name the wall's top edge one layer above
   the actual driveway. Only use the floor below for a blocked objective,
   never for the player's current location or a reachable bridge marker. */
bool radar_route_goal(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out)
{
    if(radar_route_anchor(m,x,y,z,out))return true;
    RadarTile p={x>>22,y>>22,z>>22};
    if(!m||!out||!inside(p)||((bits(m,p)&0x70)!=0x50)||p.z+1>=MAP_Z)return false;
    return radar_snap_road(m,x,y,z+0x400000,out);
}

static uint64_t key(int s){return costs[s]+step_cost*dist(tile(s),dest);}
static bool earlier(int a,int b){uint64_t k=key(a),l=key(b);return k<l || (k==l && costs[a]>costs[b]);}
static void put(int s){
    int p=where[s];
    if(!p)p=++top;
    while(p>1&&earlier(s,heap[p/2])){heap[p]=heap[p/2];where[heap[p]]=p;p/=2;}
    heap[p]=s;where[s]=p;
}
static int pop(void){
    int res=heap[1],s=heap[top--],p=1;where[res]=0;
    if(top){while(p*2<=top){int c=p*2;if(c<top&&earlier(heap[c+1],heap[c]))c++;
      if(!earlier(heap[c],s))break;
      heap[p]=heap[c];where[heap[p]]=p;p=c;
    }heap[p]=s;where[s]=p;}
    return res;
}
/* Mode 0: strict lanes (regression tests), 1: pedestrian, 2: driving, 3: driving with paved connectors. */
static bool find_route(const Map *m,RadarTile from,RadarTile goal,RadarPath *out,int mode){
    if(!out)return false;
    out->length=0;
    if(!m || (mode ? (!public_surface(m,from)||!public_surface(m,goal)) :
                    (!road(bits(m,from))||!road(bits(m,goal)))))return false;
    dest=goal;origin=from;top=0;step_cost=mode ? DISTANCE_UNIT : 10;
    memset(costs,0,sizeof costs);memset(where,0,sizeof where);
    for(int k=0;k<4;k++){int s=id(from,k);costs[s]=1;parent[s]=-1;put(s);}
    int end=-1;
    for(int step=0;top&&step<LIMIT;step++){
        int s=pop();RadarTile p=tile(s);int old=s&3;
        if(p.z==dest.z&&dist(p,dest)==0){end=s;break;}
        uint32_t t=bits(m,p);
        for(int k=0;k<4;k++){
            if(!mode&&!(t&(1u<<k)))continue;
            RadarTile n={p.x+dx[k],p.y+dy[k],p.z};
            if(!inside(n))continue;
            /* Use the same ramp directions as the original traffic pathfinder. */
            RadarTile lower={n.x,n.y,n.z+1};
            if(p.z>0&&path_is_up_ramp(t,1<<k))n.z--;
            else if(p.z<4&&path_is_down_ramp(bits(m,lower),1<<k))n.z++;
            uint32_t nt=bits(m,n), dirs=nt&15;
            if(!mode && (!road(nt)||dirs==(1u<<(k^1))))continue;
            if(mode && !public_surface(m,n)) continue;
            int surcharge=0;
            if(mode==1){
                /* On foot, the sidewalks and parks are valid shortcuts. */
                surcharge=(nt&0x70)==0x20 ? 3 : (nt&0x70)==0x40 ? 2 : 0;
            } else if(mode>=2) {
                bool street=(nt&0x70)==0x20;
                if(!street){
                    bool access=(n.z==origin.z&&dist(n,origin)<=5) ||
                                (n.z==dest.z&&dist(n,dest)<=5);
                    if(!access&&(mode==2||(nt&0x70)!=0x30))continue;
                    surcharge=access?24:52;
                }else if((t&0x70)==0x20) {
                    /* The low bits describe traffic lanes, not walls.
                       Favor their direction without taking a citywide detour. */
                    unsigned src=t&15;
                    if((src&&!(src&(1u<<k)))||dirs==(1u<<(k^1)))
                        surcharge=dirs==(1u<<(k^1))?14:6;
                }
            }
            int turn=k==old?0:k==(old^1)?18:6;
            if(mode==1)turn/=3;
            int ns=id(n,k);
            uint64_t g=costs[s]+step_cost+surcharge+turn;
            if(!costs[ns]||g<costs[ns]){costs[ns]=g;parent[ns]=s;put(ns);}
        }
    }
    if(end<0)return false;
    int n=0;
    for(int s=end;s>=0;s=parent[s]){
        if(n>=RADAR_PATH_MAX){out->length=0;return false;}
        out->tile[n++]=tile(s);
    }
    for(int i=0;i<n/2;i++){RadarTile a=out->tile[i];out->tile[i]=out->tile[n-i-1];out->tile[n-i-1]=a;}
    out->length=n;return true;
}


bool radar_find_route(const Map *m,RadarTile from,RadarTile goal,RadarPath *out){
    return find_route(m,from,goal,out,0);
}

bool radar_route_anchor(const Map *m,int32_t x,int32_t y,int32_t z,RadarTile *out){
    return m&&out&&endpoint(m,x,y,z,out);
}

bool radar_find_practical_route(const Map *m,RadarTile from,RadarTile goal,bool driving,RadarPath *out){
    return find_route(m,from,goal,out,driving?2:1) ||
           (driving && find_route(m,from,goal,out,3));
}
