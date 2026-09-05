# 基米斗完整字形缓存与 Loading 设计

## 目标

以 `assets_src/fonts/FZG_CN.ttf` 为唯一中文字体源，在 ROM 中提供字体所含的
全部可显示 Unicode 字形；运行时只把当前页面需要的 24px 字形装入既有
128 KiB 字体纹理。文字恢复 24px 像素对齐，后续新增中英文文案不再需要扩大
常驻字体纹理，也不在战斗帧中读取 NitroFS。

## 构建格式

构建工具遍历字体 Unicode cmap，忽略 U+0000、代理项和不可显示控制字符，
按码点升序生成：

- `nitrofs/fonts/jimidou_glyph_index.bin`：固定头、分桶目录和固定尺寸记录；
  每条记录包含码点、数据偏移、压缩长度、宽高、advance 和 bearing。
- `nitrofs/fonts/jimidou_glyph_data.bin`：每像素 4-bit coverage，两个像素一字节；
  运行时展开为 A5I3，alpha 从 0–15 映射到 0–31，颜色索引固定为 7。
- `include/generated/jimidou_bootstrap_font.h` 与
  `nitrofs/fonts/jimidou_bootstrap_font.a5i3.bin`：只包含 Loading、缺字方框、
  ASCII 数字及标点，独立常驻且不参与主缓存替换。

二级索引按 `codepoint >> 8` 分桶。运行时常驻分桶目录，但按需从 NitroFS
读取目标桶记录，避免把约五万条记录全部装进 NDS 的 4 MiB 主内存。所有二进制
文件包含魔数、版本、记录尺寸、数量及尺寸字段；不匹配时初始化失败并进入现有
安全循环，而不是使用损坏偏移。

OFL-1.1 许可证继续随字体保存在 `assets_src/fonts/OFL.txt`，README 明确列出
字体及许可证。完整字形数据允许最终 ROM 进入 32 MiB 或更高的正常容量档位。

## 运行时缓存

主缓存保持 1024×128、A5I3、128 KiB，并保留同尺寸 CPU 镜像供下屏软件混合。
缓存项使用可变宽 shelf packing；页边距为 1px，基准字号为 24px。缓存表按码点
排序，`fontGlyphFind()` 查询当前缓存项而非编译期全局数组。

公开接口：

```c
typedef struct FontPreloadRequest FontPreloadRequest;

void fontPreloadRequestInit(FontPreloadRequest *request);
bool fontPreloadRequestAddText(FontPreloadRequest *request, const char *utf8);
bool fontPreloadRequestAddCodepoint(FontPreloadRequest *request,
                                   uint32_t codepoint);
bool graphicsFontPreload(const FontPreloadRequest *request,
                         FontLoadProgressCallback callback, void *context);
bool graphicsFontContains(uint32_t codepoint);
```

请求去重并自动加入空格、U+FFFD、缺字方框、ASCII 数字和运行时格式化标点。
若字体没有目标字形，则把该码点映射到缺字方框。单页工作集无法装入 128 KiB
时返回失败；页面控制器必须拆分页签，不能静默降低字号或覆盖仍在显示的字形。

`graphicsFontPreload()` 只允许在页面切换阶段调用。它清空 CPU 镜像、按升序读取
字形、完成排版后一次上传整张纹理；成功前不暴露半成品缓存。战斗预载包含双方
猫名、四行动名、全部 HUD/结算/AI 调试文字、数字和符号，战斗循环不触发缓存
miss I/O。

## 双屏画面保留 Loading

上屏每次随机选择一张现有战斗背景，在同一 3D 图形列表中绘制背景、叠加半透明黑层，然后显示 Loading 文字。
下屏若已有上一帧，保留该帧并只压暗一次；若没有可用前帧，则使用纯黑背景。
两屏分别在中央显示“加载中...”/`Loading...`，不绘制猫剪影、装饰卡片或可视进度条。
首次启动由 bootstrap 字体显示文字，后续过渡使用当前字体缓存与常驻 bootstrap 下屏绘制器。

Loading 至少显示 12 帧；实际加载更久时保留同一压暗画面，不重复叠加遮罩。加载结束后等到
下一次 VBlank 再切换目标页面，防止一帧残留或闪烁。语言切换、标题到选猫、
选猫到危机、危机到预览、预览到战斗、战斗到奖励/选猫以及 Debug 入口都经过
同一页面转换服务。

## 页面清单

每个页面提供一个准备函数，把所有可能显示的文本加入 `FontPreloadRequest`。
格式化数值只需加入固定标签、ASCII 数字、`+-%./` 等符号。增益预览按当前 L/R
页签预载；翻页时再次显示 Loading 并换入下一页工作集。中英文切换后立即按新
语言重建当前页面缓存。

## 异常处理

- 字形包缺失、头损坏、偏移越界或短读：预载失败，保留旧缓存并显示常驻错误。
- 字体不含字符：使用缺字方框，同时继续进入页面。
- 页面工作集超限：页面准备失败并显示常驻“文字过多”错误；测试必须使正式页面
  均不触发该路径。
- 战斗中意外 miss：只画缺字方框并记录状态，不进行文件读取。

## 验证

主机测试覆盖二进制头、排序、分桶、4-bit 打包/展开、UTF-8 去重、shelf packing、
缺字回退、超限原子失败、缓存查询和 Loading 最短帧数。资产测试确认字体像素
尺寸为 24、完整包包含当前全部中英文字符且不再生成 22px 图集。集成测试确认
所有场景转换均调用预载，战斗循环没有字形文件 I/O。最终运行完整 host suite，
用 Wonderful shell 重新生成 `PussiFight.nds`，记录文件大小和 SHA256，并在
melonDS 检查双屏 Loading、文字清晰度、语言切换、L/R 增益翻页及战斗稳定性。

## 非目标

- NDS 端不解析 TTF，也不在运行时栅格化矢量字形。
- 不改变战斗数值、AI、存档格式、猫素材或音频。
- 不把主缓存扩展到 256 KiB，不牺牲猫动作或战场背景 VRAM。
