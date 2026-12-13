# CaesarUI 材质与取样

[四套预设](preview/materials-zh.png) · [继承演示](preview/materials-inheritance.png) · [桌面亚克力](#让亚克力透出-windows-桌面)

组件决定尺寸、命中、焦点与状态。应用选择表面与背景来源。[共享参数表](../ui/include/caesarui/materials.hpp)由应用或窗口持有，`GlassSurfaces::Paint` 在原绘制链路中解析并提交底面。透明度为 0 也保留文字、焦点和点击行为。

## 1. 组件与渲染分工

| 位置 | 已有能力 | 改动边界 |
|---|---|---|
| [glass.hpp](../ui/include/caesarui/glass.hpp) | `GlassOptions`、`GlassBackdrop`、裁剪、DPI、回退和提交回调。Paint 不注册交互 | 保留旧入口及 bool 返回语义。补按字段解析，移出硬编码的指针参数 6、55 |
| [card.hpp](../ui/include/caesarui/card.hpp) | `CardMaterial`、`legacyFinish`、阴影和边缘绘制，交互卡片有独立命中与弹簧 | 将预设从卡片内部移到共享层。卡片不再为新入口选择另一组镜片参数 |
| [components.hpp](../ui/include/caesarui/components.hpp) 和 [surface.hpp](../ui/include/caesarui/surface.hpp) | Button 已经分开原始命中框、动画矩形、焦点和文字。单数 `GlassSurface` 只画 ImDrawList | 只替换底面绘制位置。保留现有微动、禁用、加载、键盘及图标。普通实色用平面填充和描边，避免现有高光渐变污染指定颜色 |
| [popover.hpp](../ui/include/caesarui/popover.hpp) | `BeginPopover` 和 `BeginMenuPopover` 已可在无背景窗口中调用 `PaintPanel` | 继续使用同一定位、翻转、裁剪、关闭和焦点逻辑。只给面板传样式，菜单行不重复采样 |
| [dx11_glass.hpp](../ui/include/caesarui/dx11_glass.hpp) 和 [dx11.hpp](../ui/include/ice_glass/dx11.hpp) | 原背景 SRV、ImDrawList 回调、局部快照、同源组、DX11 状态恢复及圆角边缘场 | 继续使用这条链路。拆开模糊、着色和总覆盖率，复用现有着色器与快照资源 |

## 2. 公开接口

### 2.1 窗口持有配置，组件复用样式

```cpp
using namespace caesarui;

// WindowUI 是宿主自己的窗口状态。表里只存覆盖值。
struct WindowUI {
    MaterialTable materials;
    GlassPatch right;
    bool playing = false;
};

void DrawControls(WindowUI& ui, GlassSurfaces& frame, ImVec2 a, ImVec2 b) {
    // frame 由现有 BeginFrame 返回，或由无光学后端的宿主构造。
    frame.materials = &ui.materials;

    const auto style = SurfaceStyle::Liquid(
        {.paint = {.fill = SurfaceColor::Accent()}}, GlassBackdrop::Content);
    if (Button("播放###play", {.width = 144.f * frame.dpi}, frame, style))
        ui.playing = !ui.playing;

    draw_card(frame, a, b, style, 18.f);  // 与按钮复用同一个 style
    // 这里再画卡片标题与图标。

    if (Button("更多###more", {}, frame, SurfaceStyle::Solid()))
        ImGui::OpenPopup("actions");
    if (BeginMenuPopover("actions", 3, 0.f, frame, SurfaceStyle::Frosted())) {
        // 原生 MenuItem
        EndPopover();
    }
}
```

两扇窗口可以引用不同的表，也可由应用主动共享。切换深浅主题时可替换所引用的表。空指针只读内置预设。全局调整写在应用初始化或用户操作事件里，每帧绘制时仅读取。表在提交阶段存活即可，延迟回调只复制已解析的数值、颜色和矩形。

### 2.2 类型与边界

继续用 `CardMaterial` 标识材质，保留原枚举值和排列。四个命名构造函数生成同一种 `SurfaceStyle`，内部用现有材质标识和与之匹配的参数。不能构造带雾度或取样源的实色。色值用主题引用或指定的 ImU32，避免将透明黑当成“未填写”。

```cpp
struct PaintPatch {
    std::optional<SurfaceColor> fill, border;
    std::optional<float> borderWidth, opacity;
};
struct GlassPatch {
    PaintPatch paint;
    std::optional<float> frost, veil, refraction, gloss;
    std::optional<float> pointerBend, pointerRadius;
};
struct MaterialTable {
    GlassPatch liquid, frosted, acrylic;
    PaintPatch solid;
};
struct SurfaceStyle {
    static SurfaceStyle Liquid(GlassPatch = {}, GlassBackdrop = GlassBackdrop::Content);
    static SurfaceStyle Frosted(GlassPatch = {}, GlassBackdrop = GlassBackdrop::Content);
    static SurfaceStyle Acrylic(GlassPatch = {}, GlassBackdrop = GlassBackdrop::Content);
    static SurfaceStyle Solid(PaintPatch = {});
    CardMaterial Material() const;
    // 私有构造，参数按值保存。
};
struct SurfaceState {
    float hover = 0, press = 0;    // 控件已有的动画量
    bool selected = false, disabled = false, reduced = false;
};

struct GlassSurfaces {
    // 此处省略所有已有字段与方法。只在尾部追加，保持原聚合初始化顺序。
    const MaterialTable* materials = nullptr;
    bool desktopAvailable = false;
    bool Paint(ImVec2 min, ImVec2 max, float radiusDp, const SurfaceStyle&,
               SurfaceState = {}) const;
};

// 新的组件重载，与原函数共用内部实现
bool Button(const char*, ButtonOptions, const GlassSurfaces&, const SurfaceStyle&);
void draw_card(const GlassSurfaces&, ImVec2, ImVec2, const SurfaceStyle&, float radiusDp = 18);
bool interactive_card(const GlassSurfaces&, const char*, ImVec2 size,
                      const SurfaceStyle&, float radiusDp = 18);
bool BeginPopover(const char*, ImVec2 size, ImVec2 padding,
                  const GlassSurfaces&, const SurfaceStyle&);
bool BeginMenuPopover(const char*, int rows, float width,
                      const GlassSurfaces&, const SurfaceStyle&);
```

- `SurfaceColor` 提供 `Component()`、`Accent()`、`Border()`、`Fixed(ImU32)`。Component 读取控件原有的底色语义，如普通、主操作、危险或面板。Component 默认取不透明底色，不复用旧 hover 叠层的低 alpha。解析时传递未乘 Style.Alpha 的色值。强调色的变更不改变光学值。自选明暗底色需由调用者匹配前景语义，材质选择本身不切换文字颜色。
- 组件通过已有 variant 和状态提供底色角色，内部将 Component 绑定到实际色值。自绘直接调用 Paint 时 Component 默认为主题面板色。材质表不存矩形、圆角、文字、指针坐标或取样来源。默认取样 Content，背景卡片可写 `SurfaceStyle::Liquid({}, GlassBackdrop::Wallpaper)`。
- 保留 `Button(label, options)` 和原有 ImDrawList 路径。新重载在同一内部函数中传入可选的绘制上下文。文本、幽灵按钮默认保持平面，显式指定材质才绘制该底面。选择材质不更改原来的 pull、grow 和 press。指针折射只改变采样坐标。
- 返回值仍表示是否提交了光学请求。实色已画、备用已画、裁剪跳过都可能返回 false。调用方不能据此重画底色或跳过前景。DX11 合成器通过 `Painted` 按来源统计实际执行的独立请求。

## 3. 参数表和视觉目标

下表为内置默认值。尺寸均为 100% 时的逻辑像素。表中“无”对应不提供该字段。原始颜色与取样来源固定后再比较四种材质。

| 字段 | 有效范围 | 液态玻璃 | 磨砂玻璃 | 亚克力 | 实色 |
|---|---|---:|---:|---:|---:|
| `fill` 底色 | 主题角色或 RGBA | Component | Component | Component | Component |
| `border` 描边色 | 主题角色或 RGBA | Border | Border | Border | Border |
| `borderWidth` 内描边宽度 | 0–4 | 0 | 0 | 1 | 1 |
| `opacity` 整体底面覆盖率 | 0–1 | 1 | 1 | 1 | 1 |
| `frost` 取样柔化 | 0–1 | 0.06 | 0.62 | 0.12 | 无 |
| `veil` 均匀底色占比 | 0–1 | 0.10 | 0.24 | 0.62 | 无 |
| `refraction` 静态边缘折射 | −96–96 | 16 | 13 | 1 | 无 |
| `gloss` 边缘反光 | 0–2.5 | 1.00 | 0.84 | 0.28 | 无 |
| `pointerBend` 局部折射 | −60–60 | 5 | 4 | 0 | 无 |
| `pointerRadius` 影响半径 | 0–280 | 55 | 48 | 48 | 无 |

**液态**保留中心封面线条，主要在边界偏移。**磨砂**提高柔化，保留轮廓与相近的边缘光泽。**亚克力**靠稳定底色、内描边和微弱边光形成厚度，雾度明显低于磨砂。**实色**默认使用不透明主题色，不读 SRV，不复制背景。自定 alpha 后由普通混合透底。边框向内画，不参与布局。

光学表面先取样，再按 `veil × fill.a` 混入底色，最后叠加边光。实色直接使用填充色。总覆盖率只乘一次 `opacity × ImGuiStyle::Alpha`，不再重复乘控件禁用值。降低 opacity 会淡出整个效果，降低 veil 会透出更多原画并保留折射。背景饱和度不再由 frost 隐式改变。明暗差异由主题色决定，亚克力的底色权重不随背景亮度或鼠标位置漂移。

**归零语义**　每一项只控制自己的通道。雾度为 0 时只读中心采样点。静态折射为 0 时关闭静态位移，指针项独立。指针强度或半径为 0 时无指针影响，强度为负时反向。光泽为 0 时无镜面高光，描边宽度为 0 时无描边。opacity 为 0 时跳过整个底面和采样，文字、焦点与事件仍然运行。要完全消除折射，一次将静态和指针强度都置 0。关闭动效只关跟随与过渡，保留静态材质。

## 4. 字段继承和重置

`Resolve` 是无副作用的共享函数。先选择材质，再对该材质的每个字段独立查找局部值、应用值和内置值。最后校验数值、解析主题色、应用 DPI 与可访问性策略。Gallery 根据覆盖表显示字段来源标签“预设 / 应用 / 当前组件”，便于检查器和复制功能使用。不要把解析出的完整值写回覆盖表。

```cpp
// 这些赋值只在相应操作发生时执行。
ui.materials.frosted.frost = .46f;       // 本窗口所有磨砂表面
ui.right.refraction = 8.f;               // 右卡只定制折射
ui.right.frost = 0.f;                    // 右卡明确关闭雾度
ui.right.frost.reset();                  // 右卡恢复跟随，折射仍为 8
ui.materials.frosted.frost.reset();      // 应用雾度恢复内置值
ui.right = {};                           // 清掉该组件全部覆盖
ui.materials.frosted = {};               // 只重置应用的磨砂配置
ui.materials = {};                       // 重置该表所有材质

// 每帧从稀疏覆盖创建轻量的值对象，未填写字段保持继承。
draw_card(frame, leftMin, leftMax, SurfaceStyle::Frosted());
draw_card(frame, rightMin, rightMax, SurfaceStyle::Frosted(ui.right));
```

显式填入与预设相等的值也要保留来源。颜色按整个 RGBA 字段替换，`Fixed(0)` 是显式透明黑。合法数值中的 0、负折射均不得充当哨兵。编辑器拒绝非有限值，直接 API 遇到非有限值时跳过该值，继续查找下一层，有限越界值钳制到公开范围。材质切换时，Gallery 按目标和材质分别保存局部草稿，防止液态参数漏入磨砂。业务组件本身不持有这张草稿表。

## 5. 渲染与兼容边界

### 从矩形到像素

1. 宿主对每个窗口调用 `GlassCompositor::BeginFrame`，在返回的 `GlassSurfaces` 上绑定该窗口的 `materials`。没有后端时直接构造 `GlassSurfaces{}`。
2. 先画封面、壁纸、歌曲列表等下层内容，再调用组件。组件只提交底面。渲染 ImGui 绘制数据前调用 `Bind`，完成后调用 `EndFrame`，重建交换链时调用 `Reset`。[展厅实现](../examples/gallery/platform_win32.cpp)展示完整顺序。
3. `Wallpaper` 读应用传入的原始背景 SRV。`Content` 在回调执行时复制包含光学边界的局部区域。需要共用冻结背景的多个表面通过 `DrawContentGroup` 一次捕获，见[玻璃回归页](../examples/gallery/glass_regression.hpp)。`Desktop` 走下面的系统合成路径。
4. DX11 保留 96 字节 Lens，额外的 16 字节常量承载底色和有效遮色强度。仅新入口拆分模糊与着色，旧批处理仍可绘制球面放大。前景、焦点环、图标与文字始终在底面之后绘制。
5. 实色不入队。高对比度、无后端、指定来源不可用、超出 64 个组件请求时使用备用样式。延迟执行期间设备或快照失败，当前帧可能缺少底面，组件合成器拒绝后续入队直至 Reset。单个合成器面向一个视口，要求等比 framebuffer 缩放。

### 让亚克力透出 Windows 桌面

`SurfaceStyle::Acrylic()` 默认透出应用中已画好的内容。指定 `GlassBackdrop::Desktop` 可显示窗口后方的系统亚克力。后面是桌面时能看到壁纸的色块，后面有其他应用时会透出对应窗口的颜色。Windows 控制模糊程度和失焦时的表现。组件库不抓取屏幕，也不把其他应用内容读回纹理。

```cpp
// 窗口状态持有 DesktopAcrylic、交换链、合成器和材质表。
// 使用无背景刷的顶层 HWND，创建时设置 WS_EX_NOREDIRECTIONBITMAP。
// 设备启用 D3D11_CREATE_DEVICE_BGRA_SUPPORT，链接 CaesarUI::DX11。
caesarui::dx11::DesktopAcrylic desktop;
Microsoft::WRL::ComPtr<IDXGISwapChain> swap;
const bool composed = SUCCEEDED(desktop.Create(hwnd, device, width, height, &swap));
// 失败时恢复普通窗口扩展样式，创建普通交换链，保持 composed 为 false。

// 每帧，frame 为 GlassCompositor::BeginFrame 的返回值。
frame.materials = &materials;
frame.desktopAvailable = composed && transparencyEnabled && !highContrast;
const auto surface = caesarui::SurfaceStyle::Acrylic({}, caesarui::GlassBackdrop::Desktop);
caesarui::draw_card(frame, a, b, surface);
```

额外包含 `<caesarui/win32_acrylic.hpp>` 和 `<caesarui/dx11_glass.hpp>`。在支持 [DWMSBT_TRANSIENTWINDOW 的 Windows 11 22621 及以上系统](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwm_systembackdrop_type)上，宿主将预乘 alpha 的交换链挂入 DirectComposition。双源混合只替换圆角轮廓内的应用像素。轮廓外需正常绘制不透明的应用背景。桌面区域的 `veil × fill.a` 控制底色遮挡，降低 `veil` 可透出更多桌面。`opacity` 控制整个表面与原应用画面的混合，设为 0 会恢复原应用画面。此来源由系统统一处理模糊，编辑器隐藏雾度、折射和指针参数。

在 Gallery 进入「材质实验室 → Windows 桌面」。开启 Windows 透明效果，保持窗口激活。以下为同一张卡片在独立黑、白测试窗口上方的实际系统合成截图，非离屏渲染结果。卡内三个固定点的 RGB 从 (82, 85, 91) 变为 (102, 105, 111)，外侧两个检查点不变。窗口失焦时，本机观测到系统改为固定底色。

| 后方为黑色测试窗口 | 后方为白色测试窗口 |
|---|---|
| ![黑色窗口](preview/desktop-black.png) | ![白色窗口](preview/desktop-white.png) |

### 分步迁移

| 对象 | 接入方式 | 暂时保留 |
|---|---|---|
| 公共头文件 | 将现有 `CardMaterial`、预设及纯参数类型下沉到可移植公共头。glass.hpp 不再反向包含 card.hpp，card.hpp 和 components.hpp 引用 glass.hpp。聚合头仍可直接包含 | 无 DX11 头文件泄漏，原有枚举序号、include 和旧函数可编译 |
| `GlassOptions` | 旧 Paint 包装为共享解析入口。旧 radius 归几何，tone 归颜色角色，trackPointer=false 禁止局部跟随 | 旧 opacity 是已有底面系数，默认 1 保持中性。旧字段无法区分默认 1 和显式 1，显式覆盖 1 请迁新接口 |
| `CardOptions` | 仅在旧适配器把负 frost、refraction 解释为未填。旧 gloss 保留乘数语义，新 gloss 为绝对值。elevation 和 tint 保留旧装饰行为 | `Theme::try_surface` 及旧批处理仅能表达原有背景路径，不能代替 Content。新重载与旧重载共用命中、弹簧和几何。防止二次描边、阴影与 tint |
| 旧半透明、浮起 | 保留旧枚举用于兼容，半透明映射为带 alpha 的平面，浮起映射为平面加外部投影 | 旧入口保留原有观感。新四列入口只列四种，旧配置迁移须展示差异，不按整数直接转换 |
| 按钮、卡片、弹层 | 第一批接入普通 Button、两种卡片、BeginPopover 和 BeginMenuPopover，包含 Gallery 布局卡片、选中行和偏好面板 | 自绘 IconButton、ActionButton、Select 内部面板、SearchableSelect、确认框、Toast 等仍须逐个接入，不能宣布自动覆盖 |
| 复合控件 | 后续只给轨道、滑钮、选中片等明确部位接相同样式。表格优先整块底板 | 不给每行、每列或每个字建快照，不改原有数值计算、键盘导航和行虚拟化 |

## 6. Gallery 交互设计

[材质实验室和右侧检查器](../examples/gallery/gallery.hpp)共享一份应用表与样例局部草稿。首页的装饰球面仍复用旧镜片批处理。

### 同件四材质

| 同一底图，等宽四列 | 液态玻璃 | 磨砂玻璃 | 亚克力 | 实色 |
|---|---|---|---|---|
| 按钮 | ▶ 播放 | ▶ 播放 | ▶ 播放 | ▶ 播放 |
| 卡片 | 夜色花园 · 12 首 | 夜色花园 · 12 首 | 夜色花园 · 12 首 | 夜色花园 · 12 首 |
| 首先看哪里 | 封面斜线在边缘弯折 | 斜线柔化，色块仍在 | 平整底色，几乎不弯 | 底图消失 |

- 默认「下方内容」在每列复刻相同底图，按钮、卡片、文字、圆角与状态共用相同布局。窄窗口自动换成两列或单列。每列具有独立 ImGui ID，可同步切换正常、加载和禁用按钮，悬停、按下和键盘焦点由实际输入驱动。
- 「原始背景」直接读取同一张横向风景中各自位置的区域。切到「单件预览」拖动卡片，或聚焦后用方向键移动。背景波形只进入 Content 取样。实色跳过采样。

### 应用与局部并排

左右两张磨砂卡片都画同一底图。左边固定继承，右边可逐项覆盖。每个控件显示当前值和来源，继承态拖动时才创建局部值，清除字段立即恢复跟随，不能靠拖回相同数值判断继承。

| 顺序 | 操作 | 左边雾度 | 右边雾度 | 右边折射 |
|---|---|---:|---:|---:|
| 1 | 初始 | 0.62 | 0.62 | 13 |
| 2 | 应用雾度 0.46，右边仅改折射 8 | 0.46 | 0.46 | 8 |
| 3 | 右边雾度明确设 0 | 0.46 | **0** | 8 |
| 4 | 应用雾度改 0.80 | 0.80 | **0** | 8 |
| 5 | 清掉右边雾度 | 0.80 | 0.80 | 8 |
| 6 | 恢复该材质的应用默认值 | 0.62 | 0.62 | 8 |
| 7 | 清空右边全部覆盖 | 0.62 | 0.62 | 13 |

### 检查器与复制

- 按字段拖动、键入或重置。应用级编辑按材质生效，局部覆盖仅保存显式值。实色只提供填充、边框和不透明度。卡片圆角独立于材质。调试草稿保留在本次展厅进程中。
- 「复制最终参数 C++」导出当前样例的完整参数和卡片调用。主题色保留语义，也可选择固定主题色值。圆角作为调用参数传入，DPI 和本帧的指针位置不写入材质。
- 下方代码区还可选择「应用覆盖」和「组件调用」。前者清空目标材质后写入应用层已设置的字段，其他材质不变。后者只写入显式局部字段，需要配合应用表复现最终效果。示例假定已定义 `frame`、`materials` 和卡片坐标 `a`、`b`。把同一个 `style` 传给按钮或弹层即可复用。

## 7. 回归与验收

[玻璃回归页](GLASS_REGRESSION.md)提供「固定参考」与「跟随参数」。前者保留原像素基线，后者让底栏、选中行、队列和歌词共用实时参数。切换壁纸和下方内容，检查底栏能看到封面、歌词带能透出下一句，当前歌词与图标仍在前景。实色与备用样式直接重绘下一句。

- [材质测试](../tests/materials_test.cpp)覆盖独立窗口、字段归零、重置、DPI、指针范围、零透明度、鼠标按下后切换材质以及键盘激活。
- [Gallery 测试](../tests/gallery_test.cpp)实际点击应用和局部滑块及重置按钮，检查导出、同源组与高对比度。[DX11 测试](../tests/dx11_smoke.cpp)用 WARP 检查局部位移、中心稳定及无背景纹理时的预乘 alpha 和圆角边界。
- 100% 和 200% 分别检查深色、浅色、高对比度及关闭光学后的输出。下列命令从带 Gallery 的构建目录运行，生成的是应用帧。系统合成后的背景只在可见窗口中检查。

```powershell
ctest --output-on-failure
.\CaesarUIGallery.exe --zh-smoke before.bmp compare.bmp 100 9 0
.\CaesarUIGallery.exe --zh-smoke before.bmp inheritance.bmp 100 9 4
.\CaesarUIGallery.exe --light-smoke before.bmp light.bmp 200 9 0
.\CaesarUIGallery.exe --contrast-smoke before.bmp contrast.bmp 200 9 0
.\CaesarUIGallery.exe --zh-smoke before.bmp fallback.bmp 100 9 6
.\CaesarUIGallery.exe --zh-smoke before.bmp playback.bmp 200 18 1
.\CaesarUIGallery.exe --desktop-acrylic-smoke before.bmp desktop.bmp 100 9 3
```

桌面专项检查依赖本机系统合成支持，独立于常规 CTest。它验证窗口和交换链创建、提交、半透明区域与不透明区域共存及 Present。BMP 不包含系统后方窗口。

## 8. CaesarMusic 与 .cglass 的迁移

已逐项核对用户提供的 `CaesarMusic-Glass-2.cglass` 和相邻工程 `CaesarMusic/src/glass_factory.inc`。36 条记录全部一致。每套主题 18 个角色，合计有 26 条跟随全局、7 条透明玻璃、2 条彩色玻璃、1 条磨砂。该文件没有单独指定亚克力或实色的记录，不能从它推导这两套默认值。

`CaesarMusic/src/glass_profile.hpp`中的磁盘顺序是主题、角色、基础折射、指针折射、指针半径、透光百分比、光泽百分比、效果混合百分比、材质模式、双点折射。**末两项与内存中的数组顺序相反**。适配器优先调用原工程的 `GlassProfiles::read`，不要把文本列直接塞进 `GlassValues`。

| 磁盘模式 | CaesarMusic 现有含义 | 迁入策略 |
|---|---|---|
| 0 | 跟随应用 | 由音乐应用先解析本窗口选择，再选表。保留角色原有颜色意图 |
| 1 | 透明玻璃 | Liquid，使用中性色 |
| 2 | 彩色玻璃 | Liquid，主题色作为独立填色，保留旧着色强度用于对照 |
| 3 | 亚克力 | Acrylic |
| 4 | 磨砂 | Frosted |
| 5 | 纯色 | Solid，不创建镜片，原业务颜色由应用提供 |

这里的编号与 `ViewState.material` 以及 `CardMaterial` 都不同。旧文件不含应用的全局透光、折射、光泽倍率、当前主题色、真实取样层次和运行时强度。不能将一条记录直接当成独立、可完全复现的材质。下列为深色样本。

| 角色 | 文件中 8 个原始数值 | 对接口的约束 |
|---|---|---|
| 底栏 transport | `55 0 58 95 6 100 2 0` | 主题色液态 + Content。保留指针折射 0，不能回填 5 |
| 播放队列 queue | `57 3 83 61 125 100 4 0` | 磨砂 + Content。需要先还原旧倍率 |
| 当前歌词 activeLyric | `-81 -18 56 96 205 100 1 0` | 两种负折射都合法，光泽请求 2.05，旧 GPU 最终钳到 2 |
| 唱片罩 cover | `83 -24 84 100 211 99 1 8` | 双点 8 是唱片罩特效，保留在现有 Lens 扩展中。其他组件无需暴露该参数 |

**具体例子**　按 `src/view.hpp` 的初始全局值 65、50、55，运行时强度 1 和 100% 缩放，`src/main.cpp::addGlassJob` 对深色 queue 得到静态折射 `57 × 0.35 = 19.95`，光泽 `1.25 × 0.30 = 0.375`，旧密度 `(1 − 0.61) + 0.25 = 0.64`。这是进入 GPU 前的值。浅色使用另一条密度公式。旧密度同时影响模糊和遮色，因此把 `1 − 透光度` 写入新 frost 会丢失外观信息。

**落地顺序**　先在 CaesarMusic 的应用层保留老文件和旧倍率解析，使用同一张封面、同一条歌词做原版与新参数对照。迁入时显式区分“保留旧值”和“恢复跟随”。旧文件所有字段都有数字，无法反推出哪些是用户刻意覆盖的。先保留明确值和零，允许逐字段解除，不能用“等于预设”推断继承。新保存格式只输出有值的字段，缺失表示继承。保留旧格式的读写用于回退，避免覆盖原文件。

音乐角色、封面旋转与双点区域、歌曲右键菜单、歌词排版和颜色跟随留在 CaesarMusic。核心库只接收已选表面、颜色、来源、位置与状态。滚动条等特殊路径在视觉对照通过前留在原工程。不得以四套材质的名义把 18 个角色分支搬入公共头文件。
