# CaesarUI 0.2 · 液态玻璃设计与桌面适配

[Liquid Glass UI 展示站](https://liquidglass.onemorethink.dev/)和 [bilalgursen/liquid-glass 仓库](https://github.com/bilalgursen/liquid-glass)展示的是同一个 React 项目。前者适合观察视线先落在哪里、按住后什么发生变化、松手后如何收尾。后者可以区分站点排版、组件默认值和示例单独设置的参数。下文按仓库 main 分支分析，网页尺寸按根字号 16 CSS px 换算。CaesarUI 的尺寸用 100% 缩放下的逻辑像素表示，传给绘制接口时换成屏幕像素。

## 先安排视线，再安排材质

展示站把演示控件放在中性的色块中央，颜色集中在控件与它背后的内容里。标题、说明和跳转箭头在演示区下方独占一行。标题换行时，演示区仍可操作。这一布局可在[组件索引源码](https://github.com/bilalgursen/liquid-glass/blob/main/src/site/component-grid.tsx)中看到。桌面网页的普通演示区最小高 420，左右留 24，容器圆角 28。宽屏排为两列，间距 12。标题区左右各留 28，底部留 24。标题 19、半粗、字距收紧 0.02 em，说明 14，右侧圆形入口直径 36。悬停时箭头在 150 ms 内向右移动 2。

CaesarUI 把玻璃折射集中展示在首页风景和材质实验室。下方六个交互样例共用稳定的中性卡片，便于直接比较选中态、悬停态和禁用态。每个样例只放一组相关控件。卡片高 160，列间距 14，按约 262 的最小列宽布置一至三列。底部 40 高的跳转区域与控件分开命中，拖动滑块不会触发翻页。对应实现见 [Gallery::overview](../examples/gallery/gallery.hpp) 和 [ResponsiveGrid](../ui/include/caesarui/patterns.hpp)。

### 字体与间距

参考站用 Cal Sans 400 做展示标题、Geist 做正文、Geist Mono 做代码。大标题的重量来自字形设计，额外加粗会让字腔变小。控件文字 13、说明 12、正文 15、引导语 17、分节标题 22。正文行高约 1.7 倍，导航和控件约 1.5 倍。文档页左侧导航以 32 高的行、约 2 的行间距组织同组条目，组间留约 28。详情标题 40，说明限制在约 60 个拉丁字符宽。[全局字号与配色](https://github.com/bilalgursen/liquid-glass/blob/main/src/styles.css) · [文档页面结构](https://github.com/bilalgursen/liquid-glass/blob/main/src/site/doc-page.tsx)

| 用途 | CaesarUI 的处理 | 原因 |
| --- | --- | --- |
| 中英文混排 | 展厅优先加载 Segoe UI，中文合并微软雅黑，代码使用 Consolas。正文 16，说明 15，强调 17，分节标题 24，首页展示标题 52 | ImGui 图集字号和浏览器 CSS 字号的可见字高有差异。小号中文合并时微调字号与垂直偏移，减少中英文基线错位 |
| 控件与表单 | 紧凑、标准、宽松三档高度分别为 32、38、44，控件间距 6、8、10，卡片内边距 16、20、24 | 密度切换改变留白，正文保持清晰。输入框、按钮、选择器在同一行共用基准高度 |
| 圆角 | 标准输入框 12，弹层 16，卡片 22，胶囊半径随高度变化 | 通过外轮廓辨别层级。滑块与开关用连续圆弧提示可移动方向 |
| 图标与焦点 | 矢量图标按 24 单位坐标绘制，标准可见尺寸约 18。常用控件的焦点环宽 2，向外留 3 | 区分键盘焦点和鼠标悬停。高对比度模式加强轮廓，减少对色差的依赖 |

[Design::Type](../ui/include/caesarui/design.hpp) 提供字号、行高和建议字重。展厅单独建立字体图集，宿主嵌入时需要加载自己的字形与字重。中文文本应以实际字形宽度测量，避免逐字套用拉丁标题的负字距。

## 玻璃分三种画法

参考项目用共享 WebGL2 渲染玻璃，交互和表单行为由网页控件承担。[卡片源码](https://github.com/bilalgursen/liquid-glass/blob/main/src/components/liquid-glass/glass-card.tsx)尤其值得对照。默认卡片圆角 28、模糊参数 3，边缘折射较集中，关掉色散和跟随鼠标的光源，底部使用两层低透明度的宽阴影。文本密集的卡片需要相对平稳的中心区域。

1. **大面积背景折射。** [DX11 材质](../ui/include/ice_glass/dx11.hpp)在有底图的区域采样背景，按圆角边界法线偏移采样位置，边缘弯曲更明显。霜化与反射分开控制。标题、图标和操作层在玻璃之后绘制，避免细笔画一起变形。
2. **小控件的表面光。** [GlassSurface](../ui/include/caesarui/surface.hpp)用 ImDrawList 绘制接触阴影、柔和投影、纵向明暗和方向性边缘反光。只修改本次生成的顶点颜色，保留抗锯齿覆盖率。这条路径无需读取桌面或窗口背景。
3. **局部几何折射。** [Slider 与标尺](../ui/include/caesarui/instruments.hpp)只改变镜片内的轨道和刻度。归一化椭圆半径的平方为 `r²` 时，位移按 `max(0, 1-r²)²` 衰减。边界处位移和斜率同时回零，轨道不会突然折断。数值和命中区域始终跟随逻辑位置。

浅色主题把背景、卡片、输入区分为 `#F4F6FA`、白色、`#EBEFF6`，深色对应 `#0F1219`、`#1A1E28`、`#2B313F`。强调色填充与小字颜色分开计算，主题自选浅色时仍能使用深色按钮文字。对比度计算基于语义色，带有复杂照片的实际合成结果仍需逐场景核对。

## 每个动作给出不同的反馈

网页的导航高亮在约 220 ms 内改变位置和宽度，透明度变化约 150 ms。按压玻璃使用阻尼弹簧，参考参数为角频率 16、阻尼比 0.6。两者分别服务于页面定位与手指施力的感受。[页头源码](https://github.com/bilalgursen/liquid-glass/blob/main/src/site/header.tsx) · [控件物理参数](https://github.com/bilalgursen/liquid-glass/blob/main/src/components/liquid-glass/controls/glass/physics.ts)

CaesarUI 用独立弹簧跟踪悬停、按压和位置，按 ImGui 窗口与控件 ID 保存状态。换向时从当前位移和速度继续。普通按钮按下阶段角频率 42、释放 28，分段镜片拖动 46、归位 29。角频率描述响应速度，不能直接当作毫秒。减少动效时直接到达目标，涉及确认的长按时长保留。

| 参考交互 | CaesarUI 0.2 的桌面取舍 |
| --- | --- |
| [Button](https://liquidglass.onemorethink.dev/docs/button) 的中号高 40，左右各 20，图文间距 8。按住时玻璃向指针轻微鼓起 | [Button](../ui/include/caesarui/components.hpp) 标准高度 38，左右各 16，图文仍隔 8。按住可轻微跟随指针，命中矩形不动，移出释放取消 |
| [Action Button](https://liquidglass.onemorethink.dev/docs/action-button) 的箭头水滴在操作中并入主体。[Button Group](https://liquidglass.onemorethink.dev/docs/button-group) 共用一块玻璃 | [ActionButton 与 ButtonGroup](../ui/include/caesarui/actions.hpp) 分别承担异步状态显示和连续命令。宿主管理忙碌、成功、失败，按钮组用单个 Tab 停靠点和方向键移动焦点 |
| [Tabs](https://liquidglass.onemorethink.dev/docs/tabs) 的中号选项高 32，外沿留 4，镜片跨越文字时选中色随之移动 | `Segmented` 用实色强调当前项，移动时轻微拉伸，文字按镜片覆盖范围切换明暗。拖动预览，松手提交，拖出取消 |
| [Slider](https://liquidglass.onemorethink.dev/docs/slider) 的白色滑块按住后变宽、变透明，速度影响形状 | `Slider` 使用固定的原生抓取区。标准轨道约 9 高，静止滑块约 40 × 22。动效实验室另加可折射刻度与滚动百分数 |
| [Switch](https://liquidglass.onemorethink.dev/docs/switch) 在过轨时膨胀。[Checkbox](https://liquidglass.onemorethink.dev/docs/checkbox) 在静止时仍保留透明盖层 | 开关轨道 48 × 28，标签相隔 12。开关支持轻点和拖动。复选框用两段连续笔画绘制勾号，单选框以内圆表达互斥状态 |
| [Slide to Confirm](https://liquidglass.onemorethink.dev/docs/slide-to-confirm) 让填充稍微落后于滑块，提早松手会回弹 | `SlideToConfirm` 只允许从滑块起拖，到达终点立即触发，超过 90% 时释放也可确认。聚焦后长按空格或回车约 650 ms 可完成同一操作。宿主决定何时解锁 |
| [Input](https://liquidglass.onemorethink.dev/docs/input) 的清除按钮随内容出现。[Search](https://liquidglass.onemorethink.dev/docs/search) 可以展开搜索结果 | 输入、选择、输入法和撤销交给 ImGui。清除按钮在字段内部出现，清空后恢复编辑焦点。错误信息在字段下换行。长列表使用 [SearchableSelect](../ui/include/caesarui/popover.hpp) |
| [Select](https://liquidglass.onemorethink.dev/docs/select) 的面板从触发器伸出，选项依次显现。[Popover](https://liquidglass.onemorethink.dev/docs/popover) 在原操作附近展开 | 短列表按可用空间向上或向下展开，箭头同步旋转，面板与触发器隔 8。每行保留最终位置，动画只裁切外壳、改变行透明度。命令菜单沿用 ImGui 的子菜单与快捷键行为 |
| [Dialog](https://liquidglass.onemorethink.dev/docs/dialog)、[Accordion](https://liquidglass.onemorethink.dev/docs/accordion)、[Toast](https://liquidglass.onemorethink.dev/docs/toast) 分别改变模态层、文档高度和临时通知位置 | 破坏性确认默认聚焦取消。[折叠面板](../ui/include/caesarui/patterns.hpp)根据换行后的文字高度展开，圆角从 12 过渡到 19。通知最多显示三条，悬停暂停，点击关闭 |
| [Date Reel](https://liquidglass.onemorethink.dev/docs/date-reel) 用连续的平面选中带跨越多列，侧面文字沿圆柱投影收窄 | [DateReel](../ui/include/caesarui/date_reel.hpp) 行高 36，拖动后按速度预估落点再吸附。松手即提交落点，动画随后完成。支持中英文日期顺序、24 小时制、闰年、分钟步长与年份边界 |

## 高密度数据单独处理

[DataTable](../ui/include/caesarui/data_table.hpp) 是 CaesarUI 为桌面业务增加的组件。参考站的组件演示区适合单独试用控件，表格用户则需要在同一列快速比较几十行内容。每格都放胶囊、边框或常驻输入框会形成重复的视觉噪声。

表格只在外层使用圆角面板。列内横向留 14，数值可右对齐，状态以色点和文字共同表达。普通行使用文本，超长内容省略并在悬停时显示完整值。进入编辑的单元格才显示输入框，回车或失焦提交有效草稿，Esc 取消。固定表头、按稳定键保存选择、按可视范围提交行，避免排序后把编辑状态带给另一条记录。详见[表格接入](DATA_TABLE.md)及[实际画面](preview/table-zh.png)。

## 验收时看哪些细节

- 在浅色、深色和高对比度主题下切换同一组控件。分别观察普通、悬停、按住、选中、键盘聚焦和禁用状态。选中项在移开鼠标后仍要容易辨认。
- 快速来回切换分段选择，拖动滑块到两端，在滑动确认中途松手。检查命中位置、数值与提交次数。开启减少动效后重复操作。
- 将弹层触发器滚到窗口底边，切换语言与显示密度，检查菜单是否翻转、文本是否截断、日期滚轮是否带动父窗口。
- 在有细线和亮暗交界的底图上拖动镜片。边缘应有连续折射，前景文字保持清晰。关闭光学后端后重复操作，确认控件可读且可用。

网页的 DOM、ARIA、浏览器表单和 WebGL2 合成不随样式自动进入原生应用。这里的键盘行为属于 Dear ImGui 集成，操作系统读屏桥接、目标设备性能和混合 DPI 实机结果需独立验收。已运行的检查见[验证记录](VALIDATION.md)。
