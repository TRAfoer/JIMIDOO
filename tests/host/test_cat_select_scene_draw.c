#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "cat_select_scene.h"
#include "graphics_service.h"
#include "localization.h"
static CatId loaded_cat,drawn_cat; static unsigned int stat_labels;
int fontTextWidth(const char*t,unsigned int s){(void)s;return (int)strlen(t)*4;}
const char *textGet(GameTextId id){if(id>=TEXT_CAT_ORANGE&&id<=TEXT_CAT_BANANA)return "Cat";if(id==TEXT_STATUS_HP||id==TEXT_STATUS_ATTACK||id==TEXT_STATUS_RAGE_GAIN||id==TEXT_STATUS_HEAL_RATE||id==TEXT_STATUS_RAGE_CAP||id==TEXT_STATUS_COOLDOWN)return "Stat";if(id==TEXT_UNIT_SECONDS_SHORT)return "s";return "Label";}
bool catTextureLoad(CatId c,CatAction a){loaded_cat=c;return a==CAT_ACTION_IDLE;} void catTexturesReset(void){}
void catTextureDraw(CatId c,CatAction a,int x,int y,bool f){(void)a;(void)x;(void)y;assert(!f);drawn_cat=c;}
void graphicsFrameBegin(void){} void graphicsFrameEnd(void){} void graphicsTopFillGradient(uint16_t a,uint16_t b,uint16_t c,uint16_t d){(void)a;(void)b;(void)c;(void)d;}
void graphicsSubClear(uint16_t c){(void)c;} void graphicsSubFillRect(int x,int y,int w,int h,uint16_t c){(void)x;(void)y;(void)w;(void)h;(void)c;}
void graphicsTextDrawSub(int x,int y,unsigned int s,uint16_t c,const char*t){(void)x;(void)y;(void)s;(void)c;(void)t;}
void graphicsTextDrawTop(int x,int y,unsigned int s,uint16_t c,const char*t){(void)x;(void)y;(void)s;(void)c;if(strstr(t,"Stat")!=0)++stat_labels;}
int main(void){assert(catSelectScenePrepare(CAT_BANANA));catSelectSceneDraw(CAT_BANANA,true);assert(loaded_cat==CAT_BANANA);assert(drawn_cat==CAT_BANANA);assert(stat_labels==6u);return 0;}
