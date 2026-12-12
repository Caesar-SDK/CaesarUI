# 验证报告 · CaesarUI 0.2

环境为 Windows x64、MSVC 19.43、Dear ImGui 1.91.9。主要使用 NVIDIA GeForce RTX 5070 Ti 和 D3D11。软件设备另跑 WARP 像素测试及展厅首页。

| 构建配置 | 结果 | 覆盖范围 |
| --- | --- | --- |
| Release，开启展厅 | 9/9 | 样式、基础控件、操作、滑块与选择器、日期滚轮、布局与浮层、数据表格、DX11、展厅 |
| Debug，开启展厅 | 9/9 | 同一组测试，开启调试断言 |
| Release，关闭展厅 | 8/8 | 独立配置，保留 Windows DX11 测试 |

- 单独创建使用 `add_subdirectory` 和 `CaesarUI::UI` 的宿主，直接编译 README 与 [DataTable 文档](DATA_TABLE.md)的 C++ 片段。关闭展厅和测试，仅链接基础库，在无窗口的 ImGui 上下文执行 12 帧。MSVC 通过接口目标接收 `/utf-8`，进程正常退出。
- [表格交互](../tests/data_table_test.cpp)使用 10,000 条记录，检查跨列单击、稳定行键、双击、F2、输入中文、回车及失焦提交、Esc 和空名称取消、排序、滚动、视口外编辑取消、禁用状态、窄屏横滚和 200% 高对比。手工复看[中文表格](preview/table-zh.png)与[浅色表格](preview/table-light.png)。
- [展厅集成](../tests/gallery_test.cpp)用真实 ImGui 事件操作首页链接、检查器、主题和 Ctrl+K 搜索。三组主题、语言、密度与窗口宽度组合巡检 18 个页面以及 7 个数据子页和 10 个图表子页，检查几何坐标有限、高对比和关闭光学时不提交镜片。另用真实 D3D11 运行 100% 英文与 125% 中文全页巡检。没有对所有帧做逐像素基准比对。
- [交互预览](preview/caesarui.mp4)由本地程序向 ImGui 注入固定输入并编码 DX11 渲染帧。1280 × 790，60 帧/秒，1,420 帧，约 23.7 秒。播放帧率不能用于推断硬件吞吐量。

## 0.2 本机采样

客户区 2560 × 1580，200% 缩放。隐藏窗口预热 30 帧，各页面记录 121 份 CPU 提交耗时、30 份 GPU 查询。结果单位为毫秒，已四舍五入。未计入 Present、显示器刷新或端到端输入延迟。

| 页面 | CPU P50 / P95 | GPU P50 / P95 |
| --- | ---: | ---: |
| 总览 | 0.215 / 0.340 | 0.048 / 0.049 |
| 数据展示，512 条 | 0.192 / 0.305 | 0.047 / 0.048 |
| 材质实验室 | 0.202 / 0.314 | 0.038 / 0.040 |
| 性能测试，10 万行虚拟表格 | 0.184 / 0.292 | 0.048 / 0.049 |

在项目目录使用 PowerShell 复测，截图位置使用尚未占用的路径以保留已有基线。最后的页面编号 7 表示数据展示，可再附加子页 0 至 6。基准模式最后的文本文件记录原始计时。

```powershell
ctest --test-dir build --output-on-failure
.\build\CaesarUI-Studio.exe --zh-smoke table.bmp table-end.bmp 125 7
.\build\CaesarUI-Studio.exe --zh-smoke tree.bmp tree-end.bmp 100 7 2
.\build\CaesarUI-Studio.exe --bench data.bmp metrics.txt 200 7
```

仍需在目标环境验证混合 DPI 双屏拖动、不同显卡与非 Windows 后端、读屏和辅助技术、真实输入法组合输入、长期显存及内存占用。以下保留早期版本的历史记录。

---

## 历史记录 · CaesarUI 0.1 视觉基准

Windows x64，MSVC 19.43，Release；硬件路径为 NVIDIA GeForce RTX 5070 Ti，软件验证使用 D3D11 WARP。

- CTest 3/3：主题/弹簧和绘制核心，真实 ImGui 控件事件，D3D11 WARP 像素及状态。
- 真实 Gallery 启动并巡检 18 个页面的基础画面。数据、图表、压力测试子场景另覆盖 500 帧；四个业务示例（设置、设备、文件、通知）另覆盖 196 个有断言的 ImGui 帧。文件和设备页面使用模拟数据，桌面的原生选择框仅在用户操作时打开。
- 逐张看了深色首页、浅色首页、材质页。浅色标签对比度和投影经过一轮修正，文字在玻璃合成之后绘制。
- 实际捕获六档客户区物理像素：100% 1280×790；125% 1600×988；150% 1920×1185；175% 2240×1383；200% 2560×1580；250% 3200×1975。窗口声明 Per-Monitor V2；混合 DPI 双屏拖动尚未实机验证。

## 本机测量

200% 客户区，2560×1580。隐藏窗口 30 帧预热后测 121 个 CPU 帧，D3D11 查询环采到 30 个 GPU 帧；未计 Present、屏幕刷新节奏或全系统帧延迟，不据此声称 60/120 FPS 目标达成。

| 页面 | CPU P50 / P95（ms） | GPU P50 / P95（ms） |
| --- | ---: | ---: |
| Overview | 0.188 / 0.304 | 0.037 / 0.037 |
| Material Lab | 0.215 / 0.340 | 0.031 / 0.031 |
| Performance 默认场景 | 0.182 / 0.277 | 0.027 / 0.027 |

可复测：`CaesarUIGallery.exe --bench output.bmp metrics.txt 200 9`。页面索引 `0` = Overview、`9` = Material Lab、`13` = Performance。`--sweep output.bmp unused.bmp 125` 走一遍所有页面。

本次未进行长时间显存/内存增长测量、低端 GPU/多显示器对比、不同刷新率整套基准或无障碍审计。当前压力场景的功能演示不等于每个压力档的长期性能通过。

## 中英文与配色回归

- 中英文各巡检 18 页，并在同一窗口内从英文切换到中文。默认跟随 Windows，也可在右上角手动选，选择存于当前 Windows 用户。
- 左侧标签水平、垂直居中，统一行高和内边距；分组标题保持靠左。
- 在同一进程切换日落配色，确认底图和玻璃卡片两处读回像素确实变化。高对比度保留固定配色。截图位于 build/bilingual-validation。


### Motion and list polish

- Gallery integration exercises theme and sidebar intermediate and settled states, including reduced motion.
- Windows Release: all nine CTests pass. Native DX11 smoke coverage includes the Chinese language dropdown, theme motion and Chinese page sweep at 200% DPI (2560×1580).

- Additional light-theme DX11 checks at 200% DPI cover table header hover, slider hold and the Actions popup. Patterns integration also checks nested menu selection and dismissal.
