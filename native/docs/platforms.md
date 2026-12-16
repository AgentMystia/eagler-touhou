# 平台启动与原生边界

启动器共用 `lib/main.dart`、账号、导航与作品目录。当前游戏宿主覆盖 Windows、Linux 和 Android。其他平台仅列工程准备情况。

桌面程序从启动器旁的 `native-runtime/<产品>/bin` 载入，联机包另核对房间版本。Android 从同一 App 的独立进程加载。[运行库清单](../../common/android/assets/android-runtimes.json)默认只选 th10，完整构建可选 th08、th09、th10、th10mp、th11、th12、th15。th09 的单人和对战共用一库，th10 的单人和合作分库。[验收明细](../../docs/architecture/native-platforms-details.md)

以下记录区分构建、启动器交接和游戏内验证。独立运行录像只覆盖该游戏宿主。测试包的内容和设备覆盖范围随构建而变，公开发布以发布页为准。

桌面房间传输目标在安装时提供 `bin/native-room.json`，由运行包文件清单校验。`webRtc: false` 表示玩家只能加入两席原生 UDP 对局。启动器在准备、席位变动和开局时核对玩家，冲突时撤销准备并保留座位。观战独立走观战流。旧包未声明时由宿主协商并检查。变更构建开关后需重新安装和封包，同步更新启动器。不能根据作品编号或是否带有 WebRTC 动态库判断游戏传输能力。

联机作品在 `eagler_configure_native_identity` 选择已验的 `PROTOCOL` 修订号。产品目录的 `multiplayer.nativeProtocols` 记录每次修订的基准代际。安装收据随程序哈希声明修订号，打包与验包从基准推导 `compatibility.generation` 和 `buildWords`。文件清单与包代际仍按每份成品验证。th09 使用前三个构建字，th10mp 的 Adonis 和挑战模式使用四个。未声明修订且无显式参照的包沿用自身代际。显式 Web 参照须核对冻结程序。

修改确定性逻辑、输入编码、握手或录像语义后，先移除目标的旧修订声明，用新基准实测。确认兼容再沿用旧修订，行为不兼容则追加新修订并保留旧映射。新增平台或更换传输实现时也要复验开局和确认帧。

| 编号 | 平台 | 工程与本地验证 | 尚需验收 |
| --- | --- | --- | --- |
| PLAT-01 | Windows | x64 本地包通过 Flutter 启动服务打开 th08、th09、th10、th11 单人窗口并正常返回。th09、th10mp 已验本机双人开局、发言及异常回房。 | 最新跨网实战和设备音频另验。[窗口验收](library.md#桌面窗口) |
| PLAT-02 | macOS | 官方 Runner、macOS 12 起的工程配置、联网和用户选取文件读写权限、项目图标。会话使用本应用的系统钥匙串。 | 在 Mac 编译、登录恢复、文件选择、窗口按钮、输入法、签名与公证。 |
| PLAT-03 | Linux | Debian 13 x64 的 Flutter 发布版在 Xvfb 下冷启动，发现 th10-mp 运行库。账号页断网时可重试并返回大厅。 | 继续验证在线登录、文件选择、启动器进入游戏、音频与回房，并在实体桌面复测。 |
| PLAT-04 | iOS | 官方 Runner 与 SceneDelegate、iOS 15 起的工程配置、钥匙串权限和 `touhouonline` 链接、项目图标。 | 在 Mac 编译，iPhone/iPad 的冷启动、返回手势、安全区、旋转、键盘和系统选择器。 |
| PLAT-05 | Android 与 Chromebook | arm64-v8a、x86_64 七库测试包通过签名、16 KiB 对齐与房间身份检查。Android 11 已验证 th11 导入、进入一面、切后台恢复和退出。 | 重新构建后复核两种 ABI，补齐实体设备帧时、手势、音频与联机验证。Chromebook 的 Linux 容器按 Linux 验收。 |
| PLAT-06 | 鸿蒙 | 暂缓独立平台接入。 | 需要恢复此平台工作时，先核对 Flutter 发行版和所有原生插件。 |

### 本地测试范围

- **Windows x64**。th16 安装目录预置同名、同长度、同时间戳的错误文件后重新安装。入口和 19 个 DLL 的哈希均与干净安装一致。运行演示录像时，这 20 个模块都从安装目录加载。
- **Linux x64**。Flutter 3.50.3 与 WPE 2.48.3 的离线测试覆盖两次冷启动。另从独立安装目录运行 th13 的 Lunatic 和 Extra 录像，两份终分匹配。该构建未在 Flutter 目录开放 th13。
- **Android x86_64**。API 37 模拟器使用 16 KiB 页和 SwiftShader。七库测试包（SHA-256 前缀 `2bfc82cbe5`）中，th08、th10、th11、th12、th15 通过 Flutter 选取数据并进入一面，th09 复用已导入数据进入一面。后续测试包（`d68c971778`）复验 th11 和 th15，其中 th15 从中断存档恢复。上述测试未覆盖 th10mp 实际对局或 arm64-v8a 安装。

macOS、Linux 与 iOS 目录来自 Flutter 3.50.1 官方模板，初次接入时只核对了工程配置与 Dart 回归。[添加桌面平台](https://docs.flutter.dev/platform-integration/desktop#add-desktop-support-to-an-existing-flutter-app)

[初次平台配置记录](evidence/platform-configuration.json)校验了 Apple 属性文件、三个 iOS 应用签名配置、最低系统版本、地址协议、Linux 桌面入口和 35 个图标条目。其依赖对照反映当时的图标生成器接入；当前版本以 pubspec.lock 为准。这些静态检查不代表系统权限、签名或原生插件已运行通过。

## 系统配置

macOS 调试和发布均启用 `network.client` 与 `files.user-selected.read-write`，分别供账号、资源和联机请求，以及用户选取的导入与导出文件使用。调试配置沿用 Flutter 的 JIT 与调试网络权限。[Flutter 沙盒说明](https://docs.flutter.dev/platform-integration/macos/building#entitlements-and-the-app-sandbox)

账号会话通过 `flutter_secure_storage` 进入系统安全存储。macOS 使用本应用独立的 Keychain，按插件手册设置 `usesDataProtectionKeychain: false`，不启用跨应用钥匙串共享。iOS 的三个应用构建配置指向 `Runner.entitlements`。签名和系统提示须在 Apple 设备验收。[插件配置](https://pub.dev/packages/flutter_secure_storage_darwin)

iOS 注册与 Android 相同的 `touhouonline` 地址，由现有导航解析作品和邀请。自定义地址声明不等于网站 HTTPS 关联，后者还需要网站及应用签名配套。Linux 桌面入口将链接作为启动参数交给同一入口。[作品链接](library.md#作品链接)

图标源文件为 `assets/app-icon.png`，复制自网页项目图标。`dart run flutter_launcher_icons` 按配置生成 iOS 和 macOS 图标，iOS 使用浅色基底去除透明通道。Windows 和 Android 图标不由此配置覆盖，Linux 安装同一 PNG。[Flutter Launcher Icons](https://pub.dev/packages/flutter_launcher_icons)

## 对应平台构建

先在目标系统配置 Flutter，再运行 `flutter pub get`。以下命令在项目的 `native/` 目录执行。

| 系统 | 命令 | 产物与限制 |
| --- | --- | --- |
| Windows | `flutter build windows --release` | 启动器在 `build/windows/x64/runner/Release/`。含游戏运行库的分发包按下方命令生成。 |
| macOS | `flutter build macos --release` | 由 Xcode 工具链生成 `.app`，分发前另做签名和公证。 |
| Linux | `flutter build linux --release` | 分发整个 `build/linux/<架构>/release/bundle/`，包括桌面入口、图标和库。 |
| iOS | `flutter build ios --release --no-codesign` | 仅用于 Mac 上编译检查；安装和发布需要 Xcode 签名。 |

Windows 分发时，先完成[各作品的 Release 构建](../../docs/adaptation/build.md#原生构建)，再从 `native` 目录运行打包工具。以下示例假设四个 CMake 构建目录都在 `F:/build` 下。

```powershell
flutter build windows --release
node tools/package-windows.mjs build/windows/x64/runner/Release build/windows/x64/TouhouOnline th12=F:/build/th12 th12mp=F:/build/th12-mp th15=F:/build/th15 th15mp=F:/build/th15-mp
```

按需选择 `产品编号=构建目录`，输出目录须为新路径。工具读取启动器内的作品目录，安装每个目标的 `NativeRuntime` 组件，核对架构及已有的安装收据，并为联机目标生成房间版本信息。th09 单人与多人共用一个包，打包时 `th09=` 与 `th09mp=` 二选一。分发整个输出目录。原版数据由玩家在启动器内导入。TH15 单人和联机的桌面窗口均可拖动边框调整尺寸，按 Alt+Enter 切换全屏。

Linux 除 Flutter 的 GTK、Clang、CMake、Ninja 与 pkg-config 开发环境外，当前插件还需要 libsecret 和 GStreamer 的开发库。运行时需要可用的系统钥匙串服务与相应音频库，发行版打包时应按插件当前手册核对。[安全存储](https://pub.dev/packages/flutter_secure_storage_linux) | [音频](https://pub.dev/packages/audioplayers_linux)

Windows 构建应用内账号网页还需要将 [NuGet CLI](https://learn.microsoft.com/en-us/nuget/install-nuget-client-tools?tabs=windows#nugetexe-cli) 所在目录加入构建进程的 PATH。运行环境需要 WebView2 Runtime，容器启动时检查可用版本，并将浏览器数据写入应用支持目录。[InAppWebView Windows 配置](https://inappwebview.dev/docs/intro#setup-windows)

当前锁定 InAppWebView 6.2.0-beta.3 及其官方 Linux 实现 0.1.0-beta.1，采用完整官方预发布依赖组。Linux 容器与其他平台共用账号入口、Cookie 和返回逻辑，已生成原生及 Dart 注册。WPE WebKit 2.54 起将 `WPE_SETTING_DISABLE_ANIMATIONS` 更名为 `WPE_SETTING_REDUCED_MOTION`；Linux 构建通过 `wpe_settings_compat` 强制包含兼容头，Pub 缓存保持原文件。[官方 Linux 包](https://pub.dev/packages/flutter_inappwebview_linux)

配置时还会用插件选中的 WPE WebKit 开发包编译并链接探测 `webkit_web_view_get_theme_color`。Debian 13 的 WPE WebKit 2.48.3 缺少该接口，此时仅该插件的页面主题色查询返回空值。提供该接口的系统继续读取网页主题色。更换系统库后需要重新运行 CMake 配置。

`flutter_webrtc` 1.6.3 在 Linux 上写入仅供 Windows 读取的宿主 messenger 全局变量。Clang `-Werror` 会将其判为 `unused-but-set-global`。Linux 构建通过 `webrtc_unused_messenger_compat` 对该插件关闭该诊断，Pub 缓存保持原文件。[flutter_webrtc](https://pub.dev/packages/flutter_webrtc)

Flutter 3.50.3 的 Linux x64 发布包位于 `build/linux/x64/release/bundle`。如果旧工程首次配置因插件下载中断，重试前请查看该构建目录的 `CMakeCache.txt`。仅当默认安装目录误留为 `/usr/local` 时，在 `native` 下运行 `cmake -S linux -B build/linux/x64/release -U CMAKE_INSTALL_PREFIX` 再构建。保留显式设置的分发目录。

Debian 13 x64 在普通用户的 D-Bus 会话中使用 GNOME Keyring、Xvfb 和软件 OpenGL 验证了账号登录表单的显示与关闭，保留 WebKit 沙箱。运行库发现通过桌面启动服务读取真实安装包的身份进行验证。未使用真实账号或加入公共房间。

Linux 的 WPE 插件还要求 epoxy、Wayland Server、libsecret、libwpe 与 WPE WebKit 2.0 开发库，后端使用 WPEPlatform 与其 headless 组件，或官方插件支持的 FDO 后端。可先使用以下命令检查已安装库；缺失时按发行版提供的软件包安装。底层 nativeapi 还需要 GTK 3、X11 和 Xi 开发库。具体版本与依赖探测以所锁插件的 CMake 和构建入口为准。[WPE 配置](https://github.com/pichillilorenzo/flutter_inappwebview/blob/master/flutter_inappwebview_linux/WPE_BACKEND.md)

```sh
pkg-config --exists gtk+-3.0 x11 xi epoxy libsecret-1 wayland-server wpe-1.0 wpe-webkit-2.0
pkg-config --exists wpe-platform-2.0 wpe-platform-headless-2.0 || pkg-config --exists wpebackend-fdo-1.0
```

Apple 端使用 Xcode；原生依赖由 Flutter 工具及插件的 Swift Package/CocoaPods 配置处理。工程当前最低系统版本分别为 macOS 12 和 iOS 15，设备显示及各插件实际行为仍以上表验收为准。[iOS 环境](https://docs.flutter.dev/platform-integration/ios/setup)
