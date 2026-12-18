<div align="center">

# CaesarUI

**现代 C++20 · Dear ImGui 液态玻璃原生组件库**

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)
![Platform: Windows x64 | Android](https://img.shields.io/badge/Platform-Windows%20x64%20%7C%20Android-0078D6.svg)

Header-only 核心 · 实时光学折射 · 解析弹簧动效 · 10 万行亚毫秒虚拟表格

[组件目录](COMPONENTS.md) · [材质与桌面合成](docs/MATERIALS.md) · [液态玻璃设计](docs/LIQUID_GLASS.md) · [数据表格](docs/DATA_TABLE.md) · [性能与验证](docs/VALIDATION.md) · [路线图](ROADMAP.md)

</div>

---

![CaesarUI 中文展厅](docs/preview/overview-zh.png)

## 核心特性

- **轻量零重型运行时**：纯 C++20 Header-only 核心（`CaesarUI::UI`），基础组件仅依赖 Dear ImGui（仓库内置 1.91.9），可零入侵嵌入现有 ImGui 应用。
- **三层光学材质体系**：
  - **硬件背景折射**（`CaesarUI::DX11` / Android OpenGL ES 3）：基于圆角 SDF 与多环交错采样实现**液态玻璃 / 磨砂 / 亚克力 / 实色**实时背景折射，前景文字在合成后渲染，高分屏下锐利清晰。
  - **零抓帧表面光**（`GlassSurface`）：直接通过 `ImDrawList` 绘制柔和投影、接触阴影与方向高光，不增加 Render Pass。
  - **Windows 11 桌面合成**：支持 Windows 11 22H2+ 系统级桌面亚克力透窗。
- **亚毫秒级性能**：2560×1580（200% DPI）下总览页 CPU P50 仅 **0.215 ms**、GPU P50 仅 **0.048 ms**；10 万行虚拟滚动表格保持亚毫秒提交。
- **开箱即用的 19 页交互展厅**：覆盖核心控件、可编辑数据表格、树形表、日历时间线、图表、材质实验室、动效标尺与玻璃层回归检查，支持中英文、深浅色、高对比度与多档 DPI。

---

## 视觉与交互预览

### 浅色主题 & 材质实验室
| 浅色展厅总览 | 四材质对比（液态 / 磨砂 / 亚克力 / 实色） |
| :---: | :---: |
| ![浅色展厅](docs/preview/overview-light.png) | ![材质实验室](docs/preview/materials-zh.png) |

### 数据展示（可编辑表格 · 树形表格 · 日历与图表）
| 10 万行可编辑表格 | 树形表格 |
| :---: | :---: |
| ![可编辑表格](docs/preview/table-zh.png) | ![树形表格](docs/preview/tree-zh.png) |

| 日历与时间线 | 图表组件 |
| :---: | :---: |
| ![日历与时间线](docs/preview/calendar-zh.png) | ![图表组件](docs/preview/chart-zh.png) |

> 更多预览：[24 秒 60fps 交互演示视频](docs/preview/caesarui.mp4) · [参数继承示例](docs/preview/materials-inheritance.png) · [浅色表格](docs/preview/table-light.png) · [表单控件](docs/preview/form-zh.png)

---

## 快速构建展厅

### 环境要求
- Windows 10 / 11 (x64)
- Visual Studio 2022（MSVC C++20）
- CMake 3.22+、Ninja

### 编译与运行
在 Visual Studio x64 开发者命令行下执行（已内置 Dear ImGui 1.91.9，无需额外下载字体或图标）：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\CaesarUIGallery.exe
```

---

## 嵌入已有应用

### CMake 集成
```cmake
set(CAESARUI_BUILD_GALLERY OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(path/to/CaesarUI)

# 仅使用基础组件（跨平台，无 DX11 依赖）
target_link_libraries(your_app PRIVATE CaesarUI::UI)

# 或启用 Windows DX11 光学折射层
target_link_libraries(your_app PRIVATE CaesarUI::DX11)
```

> 若宿主工程已有 `imgui` 目标，可传入 `-DCAESARUI_BUNDLED_IMGUI=OFF` 复用同一份 ImGui。

### 最小代码示例
```cpp
#include <caesarui/caesarui.hpp>

struct Settings {
    caesarui::Design design;
    bool enabled = true;
    std::string name;

    void configure(float scale) {
        design.scale = scale;
        design.mode = caesarui::ThemeMode::Dark;
        design.Apply();
    }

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

---

## 跨平台展厅（Android）

[Android NDK 展厅](examples/android/README.md) 共享同一套 19 页 C++ / Dear ImGui 界面与材质折射数学模型（OpenGL ES 3，面向 `arm64-v8a`），原生适配触控、输入法与可选倾斜光效。

---

## 实际应用

- **[CaesarMusic](https://github.com/Caesar-SDK/CaesarMusic)** — 基于 CaesarUI 构建的轻量级 Windows 原生液态玻璃音乐播放器。

---

## 延伸文档

- [组件目录与 API 范围](COMPONENTS.md)
- [液态玻璃光学原理](docs/LIQUID_GLASS.md)
- [材质系统与 Windows 桌面亚克力](docs/MATERIALS.md)
- [DataTable 接入与事件约定](docs/DATA_TABLE.md)
- [主题、尺寸与设计规范](docs/DESIGN.md)
- [验证报告与性能采样](docs/VALIDATION.md)
- [第三方依赖说明](docs/THIRD_PARTY.md)

---

## 开源协议

本项目采用 **[MIT License](LICENSE)** 开源。
