#include "hud/minimap.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    enum { W=640, H=480, STRIDE=644, CX=566, CY=406 };
    const uint32_t untouched=0xfefefefe, tip=surface_rgb(103,255,165);
    uint32_t *pixels=malloc((size_t)STRIDE*H*sizeof *pixels);
    Map *map=calloc(1,sizeof *map);
    assert(pixels && map);
    Surface s={pixels,W,H,STRIDE};
    for (int z=0;z<(int)STRIDE*H;z++) pixels[z]=untouched;
    for (int y=0;y<256;y++) for(int x=0;x<256;x++)
        map->type_cache[4][y][x]=(x<130?2:1)<<4;
    minimap_draw(&s,map,128<<22,128<<22,256,NULL,0);
    assert(pixels[CY*STRIDE+CX+6]==tip);
    assert(pixels[CY*STRIDE+CX-6]!=tip);
    assert(pixels[CY*STRIDE+CX-20]==surface_rgb(205,217,218));
    assert(pixels[CY*STRIDE+CX+20]==surface_rgb(32,101,136));
    assert(pixels[(CY-58)*STRIDE+CX-58]==untouched);
    minimap_draw(&s,map,140<<22,128<<22,512,NULL,0);
    assert(pixels[(CY-6)*STRIDE+CX]==tip);
    assert(pixels[(CY+6)*STRIDE+CX]!=tip);
    assert(pixels[CY*STRIDE+CX-20]==surface_rgb(32,101,136));
    minimap_draw(&s,map,0,0,0,NULL,0);
    assert(pixels[CY*STRIDE+CX-20]==surface_rgb(18,23,29));
    assert(pixels[(CY+6)*STRIDE+CX]==tip);
    uint32_t before=pixels[CY*STRIDE+CX];
    minimap_draw(&s,map,-1,0,0,NULL,0);
    assert(pixels[CY*STRIDE+CX]==before);
    for(int j=0;j<H;j++) for(int i=W;i<STRIDE;i++) assert(pixels[j*STRIDE+i]==untouched);
    const uint32_t gold=surface_rgb(255,207,99), red=surface_rgb(255,116,113);
    MinimapGoal goals[]={{132<<22,128<<22,false,0},{128<<22,70<<22,true,0}};
    minimap_draw(&s,map,128<<22,128<<22,256,goals,2);
    assert(pixels[CY*STRIDE+CX+14]==gold);
    assert(pixels[(CY-50)*STRIDE+CX]==red);
    goals[0].x=136<<22;
    minimap_draw(&s,map,128<<22,128<<22,256,goals,1);
    assert(pixels[CY*STRIDE+CX+28]==gold);
    assert(pixels[CY*STRIDE+CX+14]!=gold);
    assert(pixels[(CY-50)*STRIDE+CX]!=red);
    goals[0].x=128<<22;
    minimap_draw(&s,map,128<<22,128<<22,256,goals,1);
    assert(pixels[(CY-11)*STRIDE+CX]==gold);
    assert(pixels[CY*STRIDE+CX]==tip);
    goals[0].x=-1;
    minimap_draw(&s,map,128<<22,128<<22,256,goals,1);
    assert(pixels[(CY-11)*STRIDE+CX]!=gold);
    free(map);free(pixels);
    puts("PASS: rumbo, desplazamiento, calles y agua, limites, marca de destino, fuera de radar, cambio de destino y retiro.");
}
