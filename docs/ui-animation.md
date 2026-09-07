# 通用 UI 动画

`ui_animation.h` 是不依赖 NDS 的动画核心；`ui_animation_draw.h` 将当前状态
绘制为文字、矩形、gl2d 贴图或现有猫咪贴图。动画由场景持有，不分配堆内存，
不复制素材。每个动画实例一起插值 X、Y、统一缩放和透明度。

## 数值和时间

| 属性 | 单位与范围 |
| --- | --- |
| x、y | int16_t 像素坐标；支持负坐标 |
| scale | 256 = 原大小，128 = 半大小；0 隐藏，最大 4096 |
| opacity | 0 隐藏，31 不透明；超过 31 自动限制到 31 |
| frames、delay | 各为 0–65535 帧；每次 tick 前进一帧 |

以游戏每帧调用一次 tick 为准，60 次 tick 约为一秒。没有浮点、三角函数或
通用曲线表；进度使用 Q12，插值使用 32 位整数。提供 `UI_EASE_LINEAR`、
`UI_EASE_QUAD_IN`、`UI_EASE_QUAD_OUT`、`UI_EASE_QUAD_IN_OUT`。
二次曲线分别为 t²、1−(1−t)²，以及分段的 2t² / 1−2(1−t)²。

`uiAnimationStart()` 接受起点和终点，并立即显示起点；延迟消耗完后才推进动画。
非零时长恰好需要 frames 次有效 tick。零时长在延迟结束时立即落在终点，
没有延迟时 start 就完成。结束后保持终点，再 tick 不改变状态。

`uiAnimationPause(&animation, true/false)` 暂停/恢复，包含延迟阶段。
`uiAnimationRestart()` 恢复原起点与延迟、清除暂停状态并重播。
`uiAnimationFinished()` 用于场景切换或串联下一段。将当前 `value` 作为新动画
起点，可从中途平滑转向另一个目标。场景退出后停止 tick/draw 即可，无需释放。

## 场景示例：整段文字滑入

进入场景前，沿用项目的字体预加载流程，将 “Ready” 加入场景字形清单并完成
`graphicsFontPreload()`。示例函数分别接入场景的初始化、更新和绘制阶段。
不要在已经调用过 `graphicsFrameBegin/End` 的绘制块内再次嵌套它们。

```c
#include "ui_animation_draw.h"

static UiAnimation caption;
static bool sub_dirty;

void animationExampleInit(void)
{
    UiAnimPose visible = { 32, 72, UI_ANIM_SCALE_ONE, UI_ANIM_OPAQUE };
    uiAnimationPreset(&caption, UI_ANIM_SLIDE_IN, visible,
                       0, 24, 24, 0, UI_EASE_QUAD_OUT);
    sub_dirty = true;
}

void animationExampleUpdate(void)
{
    if (!uiAnimationFinished(&caption)) {
        uiAnimationTick(&caption);
        sub_dirty = true;  /* 包括最后一帧，淡出时也要擦除旧内容 */
    }
}

void animationExampleDraw(void)
{
    if (sub_dirty) {
        graphicsSubClear(RGB15(3, 2, 7));
        /* 在此重绘下屏背景、面板及其它处于文字下方的内容。 */
        uiAnimationDrawText(&caption, UI_ANIM_SUB, RGB15(31, 29, 23), "Ready");
        sub_dirty = false;
    }

    graphicsFrameBegin();
    graphicsTopFillRect(0, 0, 256, 192, RGB15(3, 2, 7));
    uiAnimationDrawText(&caption, UI_ANIM_TOP, RGB15(31, 29, 23), "Ready");
    graphicsFrameEnd();
}
```

同一个状态可绘制多次，draw 不推进时间。标题、提示与面板需要不同位置或
时间时，分别持有一个 `UiAnimation`。文字默认整段移动，不做逐字出现。

## 其它绘制和预设

```c
/* 矩形大小先按动画 scale 缩放；位置以左上角为基准。 */
uiAnimationDrawRect(&panel, UI_ANIM_TOP, 120, 32, RGB15(9, 5, 13));

/* image 为已经上传、仍驻留显存的 glImage；仅支持上屏。 */
uiAnimationDrawTexture(&icon, &image, false);

/* 先在场景加载阶段调用 catTextureLoad；动画不会触发素材加载。 */
uiAnimationDrawCat(&cat, CAT_ORANGE, CAT_ACTION_IDLE, false);

/* 离场：向上移动 16 像素，同时淡出。 */
uiAnimationPreset(&caption, UI_ANIM_SLIDE_OUT, caption.value,
                   0, -16, 18, 0, UI_EASE_QUAD_IN);
```

`UI_ANIM_FADE_IN/OUT` 仅改变透明度；`UI_ANIM_SLIDE_IN/OUT` 同时位移与淡入淡出。
offset 相对于 visible 位置，超出 int16_t 的结果会饱和。要实现纯移动、纯缩放，
或不同端点组合，调用 `uiAnimationStart()` 并使不变属性在两端相同。

已有 `graphics*` 和 `catTextureDrawScaled` 函数保留；新 `*Alpha` 版本可脱离
动画核心直接调用。不透明旧路径保持不透明绘制。绘制适配读取状态，调用方
不应在播放中直接改写结构体字段。

## NDS 绘制限制

- 上屏使用多边形透明度；0 直接跳过绘制，避免 NDS 的 alpha=0 线框模式。
  字体原有 A5I3 字形透明度与整体透明度一起生效。
- ID 2–61 由公共绘制辅助函数按绘制调用分配，每帧重新开始；0/1 保留给旧路径，
  62 给暗化层，63 给清屏平面。每帧最多 60 次半透明调用，超额调用跳过绘制；
  使用 `graphicsTopAlphaDrawsRemaining()` 检查余量，不透明矩形/猫咪不消耗 ID。
  新 Alpha 文字接口及通用贴图即使整体不透明也占用一个 ID。
  旧 `graphicsTextDrawTop` 保留 ID 1，不受新增额度限制。一个文字绘制调用共享
  一个 ID，不支持同段文字内部相交字形混合。
  自定义 gl2d 绘制应遵循这个 ID 约定。
  帧提交使用手动透明排序，保持由后向前的绘制调用顺序。半透明绘制结束后恢复不透明、白色状态。
- 下屏是软件像素混合，必须先恢复背景再绘制，不能在上一帧文字上继续叠加。
  可以只恢复受影响区域，但应覆盖移动前后的位置。结束或隐藏的最后一帧同样
  需要恢复背景；背景或其它内容变化时也需要将场景标为 dirty。
- 下屏大面积淡变与缩放文字的耗时主要在逐像素绘制；优先动画小面板/短文字，
  静止时停止重画。任意贴图绘制当前只提供上屏适配，不新增下屏贴图缓存。
- 平滑程度受到整数像素、32 档透明度和帧率限制。未加入旋转、任意路径、
  时间轴编辑器或逐字效果。

硬件透明度与 ID 规则参见 [BlocksDS GL2D 文档](https://blocksds.skylyrac.net/tutorial/intermediate/gl2d/)。

## 验证

Windows 项目目录运行 `make -C tests/host host-test`。字体资源测试要求
`tools/requirements-assets.txt` 中的精确版本。若系统 Python 版本不匹配，可
在项目临时目录安装依赖后运行（不会修改系统包）：

```powershell
python -m pip install --target build/animation-tmp/python-packages -r tools/requirements-assets.txt
$env:PYTHONPATH = (Resolve-Path build/animation-tmp/python-packages).Path
make -C tests/host host-test
```

`test_ui_animation` 覆盖核心边界与曲线；`test_ui_animation_draw` 覆盖适配的
缩放、翻转与隐藏；`test_font_catalog` 使用实际软件绘制验证透明度混合和裁剪。
ROM 构建使用 Wonderful shell 中的 `make PussiFight.nds`。
