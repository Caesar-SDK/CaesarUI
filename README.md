# CaesarUI 0.2

CaesarUI 是基于 C++20 和 Dear ImGui 的桌面组件库。基础组件只依赖 ImGui。可选 DX11 光学层为卡片和镜片提供实时背景折射。Windows 组件展厅包含 19 个页面，可以直接操作控件、调整主题和检查数据密度。

[24 秒交互预览](docs/preview/caesarui.mp4) · [浅色首页](docs/preview/overview-light.png) · [可编辑表格](docs/preview/table-zh.png) · [设计分析](docs/LIQUID_GLASS.md) · [组件目录](COMPONENTS.md)

![中文展厅](docs/preview/overview-zh.png)

## 构建展厅

在带有 Windows SDK、CMake 3.22+ 和 Ninja 的 Visual Studio x64 开发终端运行以下命令。项目已带 Dear ImGui 1.91.9，无需额外下载字体和图标。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCAESARUI_GALLERY_OUTPUT_NAME=CaesarUI-Studio
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\CaesarUI-Studio.exe
```

首次配置省略 `CAESARUI_GALLERY_OUTPUT_NAME` 时默认生成 `CaesarUIGallery.exe`。可自行指定并排运行的文件名。展厅使用 Windows 现有的 Segoe UI、Consolas 和微软雅黑。中文显示依赖系统 CJK 字体。展厅只将语言、主题和强调色保存到 `HKCU\Software\CaesarUI\Gallery`。设备和文件使用模拟数据。

- **总览**　拖动风景上的镜片，试用下方六组控件。右上角切换语言、外观和检查器。按 Ctrl+K 搜索，回车进入结果。
- **数据展示**　点击表头排序，拖动列边缘或标题调整宽度和顺序。双击行或选中后按 F2 重命名。按回车提交，Esc 取消。试试[树形表格](docs/preview/tree-zh.png)、[日历与时间线](docs/preview/calendar-zh.png)和[图表](docs/preview/chart-zh.png)。
- **玻璃回归**　分别切换壁纸和内容，检查播放底栏、列表选中态、队列、歌词是否透出了正确的层。[接入与验收](docs/GLASS_REGRESSION.md)
- **材质实验室**　在[同一组按钮和卡片](docs/preview/materials-zh.png)上比较液态玻璃、磨砂玻璃、亚克力与实色。切换到[参数继承](docs/preview/materials-inheritance.png)，分别编辑应用值和右侧局部值。支持复制 C++ 配置。[API、参数表与桌面亚克力接入](docs/MATERIALS.md)
- **Windows 桌面**　在材质实验室选择 Windows 桌面，把展厅移到其他窗口上方，调低「底色占比」观察系统合成。Windows 11 22H2 及以上且启用透明效果时可用，失焦或系统限制时效果可能变实。
- **动效**　在动效实验室拖动标尺并中途反向。在[表单](docs/preview/form-zh.png)检查长列表搜索、文本、步进和日期滚轮。

## 嵌入已有应用

```cmake
set(CAESARUI_BUILD_GALLERY OFF CACHE BOOL "" FORCE)
add_subdirectory(path/to/CaesarUI)
target_link_libraries(your_app PRIVATE CaesarUI::UI)
```

已有名为 `imgui` 的目标时可设置 `CAESARUI_BUNDLED_IMGUI=OFF`。使用同一份 ImGui 和编译配置。对 MSVC 的 C++ 编译单元，`CaesarUI::UI` 会传递 `/utf-8`。使用本地代码页的旧工程应留意源文件编码。无需测试目标时在配置阶段传入 `-DBUILD_TESTING=OFF`。需要 DX11 光学层时使用 `CaesarUI::DX11`，后端合成顺序参考 [platform_win32.cpp](examples/gallery/platform_win32.cpp)。从旧版升级后请完整重编译，光学相关结构体增加了字段。

```cpp
#include <caesarui/caesarui.hpp>

struct Settings {
    caesarui::Design design;
    bool enabled = true;
    std::string name;

    // 创建 ImGuiContext 后调用。主题、字体 DPI 或当前 context 变化时重新应用。
    void configure(float scale) {
        design.scale = scale;
        design.mode = caesarui::ThemeMode::Dark;
        design.Apply();
    }

    // 每帧在 ImGui::NewFrame() 和 ImGui::Render() 之间调用。
    bool draw() {
        bool save = false;
        if (ImGui::Begin("Settings")) {
            caesarui::InputText("Name", name, {.width = -1, .clearable = true});
            caesarui::Switch("Enabled", enabled);
            save = caesarui::Button("Apply", {.variant = caesarui::ButtonVariant::Primary});
        }
        ImGui::End();
        return save;
    }
};
```

## 数据表格

[DataTable 接入示例与事件约定](docs/DATA_TABLE.md) · [浅色表格](docs/preview/table-light.png) · [集成代码](examples/gallery/data_pages.hpp)

![可编辑表格](docs/preview/table-zh.png)

## 范围与验收

[主题和尺寸](docs/DESIGN.md) · [验证与性能](docs/VALIDATION.md) · [第三方依赖](docs/THIRD_PARTY.md) · [待办与发布检查](ROADMAP.md)

当前实测环境是 Windows x64、MSVC 和 D3D11。图表、文件管理、设备列表等页面是组合示例。请按[组件目录](COMPONENTS.md)判断可独立调用的接口。高对比度和减少动效已接入，读屏桥接、混合 DPI 多屏与长时间资源占用仍需在目标产品中验收。

## Android gallery

The [Android NDK gallery](examples/android/README.md) runs the same 19 C++ / Dear ImGui pages as Windows, packaged only for arm64-v8a. The OpenGL ES 3 renderer uses the shared material and refraction math; Android supplies touch, the input method, and optional tilt. Windows desktop composition remains Windows-only.
