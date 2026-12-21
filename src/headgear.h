enum { HERO_PAL = 0x189EA0, HEAD_ITEM = HERO_PAL + 0x12C0, HERO_ITEM = HERO_PAL + 0x2290 };
enum { MATCH_HELMET, HIDE_HELMET, SHOW_COMMANDO, SHOW_BIKER };
enum { FACE, SHELL, CAP, BIKER, OXYGEN, PIECE_COUNT };
static const char *const headgear_names[] = {"Match body", "Off", "Commando", "Biker"};
static const char *const mask_names[] = {"Automatic", "Always on", "Off"};
static const char *const paths[] = {"assets/gear/face.glb","assets/gear/shell.glb",
    "assets/gear/commando.glb","assets/gear/biker.glb","assets/gear/oxygen.glb"};
static unsigned headgear, mask, generation;
static int ids[PIECE_COUNT], slots[PIECE_COUNT];
static uint32_t previous_head, tracked_hero;
static unsigned misses[PIECE_COUNT], rejected[PIECE_COUNT];
/* Bind-space origin of the helmet (joint 6) relative to the animated head
   (joint 8), in the game units expected by prop_attach. */
static const float helmet_offset[16]={
    1,0,0,0, 0,1,0,0, 0,0,1,0, -0.003206722f,0.0003046725f,-0.18012282f,1
};
static const char *draw_status="Stock equipment";


static void hide_native(uint32_t address) {
    if (address == previous_head) return;
    openrac_moby_visual visual = {address,-1,0};
    if (api->moby_visuals(plugin,address ? &visual : 0,address ? 1 : 0)==OPENRAC_HOOK_OK)
        previous_head=address;
}
static int valid_moby(uint32_t addr) {
    return addr >= 0x10000 && addr <= 0x02000000 - 0x100 && !(addr & 15);
}
static unsigned half(uint32_t addr) {
    return api->memory[addr] | ((unsigned)api->memory[addr+1]<<8);
}
static float float_at(uint32_t address) {
    union {uint32_t bits;float number;} value={.bits=word(address)};
    return value.number;
}
/* The live helmet and the independent prop share the axes used by the PAL
   renderer. The GLBs already carry their own class scales from extraction. */
static int helmet_pose(uint32_t object,unsigned cls,openrac_prop_pose *pose) {
    float factor=float_at(object+0x2c)/(cls==4831 ? 0.0208987407f : 0.1458333284f);
    if (!(factor>0 && factor<20)) return 0;
    for(unsigned col=0;col<3;col++) {
        float norm=0;
        for(unsigned row=0;row<3;row++) {
            float v=float_at(object+0xc0+16*col+4*row);
            norm+=v*v;
            pose->matrix[col*4+row]=factor*v;
        }
        if (!(norm>0.000001f && norm<100)) return 0;
        pose->matrix[12+col]=float_at(object+0x10+4*col);
    }
    pose->matrix[15]=1;
    return 1;
}
static void discard(unsigned i) {
    if(ids[i]) api->prop_remove(plugin,ids[i]-1);
    ids[i]=0;
}
static int world_piece(unsigned i,const openrac_prop_pose *pose) {
    if(ids[i] && slots[i]!=-2) discard(i);
    if(!ids[i]) {
        int id=api->prop_create(plugin,paths[i]);
        if(id<0) {draw_status="Mesh unavailable";return 0;}
        ids[i]=id+1;slots[i]=-2;
    }
    if(api->prop_pose(plugin,ids[i]-1,pose)!=OPENRAC_HOOK_OK ||
       api->prop_hide(plugin,ids[i]-1,0)!=OPENRAC_HOOK_OK) {
        discard(i);draw_status="Pose refused";return 0;
    }
    return 1;
}
static void piece(unsigned i, int slot) {
    if (ids[i] && slots[i] != slot) {
        api->prop_remove(plugin, ids[i]-1);
        ids[i] = 0;
    }
    if (slot < 0 || ids[i]) return;
    int id = api->prop_create(plugin, paths[i]);
    if (id < 0) return;
    openrac_prop_pose pose={.size=sizeof(pose),.rotation={0,0,0,1},.scale=1};
    if (api->prop_pose(plugin,id,&pose)!=OPENRAC_HOOK_OK) {
        api->prop_remove(plugin,id);
        return;
    }
    int gear = i >= CAP;
    if (api->prop_attach(plugin,id,slot,8,0,gear ? helmet_offset : 0) != OPENRAC_HOOK_OK) {
        api->prop_remove(plugin,id);
        return;
    }
    api->prop_hide(plugin,id,0);
    ids[i] = id+1;
    slots[i] = slot;
}
/* A scripted scene can draw its own Ratchet while the gameplay hero remains
   allocated. Prefer the visible scene actor, and never guess between doubles. */
enum { SCENE_LIST_MAX=2048 };
static openrac_moby scene_list[SCENE_LIST_MAX];
static int last_scene_slot=-1, was_scene;

static int scene_subject(int gameplay_slot, uint32_t *helmet) {
    int n=api->moby_list(scene_list,SCENE_LIST_MAX);
    if(n<=0 || n>SCENE_LIST_MAX) return gameplay_slot;
    int best=-1, best_score=0, ambiguous=0;
    for(int i=0;i<n;++i) {
        const openrac_moby *actor=&scene_list[i];
        if(actor->slot<0 || (actor->flags&(OPENRAC_MOBY_HIDDEN|OPENRAC_MOBY_DEAD))) continue;
        if(actor->oclass!=0 && !(actor->oclass>=6001 && actor->oclass<=6004)) continue;
        int score=(actor->flags&OPENRAC_MOBY_DRAWN ? 2 : 0)+(actor->flags&OPENRAC_MOBY_SCENE ? 1 : 0);
        if(score>best_score) {best=i;best_score=score;ambiguous=0;}
        else if(score && score==best_score) ambiguous=1;
    }
    if(best<0 || ambiguous || scene_list[best].slot==gameplay_slot) return gameplay_slot;
    const openrac_moby *ratchet=&scene_list[best];
    *helmet=0;
    int candidate=-1;
    for(int i=0;i<n;++i) {
        const openrac_moby *other=&scene_list[i];
        if(other->slot<0 || !(other->flags&OPENRAC_MOBY_SCENE) || (other->flags&OPENRAC_MOBY_DEAD) ||
           (other->oclass!=1290 && other->oclass!=4831)) continue;
        float dx=other->position[0]-ratchet->position[0],dy=other->position[1]-ratchet->position[1],
              dz=other->position[2]-ratchet->position[2];
        if(dx*dx+dy*dy+dz*dz>4.0f) continue;
        if(candidate>=0) return ratchet->slot;
        candidate=i;
    }
    if(candidate>=0) {
        const openrac_moby *item=&scene_list[candidate];
        uint32_t table=api->relocate_data(0x1B1B5Cu);
        if(table && table<=0x02000000u-4 && item->slot<0x20000) {
            uint32_t base=word(table), offset=(unsigned)item->slot*0x100u;
            if(valid_moby(base) && offset<=0x02000000u-0x100u-base) {
                uint32_t addr=base+offset;
                if(half(addr+0xAA)==(unsigned)item->oclass && api->moby_slot_of(addr)==item->slot)
                    *helmet=addr;
            }
        }
    }
    return ratchet->slot;
}
static void head_visual(const openrac_play_status *status, unsigned body) {
    if (generation != status->loads) {
        for (unsigned i=0;i<PIECE_COUNT;++i) ids[i]=0;
        previous_head=0;
        tracked_hero=0;
        generation=status->loads;
    }
    uint32_t hero=word(HERO_ITEM), object=word(HEAD_ITEM);
    if(hero!=tracked_hero) {
        for(unsigned i=0;i<PIECE_COUNT;i++) { discard(i); misses[i]=rejected[i]=0; }
        tracked_hero=hero;
    }
    int slot=-1;
    if (body<=4 && api->memory[PLAYABLE_CHARACTER]==0 && valid_moby(hero) &&
        (status->phase==OPENRAC_PLAY_PLAYING || status->phase==OPENRAC_PLAY_SCENE || status->phase==OPENRAC_PLAY_MENU))
        slot=api->moby_slot_of(hero);
    int scene=status->phase==OPENRAC_PLAY_SCENE;
    int main_slot=slot;
    if(scene && body<=4) slot=scene_subject(main_slot,&object);
    if(scene!=was_scene || (scene && slot!=last_scene_slot)) {
        for(unsigned i=0;i<PIECE_COUNT;i++) { discard(i); misses[i]=rejected[i]=0; }
        was_scene=scene;
        last_scene_slot=slot;
    }
    unsigned cls=valid_moby(object) ? half(object+0xAA) : 0;
    int native=cls==1290 || cls==4831;
    int live=body<=4 && (api->memory[PLAYABLE_CHARACTER]==0 || (scene && slot>=0 && slot!=main_slot)) &&
        (status->phase==OPENRAC_PLAY_PLAYING || status->phase==OPENRAC_PLAY_SCENE || status->phase==OPENRAC_PLAY_MENU);
    int closed=body==4 && headgear==MATCH_HELMET;
    int cap=headgear==SHOW_COMMANDO || (headgear==MATCH_HELMET && body!=4 && cls!=4831);
    int bike=headgear==SHOW_BIKER || (headgear==MATCH_HELMET && body!=4 && cls==4831);
    unsigned bits=native ? half(object+0x7c) : 0;
    int stock_mask=cls==1290 && ((bits&1) || bits==0x8000);
    int oxygen=mask==1 || (!mask && stock_mask);
    /* Keep a matching stock cap when it already draws the right parts or
       when the only requested addition is a separate breather. */
    int keep=live && native && ((cap && cls==1290)||(bike && cls==4831)) &&
        (!stock_mask || oxygen);
    int stock=keep && oxygen==stock_mask;
    piece(FACE,body==4 && !closed ? slot : -1);
    piece(SHELL,closed ? slot : -1);
    int needed[]={live && cap && !keep,live && bike && !keep,live && oxygen && !(keep && stock_mask)};
    openrac_prop_pose pose={.size=sizeof(pose),.flags=OPENRAC_PROP_MATRIX};
    int placed=live && native && helmet_pose(object,cls,&pose);
    draw_status=stock ? "Stock equipment" : "Off";
    int ready=1;
    for(unsigned i=CAP;i<=OXYGEN;i++) {
        if(!needed[i-CAP]) {discard(i);misses[i]=rejected[i]=0;continue;}
        if(slot>=0 && !rejected[i]) {
            int existing=ids[i] && slots[i]==slot;
            piece(i,slot);
            if(ids[i]) {
                float frame[16];
                /* A newly attached prop first draws in the next captured frame.
                   Only count misses in play, when the camera can see Ratchet. */
                if(existing && api->prop_frame(plugin,ids[i]-1,frame)==OPENRAC_HOOK_OK)
                    misses[i]=0;
                else if(status->phase==OPENRAC_PLAY_PLAYING || scene) ++misses[i];
                if(misses[i]<(scene ? 3u : 90u) || !placed) {
                    if(ready) draw_status=misses[i] ? "Waiting for head joint" : (scene ? "Scene head joint" : "Animated head joint");
                    continue;
                }
            }
            rejected[i]=1;
        }
        if(placed) {
            if(ready) draw_status="Helmet transform fallback";
            if(!world_piece(i,&pose)) ready=0;
        } else {
            discard(i);ready=0;draw_status="Attachment unavailable";
        }
    }
    hide_native(live && native && !keep && ready ? object : 0);
}
