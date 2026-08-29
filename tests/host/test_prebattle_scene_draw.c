#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "prebattle_scene.h"
#include "graphics_service.h"
#include "localization.h"
static unsigned int loads,draws,flips,stat_lines;
int fontTextWidth(const char*t,unsigned int s){(void)s;return (int)strlen(t)*6;}
const char *textGet(GameTextId id){if(id>=TEXT_CAT_ORANGE&&id<=TEXT_CAT_BANANA)return "Cat";if(id==TEXT_STATUS_HP)return "HP";if(id==TEXT_STATUS_ATTACK)return "Attack";if(id==TEXT_STATUS_RAGE_GAIN)return "Rage Gain";if(id==TEXT_STATUS_HEAL_RATE)return "Healing";if(id==TEXT_STATUS_RAGE_CAP)return "Rage Cap";if(id==TEXT_STATUS_COOLDOWN)return "Cooldown";if(id==TEXT_UNIT_SECONDS_SHORT)return "s";return "Label";}
bool catTextureLoad(CatId c,CatAction a){(void)c;assert(a==CAT_ACTION_IDLE);++loads;return true;} void catTexturesReset(void){}
void catTextureDraw(CatId c,CatAction a,int x,int y,bool f){(void)c;(void)a;(void)x;(void)y;++draws;if(f)++flips;}
void graphicsFrameBegin(void){} void graphicsFrameEnd(void){} void graphicsTopFillGradient(uint16_t a,uint16_t b,uint16_t c,uint16_t d){(void)a;(void)b;(void)c;(void)d;}
void graphicsSubClear(uint16_t c){(void)c;} void graphicsSubFillRect(int x,int y,int w,int h,uint16_t c){(void)x;(void)y;(void)w;(void)h;(void)c;}
void graphicsTextDrawSub(int x,int y,unsigned int s,uint16_t c,const char*t){(void)x;(void)y;(void)s;(void)c;(void)t;}
void graphicsTextDrawTop(int x,int y,unsigned int s,uint16_t c,const char*t){int edge=x<128?128:256;(void)s;(void)c;assert(y>=0&&y<192);if(strstr(t,"HP")||strstr(t,"Attack")||strstr(t,"Rage")||strstr(t,"Healing")||strstr(t,"Cooldown")){assert(x+fontTextWidth(t,FONT_SCALE_HALF)<=edge);++stat_lines;}}
int main(void){CatSelectionSession s={CAT_ORANGE,CAT_TABBY,true,{1u}};assert(prebattleScenePrepare(&s));prebattleSceneDraw(&s,25u,true);assert(loads==2u);assert(draws==2u&&flips==1u);assert(stat_lines==12u);return 0;}
