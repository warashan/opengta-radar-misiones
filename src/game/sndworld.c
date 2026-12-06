/* The snapshot of the world the sound module reads each game frame (SndWorld, src/audio/audio.h): what
   Snd_GatherLoops 0x402690 and Music_UpdateRadio 0x40cde0 query through Cars_GetCount / Car_Get,
   Player_GetControlledKind / Id, Player_GetViewKind / Id, Crane_Get and the helicopter globals. */
#include "sndworld.h"
#include "../audio/audio.h"
#include "car.h"
#include "game.h"
#include "obj.h"
#include "heli.h"
#include "player.h"
#include "ped.h"
#include "train.h"
#include "trigger.h"

static SndCar cars[CAR_MAX];
static SndTrain trains[TRAIN_MAX];
static SndWorld world;

/* Positional effects must use the local player's view target, not the
   sound module's fallback origin (0,0,0). Coordinates stay in 16.16. */
static void snd_world_listener(void *user, int32_t *x, int32_t *y, int32_t *z)
{
    (void)user;
    const int n = g_player_local;
    if (!g_game.map || n < 0 || n >= PLAYER_MAX) return;
    const Player *p = &g_players[n];
    if (p->view_kind == CAM_TARGET_CAR && (p->view_id < 0 || p->view_id >= CAR_MAX)) return;
    if (p->view_kind == CAM_TARGET_PED && (p->view_id < 0 || p->view_id >= PED_MAX)) return;
    CameraTarget t = player_view_target(n);
    *x = t.x; *y = t.y; *z = t.z;
}

void snd_world_init(void)
{
    Snd_SetHost(&(SndHost){ .listener = snd_world_listener });
}

void snd_world_update(void)
{
    for (int i = 0; i < CAR_MAX; i++) car_fill_snd(i, &cars[i]);
    const Player *p = &g_players[g_player_local];
    world.ncars = CAR_MAX;
    world.cars = cars;
    world.player_kind = p->ctl_kind, world.player_id = p->ctl_id;
    world.view_kind = p->view_kind, world.view_id = p->view_id;
    /* Train_GetCount 0x46e7c0 / Train_Get: as in the original, records a level never created (San Andreas)
       keep an earlier level's speed, which can play a phantom train */
    world.ntrains = train_get_count();
    for (int i = 0; i < world.ntrains && i < TRAIN_MAX; i++) train_fill_snd(i, &trains[i]);
    world.trains = trains;
    for (int i = 0; i < 4; i++) {
        const Crane *c = crane_get(i);
        const Obj *o = c->obj >= 0 && c->obj < OBJ_MAX ? &g_objs[c->obj] : NULL;   /* its object's sprite */
        world.cranes[i] = (SndCrane){ c->state, o ? o->spr.x : 0, o ? o->spr.y : 0 };
    }
    world.heli_state = g_heli.state;   /* 0x501be0, position 0x501bfc / 0x501c00: its sprite */
    world.heli_x = g_heli.spr.x, world.heli_y = g_heli.spr.y;
    world.leader = false;   /* TODO(0x44ef10): Ped_GetGroupLeaderPos */
    Snd_SetWorld(&world);
}
