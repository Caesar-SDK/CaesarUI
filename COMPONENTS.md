# CaesarUI 0.2 组件清单

接入时链接 `CaesarUI::UI`，包含 [caesarui.hpp](ui/include/caesarui/caesarui.hpp) 或按需包含下表中的头文件。可复用接口位于 `caesarui` 命名空间。表中列出代码范围，实测结果见[验证报告](docs/VALIDATION.md)。

## 可复用接口

| 类别 | 入口 | 功能与边界 |
| --- | --- | --- |
| 主题与尺寸 | [Design](ui/include/caesarui/design.hpp) | 明暗、跟随系统、高对比、自定义强调色，三档密度，字体角色、间距与减少动效。宿主提供字体和系统主题信息 |
| 玻璃表面 | [GlassSurface](ui/include/caesarui/surface.hpp) | 通过 ImDrawList 绘制渐变、高光、轮廓与阴影，适合按钮、轨道和小浮层 |
| 共享材质 | [MaterialTable、SurfaceStyle](ui/include/caesarui/materials.hpp) | 四个预设，按字段继承。Button、draw_card、interactive_card、BeginPopover 和 BeginMenuPopover 共用[表面绘制入口](ui/include/caesarui/glass.hpp)。[接入示例](docs/MATERIALS.md) |
| 背景来源 | [GlassCompositor](ui/include/caesarui/dx11_glass.hpp)、[DesktopAcrylic](ui/include/caesarui/win32_acrylic.hpp) | DX11 读取原始背景或已绘制内容。Windows 桌面亚克力使用系统合成。支持高对比度和无后端备用样式。[玻璃回归](docs/GLASS_REGRESSION.md) |
| 卡片 | [draw_card、interactive_card](ui/include/caesarui/card.hpp) | 实色、半透明、磨砂、液态、亚克力、浮起六种材质。可选 [DX11](ui/include/ice_glass/dx11.hpp) 背景折射，重叠镜片共享同一底图 |
| 基础按钮 | [Button](ui/include/caesarui/components.hpp) | 普通、主、次、描边、透明、文字、危险七种样式。支持三档尺寸、图标、禁用、加载、全宽与按压拖动 |
| 图标 | [DrawIcon、IconButton](ui/include/caesarui/icons.hpp) | 矢量线条图标、提示文字、选中态。无需额外图标字体 |
| 异步操作 | [ActionButton](ui/include/caesarui/actions.hpp) | 箭头合入按钮，支持进行中、成功、失败重试。宿主执行任务并更新状态 |
| 按钮组 | [ButtonGroup](ui/include/caesarui/actions.hpp) | 横排或竖排，共用一个 Tab 焦点。方向键、Home、End 跳过禁用项，返回触发项索引 |
| 状态和筛选 | [Badge](ui/include/caesarui/components.hpp)、[Chip](ui/include/caesarui/patterns.hpp) | 静态徽标有五种语义色，可选状态点。筛选标签由调用方保存选中状态 |
| 文本输入 | [InputText、SearchInput](ui/include/caesarui/components.hpp) | UTF-8 单行编辑、密码显隐、只读、禁用、提示与错误信息、清除后恢复焦点 |
| 布尔与单选 | [Switch、Checkbox、RadioButton](ui/include/caesarui/components.hpp) | 开关支持点击及拖动，复选框和单选按钮支持键盘激活 |
| 数值输入 | [Slider](ui/include/caesarui/instruments.hpp)、[Stepper](ui/include/caesarui/patterns.hpp) | 水平单值滑块，整数步进器支持边界与步长 |
| 分段与下拉 | [Segmented、Select](ui/include/caesarui/instruments.hpp) | 分段拖动预览、短列表单选。标签页内容由宿主绘制 |
| 可搜索下拉 | [SearchableSelect](ui/include/caesarui/popover.hpp) | 保留原始索引、上下键选项、空结果提示。ASCII 忽略大小写，其他 UTF-8 文本按原文匹配 |
| 日期与时间 | [DateReel](ui/include/caesarui/date_reel.hpp) | 日期、时间或组合滚轮，支持中英文顺序、闰年、分钟步长。使用本地日期时间，不转换时区 |
| 响应式布局 | [ResponsiveGrid、Accordion](ui/include/caesarui/patterns.hpp) | 等宽网格计算列数、单元位置和总高。折叠行支持自动换行的纯文本详情 |
| 浮层 | [BeginPopover、EndPopover](ui/include/caesarui/popover.hpp) | 紧跟触发控件，按上下可用空间定位。仅在 `BeginPopover` 返回真时配对调用 `EndPopover` |
| 确认与取消 | [OpenDialog、ConfirmDialog](ui/include/caesarui/components.hpp)、[SlideToConfirm](ui/include/caesarui/instruments.hpp) | 危险操作对话框默认取消。滑动确认也可长按空格或回车，提前松开可取消 |
| 通知与进度 | [ToastQueue、CircularProgress](ui/include/caesarui/patterns.hpp) | 队列最多显示三条，悬停暂停、点击关闭。环形进度使用 0 到 1 的比例 |
| 数据表格 | [DataTable](ui/include/caesarui/data_table.hpp) | 虚拟滚动、整行选择、单元格对齐与状态展示。双击或按 F2 重命名，Esc 取消。宿主按返回的排序条件更新行索引 |

**通知窗口层级**　每帧绘制完主窗口后调用一次 `ToastQueue::Draw()`。铺满视口的主窗口建议设置 `ImGuiWindowFlags_NoBringToFrontOnFocus`，避免焦点恢复时遮挡复用的通知窗口。多窗口宿主应单独检查遮挡与点击行为。

## 展厅示例

下列功能通过展厅页面或原生 Dear ImGui 控件组合呈现，复用时需要查看对应页面的代码。

| 页面 | 示例范围 |
| --- | --- |
| [导航、布局与反馈](examples/gallery/gallery.hpp) | 可折叠侧栏、顶部搜索与快捷键提示、检查器、可关闭或重排的标签页、多级菜单、树形导航、分栏、滚动区、分组、分隔线、提示框和线性进度 |
| [数据展示](examples/gallery/data_pages.hpp) | 筛选、虚拟列表、树形表格、日历与时间线、图片轮播和预览、日志、简易 Markdown 展示、空状态和骨架屏 |
| [图表](examples/gallery/data_pages.hpp) | 面积图、折线图、柱状图、饼图、环形图、仪表盘、热力图、波形图、迷你趋势图和实时帧耗时曲线 |
| [桌面工具](examples/gallery/platform_win32.cpp) | Win32 窗口缩放、DPI 与字体重建、原生文件选择、关于窗口、性能测量 |
| [业务模板](examples/gallery/template_pages.hpp) | 设置、设备卡片与列表、连接状态、文件管理、通知中心。设备、文件和通知使用模拟数据 |

## 待补齐

| 原需求类别 | 主要缺口 |
| --- | --- |
| 4.1 基础 | 分裂按钮、悬浮操作按钮、独立链接、头像与头像组 |
| 4.2 输入 | 多行与组合输入、验证码、自动补全、三态复选、多选与级联、范围和垂直滑块、旋钮、评分、日期范围、文件夹选择、拖放、快捷键和标签录入 |
| 4.3 导航 | 通用菜单栏、右键菜单、面包屑、分页、步骤条、命令面板、悬浮工具栏和停靠栏 |
| 4.4 布局 | 通用横纵堆叠、弹性布局、分隔拖动条、停靠布局、属性编辑面板 |
| 4.5 数据 | 通用列表与树、任意单元格编辑、描述列表、统计卡片、键值展示和独立预览器 |
| 4.6 反馈 | 带操作的通知、警告横幅、通用表单对话框、抽屉、底部面板、加载遮罩、不确定进度、结果页和分步引导 |
| 4.7 图表 | 从展厅拆出独立数据接口，补全坐标轴、空数据、交互和性能测试 |
| 4.8 桌面 | 自定义标题栏、窗口控制、托盘、更新提示、欢迎与启动页面 |
| 4.9 业务 | 网络质量、视频视图与控制、缩放画布、图片标注、任务与下载队列、连接码、二维码、活动记录 |

实施顺序见[路线图](ROADMAP.md)。

### DateReel selection lens

The glass selection band has an uncolored clear center by default.
Set DateReelOptions::selectionTint only if this wheel needs an explicit tint. Solid and
high-contrast styles keep their opaque selection band. The pressed band grows
and refracts the glyphs crossing its rim while the centre stays sharp. A vertical
drag previews discrete detents; release commits once without inertia.