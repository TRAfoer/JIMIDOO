#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <nds.h>
#include "debug_scene.h"
#include "graphics_service.h"
#include "localization.h"

static unsigned int load_count;
static unsigned int draw_count;
static unsigned int stat_lines;
int fontTextWidth(const char *text, unsigned int scale){(void)scale;return (int)strlen(text)*6;}
const char *textGet(GameTextId id){if(id>=TEXT_CAT_ORANGE&&id<=TEXT_CAT_BANANA)return "Cat";if(id==TEXT_CHOICE_RANDOM)return "Random";if(id==TEXT_STATUS_HP)return "HP";if(id==TEXT_STATUS_ATTACK)return "Attack";if(id==TEXT_STATUS_RAGE_GAIN)return "Rage Gain";if(id==TEXT_STATUS_HEAL_RATE)return "Healing";if(id==TEXT_STATUS_RAGE_CAP)return "Rage Cap";if(id==TEXT_STATUS_COOLDOWN)return "Cooldown";if(id==TEXT_UNIT_SECONDS_SHORT)return "s";return "Label";}
bool catTextureLoad(CatId cat,CatAction action){(void)cat;assert(action==CAT_ACTION_IDLE);++load_count;return true;}
void catTexturesReset(void){}
void catTextureDraw(CatId cat,CatAction action,int x,int y,bool flip){(void)cat;(void)action;(void)x;(void)y;(void)flip;++draw_count;}
void graphicsFrameBegin(void){} void graphicsFrameEnd(void){}
void graphicsTopFillGradient(uint16_t a,uint16_t b,uint16_t c,uint16_t d){(void)a;(void)b;(void)c;(void)d;}
void graphicsTopFillRect(int x,int y,int w,int h,uint16_t c){(void)x;(void)y;(void)w;(void)h;(void)c;}
void graphicsSubClear(uint16_t c){(void)c;}
void graphicsSubFillRect(int x,int y,int w,int h,uint16_t c){(void)x;(void)y;(void)w;(void)h;(void)c;}
void graphicsTextDrawTop(int x,int y,unsigned int s,uint16_t c,const char*t){int edge=x<128?128:256;(void)s;(void)c;assert(y>=0&&y<192);if(strstr(t,"HP")||strstr(t,"Attack")||strstr(t,"Rage")||strstr(t,"Healing")||strstr(t,"Cooldown")){assert(x+fontTextWidth(t,FONT_SCALE_HALF)<=edge);++stat_lines;}}
void graphicsTextDrawSub(int x,int y,unsigned int s,uint16_t c,const char*t){(void)x;(void)y;(void)s;(void)c;(void)t;}
uint8_t aiActionProbabilityCap(uint8_t crisis){(void)crisis;return 35u;}

int main(void)
{
    DebugSceneState state;
    debugSceneStateInit(&state, 37u);
    assert(debugScenePrepare(&state));
    assert(load_count==2u);
    debugSceneDraw(&state,true);
    assert(draw_count==2u);
    assert(stat_lines==12u);
    choiceSelectorMove(&state.enemy_selector,-1);
    load_count=0u;
    assert(debugScenePrepare(&state));
    assert(load_count==1u);
    return 0;
}
