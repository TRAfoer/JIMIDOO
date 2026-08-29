#include "prebattle_scene.h"
#include <nds.h>
PrebattleCommand prebattleCommandForKeys(uint32_t keys){if((keys&KEY_A)!=0u)return PREBATTLE_START;if((keys&KEY_B)!=0u)return PREBATTLE_BACK;return PREBATTLE_NONE;}
PrebattleCommand prebattleTouchCommandAt(int x,int y){if(x<0||x>=256||y<144||y>=192)return PREBATTLE_NONE;return x<128?PREBATTLE_BACK:PREBATTLE_START;}
#ifdef __NDS__
#include "audio_service.h"
PrebattleSceneResult prebattleSceneRun(const CatSelectionSession *session,uint8_t crisis)
{
    bool dirty=true;if(!prebattleScenePrepare(session))return PREBATTLE_SCENE_UNAVAILABLE;
    while(1){PrebattleCommand command;uint32_t keys;swiWaitForVBlank();scanKeys();keys=keysDown();command=prebattleCommandForKeys(keys);if(command==PREBATTLE_NONE&&(keys&KEY_TOUCH)!=0u){touchPosition touch;touchRead(&touch);command=prebattleTouchCommandAt(touch.px,touch.py);}if(command==PREBATTLE_BACK)return PREBATTLE_SCENE_BACK;if(command==PREBATTLE_START)return PREBATTLE_SCENE_START;audioUpdate();prebattleSceneDraw(session,crisis,dirty);dirty=false;}
}
#else
PrebattleSceneResult prebattleSceneRun(const CatSelectionSession*s,uint8_t c){(void)s;(void)c;return PREBATTLE_SCENE_UNAVAILABLE;}
#endif
