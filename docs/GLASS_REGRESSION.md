# 玻璃回归

Windows Gallery → 实验室 → **玻璃回归**。此页使用内置测试图案，不读取本机壁纸、音乐或账号数据。镜片共用同一份材质参数，只按组件改变尺寸和位置。

| 场景 | 正确结果 |
| --- | --- |
| 播放底栏 | 三张封面延伸进底栏；封面边缘在镜片里偏移，而不是只透出壁纸。 |
| 列表选中态 | 选中行的背景色块能透过镜片；切换内容只影响对应的区域。 |
| 播放队列 | 底层曲库的色条从面板左侧延伸至面板内部，队列标题保持清晰。 |
| 歌词高亮 | 当前歌词在玻璃之后绘制，下一句则在下方玻璃之前绘制，可以透过玻璃读到。 |

先分别切换「壁纸」和「内容」，再用「查看原始背景」对照。将鼠标移到镜片上沿：边缘的图案会变形，平面中心不应跟着动。高对比度保留不透明版，选择「查看原始背景」仍可单独看底层画面。

## 业务组件接入

`GlassSurfaces::Paint(a, b, options)` 只绘制基底，不创建交互项或改变布局。传入物理画面中的矩形，圆角参数仍是逻辑像素。在调用后画文字和控件：

```cpp
#include <caesarui/glass.hpp>

// surfaces 由窗口渲染层提供；不绑定后端也可使用。
surfaces.Paint(min, max, {
    .material = caesarui::CardMaterial::Frosted,
    .backdrop = caesarui::GlassBackdrop::Content,
    .radius = 12.f
});
```

- `Wallpaper` 采样宿主传入的原始背景纹理，不会读取 Windows 壁纸。适合不用透出其它控件的卡片。
- `Content` 采样此刻已绘制在下方的画面。适合选中行、浮层和固定底栏。交互和前景继续由原组件处理。
- 同一个 `CardMaterial` 从同一个材质表解析，不因组件类型产生另一套透明度。强调色、圆角和透明度可按场景独立设置；减少动效时关闭指针折射，保留静态折射。无 DX11 和高对比度走内置备用样式。
- `BeginPopover` / `BeginMenuPopover` 可选接入该接口，不传参数则维持原来的行为。

DX11 宿主使用 `caesarui::dx11::GlassCompositor`（`caesarui/dx11_glass.hpp`）：在构建 ImGui 绘制数据前取得 `BeginFrame` 返回的接口，渲染前 `Bind` 目标和原始背景，渲染完成后 `EndFrame`；重建交换链时 `Reset`。目前按单视口、等比 framebuffer 缩放工作。内容取样按组件裁剪区域复制（含折射与磨砂的边界余量），复用同一个纹理，不进行 GPU 回读。多个自定义镜片如果必须从同一张不变背景采样，可在绘制回调中调用 `DrawContentGroup`。

「固定参考」保留原参数与像素基线。「跟随参数」读取[材质实验室](MATERIALS.md)的应用和局部覆盖，四个场景在文字之前共用一次 Content 快照。可切换材质，或打开右侧属性面板逐项调整。实色跳过快照，备用样式会直接绘制下一句歌词。桌面合成在材质实验室的 Windows 桌面页单独检查。

## 底层取样约定

1. 在原生像素的颜色目标上先画确实属于背景的内容，不要先裁掉希望透过镜片看到的部分。
2. 在渲染阶段调用 `ice_glass::dx11::BackdropSnapshot::Capture(context, composed)`，而不是在创建 ImGui 布局时调用。快照可复用，同尺寸的窗口不会反复分配纹理。支持非 MSAA 的 RGBA8 / BGRA8 UNORM；MSAA 需先解析。输入须与调用方在同一个 D3D11 设备上。
3. 将 `View()`、尺寸和镜片数组传给 `Renderer::Draw`，保持 `drawBackground=false`。同一组镜片从同一份快照取样；不要把已折射的效果作为相邻组件的背景。不同层级如确实要包含更晚画出的组件，再单独做一个明确的取样检查点。
4. 最后绘制文字、图标等前景。在 Dear ImGui 中，前后顺序用绘制回调保证。高对比度或没有 DX11 时由应用提供可读的实色版。

完整示例见 [Gallery 接线](../examples/gallery/platform_win32.cpp) 与 [四场景布局](../examples/gallery/glass_regression.hpp)。

## 回归

```powershell
ctest --test-dir build -R 'caesarui_glass_' --output-on-failure
```

测试用 DX11 WARP 在 100% 和 200% 缩放生成同源快照，检查实际像素，不要求不同设备逐像素达到同一个参考图。它验证原图与折射有区别、壁纸和内容能独立影响对应镜片、当前歌词的前景像素不变、鼠标只改变边缘。截图和采样区域随测试留在 `build/glass-regression-tests/`。另外，组件截图测试会实际打开偏好弹层，对比卡片和选中态，以及无折射的高对比度样式。截图留在 `build/glass-component-tests/`。Android Gallery 暂未包含这一页。
