# CaesarUI 设计系统

只想把现有 ImGui 界面换成这套样式？在工程的头文件搜索路径里加上 `ui/include`，沿用工程已有的 Dear ImGui，**不用接入 DX11，也不用引入 Gallery**。以下代码以仓库自带的 Dear ImGui 1.91.9 为准。

```cpp
#include <caesarui/design.hpp>

caesarui::Design design;  // 每个 ImGuiContext 保留一份

void SetAppearance(bool dark, float dpiScale) {
    design.mode = caesarui::ThemeMode::Custom;
    design.systemDark = dark;
    design.density = caesarui::Density::Standard;
    design.scale = dpiScale;                        // 例如 144 DPI 是 1.5f
    design.accent = IM_COL32(112, 90, 204, 255);   // 改成 0 使用主题默认色
    design.Apply();                                 // 创建 ImGuiContext 后调用
}
```

切换 ImGuiContext、主题、密度或显示器时，再调用一次 `SetAppearance`。在新一帧绘制前应用样式，不要夹在 `PushStyleColor` 与 `PopStyleColor` 之间。尺寸每次都从逻辑像素重新计算，不要再调用 `ScaleAllSizes`。

## 颜色

| 选择 | 外观 |
| --- | --- |
| `Light` / `Dark` | 固定浅色或深色。背景、表面、浮层以明度区分。 |
| `System` | 使用应用传入的 `systemDark`。系统主题变化时由宿主更新，无平台依赖。 |
| `Custom` | 以 `systemDark` 选择底色，使用自定 `accent`。也可给固定主题指定强调色。 |
| `HighContrast` | 深色实底、明亮边框、黄色焦点环，忽略自定强调色。材质层应同时停用折射和透明背景。 |

`Design::Apply()` 同时在当前线程记录当前 ImGuiContext 的偏好。`ReducedMotion()`、`HighContrast()` 和 `AccentColor()` 读取最近应用的绑定。切到另一个上下文后重新应用对应的 Design。自绘控件直接取 `design.colors` 里的 `ImU32`。

- `background` 是画布，`surface` 是卡片，`elevated` 是菜单和弹窗，`field` 是输入区。把 `overlay` 画在模态框**下方**，不要用它给文字降透明度。
- `text` / `secondary` / `disabled` 用于正文、说明和不可用项。边界用 `border`，内部分隔线用 `divider`。
- `accent` 用于主按钮填色，按钮文字用 `onAccent`。强调色特别浅或特别暗时，`link` 与 `focus` 会单独修正对比度，不改变主按钮填色。
- `hover`、`pressed`、`selection` 是独立的交互状态。焦点环不等于悬停，键盘导航也要可见。
- `success`、`warning`、`danger`、`info` 需要搭配图标或文字，不能仅靠颜色区分。

```cpp
// 在源文件顶部额外包含 #include <caesarui/components.hpp>。
// 在 ImGui::Begin() 与 End() 之间：
const auto& p = design.colors;
ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(p.secondary), "Workspace");
caesarui::ButtonOptions options;
options.variant = caesarui::ButtonVariant::Primary;
options.reducedMotion = design.motion.normal == 0.f;
if (caesarui::Button("Save", options)) { /* 保存 */ }
```

## 大小、字体与动效

`design.metrics` 已是物理像素。三档密度只改变布局，不缩小文字。

| 100% 缩放 | Compact | Standard | Comfortable |
| --- | ---: | ---: | ---: |
| 控件高度 `controlHeight` | 32 | 38 | 44 |
| 控件圆角 `radius` | 10 | 12 | 14 |
| 卡片圆角 `cardRadius` | 20 | 22 | 24 |
| 控件间距 `gap` | 6 | 8 | 10 |
| 卡片内距 `cardPadding` | 16 | 20 | 24 |

- 自定义偏移用 `design.Px(12)`，会对齐到整像素。普通模式 `hairline` 始终是一个物理像素。
- `design.Type(caesarui::TextRole::Title2)` 返回字号、行高、建议字重。正文 `Body` 为 16/24，二级标题 `Title2` 为 22/28，标注 `Caption` 为 12/16。
- 4K 屏是否清晰取决于字体是否按实际显示尺寸栅格化。先按 DPI 更新 `design.scale`，再用 `design.FontPx(...)` 加载所需字体及中文字符范围。更换 DPI 时在帧外重建字体图集并更新后端字体纹理。不要把小字号纹理拉伸放大，也不要让文字进入玻璃模糊通道。
- `design.motion.quick`、`normal`、`slow` 分别为 105、185、295 毫秒，字段值以**秒**为单位。设置 `reducedMotion = true` 或开启高对比度后，三者为零，直接显示终态，避免除零。

只导出令牌或做无界面测试时调用 `design.Rebuild()`，它不依赖当前 ImGuiContext。若只需改一份指定样式，可调用 `design.Apply(style)`。

