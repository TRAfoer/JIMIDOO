#include "cat_select_scene.h"
#include <stdio.h>
#include <nds.h>
#include "choice_selector_view.h"
#include "font_layout.h"
#include "graphics_service.h"
#include "localization.h"

static int centered(const char*t,unsigned int s){return (256-fontTextWidth(t,s))/2;}
static void drawStat(int x,int y,GameTextId id,int value){char line[48];snprintf(line,sizeof(line),"%s %d",textGet(id),value);graphicsTextDrawTop(x,y,FONT_SCALE_HALF,RGB15(31,29,23),line);}
bool catSelectScenePrepare(CatId cat){catTexturesReset();return catTextureLoad(cat,CAT_ACTION_IDLE);}
void catSelectSceneDraw(CatId cat,bool lower_dirty)
{
    const CatBaseStats *stats=configCatBase(cat); const char *name=textGet(TEXT_CAT_NAME(cat));
    char cd[48]; ChoiceSelectorView view={8,72,240,64};
    if(lower_dirty){char back[48],confirm[48];snprintf(back,sizeof(back),"B %s",textGet(TEXT_MENU_BACK));snprintf(confirm,sizeof(confirm),"A %s",textGet(TEXT_MENU_CONFIRM));graphicsSubClear(RGB15(3,4,6));graphicsTextDrawSub(centered(textGet(TEXT_SELECT_CAT_TITLE),FONT_SCALE_HALF),16,FONT_SCALE_HALF,RGB15(31,22,5),textGet(TEXT_SELECT_CAT_TITLE));choiceSelectorViewDraw(&view,name,true);graphicsSubFillRect(0,144,128,48,RGB15(7,9,13));graphicsSubFillRect(128,144,128,48,RGB15(6,22,22));graphicsTextDrawSub(16,164,FONT_SCALE_HALF,RGB15(31,29,23),back);graphicsTextDrawSub(144,164,FONT_SCALE_HALF,RGB15(31,29,23),confirm);}
    graphicsFrameBegin();graphicsTopFillGradient(RGB15(6,8,11),RGB15(2,3,5),RGB15(8,7,6),RGB15(13,10,7));catTextureDraw(cat,CAT_ACTION_IDLE,0,36,false);graphicsTextDrawTop(136,12,FONT_SCALE_ONE,RGB15(31,22,5),name);
    drawStat(136,48,TEXT_STATUS_HP,stats->max_hp);drawStat(136,66,TEXT_STATUS_ATTACK,stats->attack);drawStat(136,84,TEXT_STATUS_RAGE_GAIN,stats->rage_per_tick);drawStat(136,102,TEXT_STATUS_HEAL_RATE,stats->heal_per_tick);drawStat(136,120,TEXT_STATUS_RAGE_CAP,stats->rage_cap);
    snprintf(cd,sizeof(cd),"%s %u.%u%s",textGet(TEXT_STATUS_COOLDOWN),(unsigned int)stats->action_cd_frames/60u,((unsigned int)stats->action_cd_frames%60u)/6u,textGet(TEXT_UNIT_SECONDS_SHORT));graphicsTextDrawTop(136,138,FONT_SCALE_HALF,RGB15(31,29,23),cd);graphicsFrameEnd();
}
