# CaesarUI 安卓组件展厅

它和 Windows 展厅使用相同的 18 个页面分类、配色思路和交互动效，但控件按手机重新安排。手机用目录和搜索，宽屏会显示侧栏。中英文都能切换，主题和收藏留在本机。

这是独立应用（包名 `dev.caesarui.gallery`），不需要联网，也不会替换 CaesarPlay。示例里的文件与设备列表是本机演示数据；系统文件选择页只展示选中文件的名称。

## 本地安装和编译

- APK：项目根目录的 `build/android/CaesarUIGallery.apk`。
- 支持安装到 Android 8.0（API 26）及以上。需要 JDK 17、Android SDK 35、Build Tools 35.0.0 来构建。
- Windows 上从项目根目录运行：

```powershell
.\examples\android\build.ps1 -Sdk D:\envs\android_sdk
```

脚本也识别 `ANDROID_HOME` 和 `JAVA_HOME`。安装时可用系统安装器，或在已经授权 USB 调试的设备上运行 `adb install -r build/android/CaesarUIGallery.apk`。开发签名固定留在当前电脑，重复构建不会换签名。

## 这版的边界

具体差异见 [与 Windows 逐页对照](PARITY.md)。

- 普通输入框、密码框、菜单、触摸和文件选择走安卓原生组件；组件皮肤和 Windows 同风格，不是把 Windows 的 ImGui 窗口缩小搬过去。
- 玻璃采用透明叠层、渐变和高光。Android 13 及以上在首页和材质实验室用着色器对同一张场景图做实时折射，旧系统保留普通镜片效果。通用卡片也采样统一的展厅底图，在 Android 13+ 上实时做边缘折射与雾面处理。反光朝向底图光源，触摸时随触点移动；松手后回到环境光，减少动效时直接回落。不会模糊原生文字或输入控件，也不会采集系统桌面和其他应用。
- 可运行 examples/android/smoke.ps1 -Serial <设备序列号>，在真机上检查 18 页、原生输入控件和实时搜索。中文候选提交、横屏、TalkBack、触摸细节还需手动回归。
