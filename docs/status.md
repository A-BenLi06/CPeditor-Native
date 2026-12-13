# 实施状态与证据

更新时间：2026-12-13T22:08:08.3233262+08:00。目标仍为完成设计与实施，以下仅是当前进度，不代表全部里程碑已经通过。

| 阶段 | 状态 | 当前证据与剩余工作 |
| --- | --- | --- |
| 设计与源码研究 | 已完成当前基线 | 中文设计文档、固定 CP Editor 子模块与源码引用；实现中如需调整会继续更新 |
| M0 原生编辑器 | 进行中 | macOS 端（27.0.1 arm64 / Xcode 27.2）已升级 Xcode 风格全高 `.inspector`、Liquid Glass 拖动排序胶囊标签栏、单按钮切换与圆角测试卡片并修复 CE `CompilerOutputBanner` 渲染空白缺陷，核验 Release Swift **114/114**、Core **17/17** 与新版 6 场景真机截图（`docs/screenshots/`）。Windows 10 22H2 专业工作站版（19045 / SKU 161 x64，VS 2026 Build Tools v145）已完成面向高空间利用率与 WinUI 3 / Fluent 2 规范的 4 区窗口布局重构：原生 `TabView` 集成至窗口标题栏（`TabStripHeader` + 专用拖曳区 `AppTitleBarDragArea`）、单行统一菜单与条件式上下文快速运行栏、2 行紧凑全高 Inspector 头部、零横向滚动可折叠样例卡片与全宽交互式底栏（含三态视图图标与 `Pair`/`Wrap` 快捷切换），同步保留 `Mica`/`DesktopAcrylic` 材质、原生 `AnimatedSettingsVisualSource`/`InfoBadge`/`Expander`/`ProgressBar`/`RadioButtons`/`NumberBox`/`InfoBar` 与 Composition 过渡动效；Debug x64 全量测试与 Release x64 构建部署启动（`deploymentCompleted: true`、`activationRequested: true`、0 警告 0 错误、0 崩溃稳定运行）均已通过。交互式桌面人工视觉／中文 IME 候选／DPI／UU 远程与整应用性能仍待验收 |
| M1 可移植 Core | 进行中 | Qt-free C++20 领域、原生进程、文件事务、会话恢复、外部 checker、批量服务（含 `compile_only` / `run_only` 模式）、JobRegistry、Companion 纯解码器与 ABI 1 已实现；macOS（普通、Release、ASan/UBSan）与 Windows 10 22H2（Debug/Release x64）均通过 Core CTest **17/17**（将 MSVC Debug 检查迭代器下 `companion_api` 超时上调至 90s）与 CLI/桥接验证 |
| M2–M4 原生功能链路/互操作 | 进行中 | macOS C ABI actor、原生测试面板、编译/运行分离、会话恢复、标签顺序持久化、协调保存与关闭、外部 checker、Companion 收件箱、MAX 精确恢复与跨标签结果归属已接入并核验。Windows 端多标签、committed 快照、C ABI Compile/Run/Cancel、artifact 复用、Output 先行测试区、外部 checker、原生设置、会话恢复及 Companion 收件箱/回环监听已接入并通过 `core-adapter-tests`、`session-tests`、`companion-tests`、`committed-text-tests` 与真机 Debug 启动；交互式窗口功能实测与 IME 闭环待执行 |
| M5 高级服务 | 未完成 | 外部 checker 已接入 Core／C ABI／CLI、macOS 与 Windows 原生配置/诊断面板；LSP、格式化、终端、压力/交互判题和提交适配器尚未完成 |
| M6 发布 | Windows `v0.1.3` 与 macOS `v0.1.1` 预览 | [Windows x64 预览](releases/v0.1.3.md)包含 MSIX 开发布局、微软框架和校验文件。[macOS arm64 预览](releases/v0.1.1.md)包含应用压缩包、校验文件与 6 张实机截图。正式签名分发与最低系统实机覆盖待完成。 |

当前可运行的检查：在仓库根目录执行 `cmake --preset dev`、`cmake --build --preset dev` 和 `ctest --preset dev`；在 Windows PowerShell 7 执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64 -Deploy -Launch` 或 `-Configuration Release`。这些覆盖当前领域、真实进程与判题服务、并发生命周期、C ABI 及宿主构建与部署，不证明完整交互式 UI／IME／性能验收完成。准确请求格式见 [当前 Core API](core-api.md)。

macOS 执行主机：macOS 27.0.1 arm64，Xcode 27.2，Swift 6.4.2，Apple Clang 21，CMake 4.4.3，Homebrew GCC 15.2.0_1（`/opt/homebrew/bin/g++-15`）。Windows 执行主机：Windows 10 22H2 专业工作站版（19045 / SKU 161 x64），PowerShell 7.7.0，VS 2026 Build Tools（18.6.3 / v145 / MSVC `19.51.36246.0` / Windows SDK `10.0.26100.0`），已在补齐 WinUI C++ 工具组件后完整通过 Debug 部署启动与 Release 构建；因命令运行环境位于隔离桌面 `WinSta0\exebox-*`，无法跨桌面截取 `WinSta0\Default` 交互窗口截图，交互界面、中文 IME 与高 DPI 验收仍需在交互桌面手动完成。

## 本轮可复核证据

- **Windows 10 22H2 `v0.1.3` Windows x64 预览发布与实机安装验证**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - **版本升级与打包验证**：将 `CMakeLists.txt`、`apps/macos/AppMetadata.plist`（`0.1.3` / `CFBundleVersion 4`）与 `Package.appxmanifest`（`0.1.3.0`）同步升级至 `0.1.3`，新增 [v0.1.3 发布说明](releases/v0.1.3.md) 并更新根 `README.md`。执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64` 退出 `0`（`automatedPassed: true`，Core 17/17 与 `bridgeTestsPassed`/`sessionTestsPassed`/`companionTestsPassed` 全 `True`，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**）。
  - **产物封装与真机升级验收**：运行 `pwsh -File ./tools/windows/package-preview.ps1` 生成 `CPEditor-Native-v0.1.3-windows-x64.zip`（`35,954,100` 字节，内含 `57` 个文件，SHA-256 `b5369f7ef5a6c6fd7308aebfb14a977aa6948d1c80aa256dcbe8098fd932086b`）与 `SHA256SUMS.txt`；校验三项随包框架签名 `Valid` 与 `cpp-msvc.json` 无本机路径泄露后，于解压目录 `out/releases/v0.1.3/extracted-verify/` 执行 `Install.ps1` 将已注册应用从 `0.1.2.0` 升级至 `0.1.3.0` 并激活启动 `PID 17164`（`Responding: True`，`125` 模块，`0` 崩溃）。

- **Windows 10 22H2 WinUI 3 全量四分量 `CornerRadius`/`Thickness` 初始化修复与状态徽章精修**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - **修复单参聚合初始化导致的不对称圆角与缺边**：将 C++/WinRT 中所有非零单参 `CornerRadius{r}`、`Thickness{t}` 改为完整四分量初始化（`{r, r, r, r}` / `{t, t, t, t}`），恢复标题栏标签页 `tab_badge`、`Expander` 头部 `c_badge`、样例 `verdict_badge`、样例卡片 `outer`、输入输出框 `shell`（列头顶角 `{5, 5, 0, 0}`）、`empty_card` / `empty_add_btn`、Companion 预览卡及 Settings `Expander` 的四周对称圆角与完整 1px 边框；全局扫描 `apps/windows` 确认不再存在非零单参初始化。
  - **状态细节与可读性精修**：全处状态点（`SummaryDot`、`OutdatedDot`、`StatusCompanionDot`、`tab_dirty_dot`、`c_dot`、`verdict_dot`）统一为偶数尺寸 `6×6` 消除半像素偏移；`RenderResult` 针对 `NotRun` 样例清除左语义竖条与 `0 ms` 耗时显示；为编译输出文本增加 `Padding(0, 0, 0, 14)` 避免横向滚动条遮挡末行诊断。
  - **验证与实机运行**：执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`（`automatedPassed: true`，`coreTestsPassed`/`bridgeTestsPassed`/`sessionTestsPassed`/`companionTestsPassed` 全 `True`，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**）；Release 包 `CPEditorNative.Windows.M0_0.1.2.0_x64__z382nevsts2ce` 激活运行 `PID 63196`（`Responding: True`，`125` 模块，`0` 崩溃）。

- **Windows 10 22H2 WinUI 3 Fluent 2 状态胶囊、矢量圆点与样例表头对齐精修**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - **胶囊尺寸、描边与矢量圆点统一**：将标题栏标签页状态胶囊（`18px`）与已修改指示点（`7×7` `Shapes::Ellipse`）、Test Cases 头部 `SummaryBadge` / `OutdatedBadge`（`20px` 跑道形胶囊 + `5×5` `Shapes::Ellipse` + `1px` 语义边框）、样例卡片 `verdict_badge`（`20px` + `VerticalAlignment::Center` + `MinWidth=42` + `5×5` 矢量圆点）、编译器 `Expander` 内联胶囊以及底栏 `1×11` 分隔线与 `18px` Companion 监听胶囊统一接入 `LineStackingStrategy::BlockLineHeight` 光学居中与浅/深双主题 `RefreshThemeSensitiveBadges()` 同步重绘。
  - **约束复选框消除头高拉伸**：将样例头部 `enabled_box` 与 `Expected` 列头 `has_expected_box` 显式收紧为 `MinHeight=0`、`20×20` 尺寸，并将 `make_column_header` 锁定 `Height=30`，修复 `DefaultCheckBoxStyle`（`MinHeight=32`）导致的 `verdict_badge` 纵向拉伸矩形与三列首行错位问题。
  - **验证与实机运行**：执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`（`automatedPassed: true`，`coreTestsPassed`/`bridgeTestsPassed`/`sessionTestsPassed`/`companionTestsPassed` 全 `True`，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**）；Release 包 `CPEditorNative.Windows.M0_0.1.2.0_x64__z382nevsts2ce` 激活运行 `PID 24928`（`Responding: True`，`125` 模块，`0` 崩溃）。

- **Windows 10 22H2 WinUI 3 4 区高密度窗口排布重构**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - **窗口纵向/横向减冗余重构**：将 `TabView` 迁入自定义标题栏 `Grid.Row="0"`（配置 `TabStripHeader` 徽章与 `TabStripFooter` 拖曳区），并收紧 `TabViewHeaderPadding` / `MenuBarItemButtonPadding` 主题度量；在分栏且 TestsInspector 可见时自动收起顶部重复 `Commands` 快速运行条；将右栏头部压缩为 2 行（`Checker` 下拉菜单并入标题行），并增加 `520px` 默认右栏宽。
  - **高密度可折叠样例与交互底栏**：样例卡片新增单卡折叠开关及 `Collapse passed`/`Expand all` 菜单，将三列 `MinWidth` 调至 `148px`（默认 `520px` 分栏无横向滚动条）且 `TextBox` `MinHeight` 调至 `72px`；精简 `CompanionPane` 为 2 行头部图标栏并自动隐藏空闲 `CompanionNotice`；全宽 28px 底栏集中展示光标/字节状态、`Pair`/`Wrap` 快捷按钮与 `EditorOnly`/`Split`/`TestsOnly` 高亮视图切换图标。
  - **验证与实机运行**：执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`（`automatedPassed: true`，Core CTest **17/17** 与 4 组便携测试通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**）；Release 进程 `PID 30448`（`0.1.1.0`）持续稳定响应且 `0` 崩溃。

- **Windows 10 22H2 WinUI 3 原生控件全量升级与 Fluent 2 硬件加速动效**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - **窗口定制与材质**：接入 `ExtendsContentIntoTitleBar(true)` + 独立拖曳区 `AppTitleBarDragArea`、自适应主题标题栏按钮配色与 `MicaBackdrop`/`DesktopAcrylicBackdrop` 回退。
  - **原生控件深度替换**：Companion 待接收计数改用原生 `InfoBadge`（`AttentionValueInfoBadgeStyle`），缺失工具链改用 `CriticalIconInfoBadgeStyle` + 一键跳转 `Run & Toolchains` 按钮，Settings 按钮嵌入原生 `AnimatedIcon` + `AnimatedSettingsVisualSource`，运行态在顶栏及右栏接入 `ProgressRing` 与头部底边 `ProgressBar`，每文档编译器输出迁移为原生 `Expander`（自带展开收起动效与语义竖条），Settings 对话框内的主题、Tab 宽度、超时时间与校验反馈分别升级为 `RadioButtons`、`NumberBox` 与 `InfoBar`。
  - **隐式与 Composition 动效**：遵守系统 `UISettings::AnimationsEnabled()` 开关，采用 Fluent 减速贝塞尔曲线在分栏收展、`Tests`/`Companion` 切换、标签切换、`SelectorBar` 分页方向切换、`SummaryBadge` 判题完成回弹与复制按钮对勾反馈中驱动 `Translation`/`Opacity`/`Scale` 动画，为样例列表与 Companion 预览接入 `AddDeleteThemeTransition`/`RepositionThemeTransition`/`EntranceThemeTransition`、样例卡悬停 `BrushTransition` 与非阻塞右下角亚克力 `CopyToast`。
  - **验证与实机运行**：依次执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`（`automatedPassed: true`，Core CTest **17/17** 与全部 4 组便携测试通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**）；Release 进程 `PID 28832`（`0.1.1.0`）持续稳定响应且 `0` 崩溃。

- **Windows 10 22H2 WinUI 3 Fluent 原生控件对齐（参考 `v0.1.1` / `f5843b5`）与多标签启动崩溃修复**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - 将 WinUI 3 主工作台升级为原生 Fluent 分层：`TopToolbar` 统一 `MenuBar`、快速运行图标按钮、居中语言/工具链下拉与单个 `InspectorToggleButton`；左编区承载可拖拽重排 `TabView`（`Tabs_TabItemsChanged` 同步持久化顺序）与精简状态栏；右栏全高承载单层 `Test Cases` 头部（胶囊计数、`Outdated` 徽章、圆形 `+`/`⋯`）、等宽三列 `Compile`/`Run`/`Compile & Run` 操作条、原生 `DropDownButton` + `RadioMenuFlyoutItem` Checker 菜单、每文档独立圆角可折叠编译器输出卡、Fluent `CornerRadius="8"` 测试卡片，以及 `SelectorBar` 驱动的 Companion/Settings 面板。
  - 修复两项真机工程问题：在 `tools/windows/build.ps1` 部署前检测并卸载 `InstallLocation` 不匹配的旧配置同包，确保 Debug/Release 间切换注册生效；在 `patches/winuiedit/committed-snapshot.patch` 中为 `ScintillaWinUI::ChangeScrollPos` 增加 `_mainWrapper->HasScrollBars()` 判空（与 `ChangeScrollRange` 一致），解决恢复多文档时未实例化折叠标签触发 `WinUIEditor.dll`（`ScrollBar::Value` `0xc0000005`）启动崩溃的问题。
  - 执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`：均退出 `0`，`automatedPassed: true`，Core CTest **17/17** 与 4 组便携测试全数通过，`CPEditorNativeWindows.vcxproj` 0 警告 0 错误；Release 包 `CPEditorNative.Windows.M0_0.1.1.0_x64__z382nevsts2ce`（`out\windows\x64\Release\layout`）成功激活并稳定运行（`PID 27792`，`Responding=True`，0 条 `Application` 事件 1000/1001 崩溃记录）。

- **v0.1.1 构建、CE 渲染修复与真机截图核验**：在 macOS 27.0.1（26A434）arm64 主机隔离目录 `out/releases/v0.1.1/` 完成 Release 构建与验证：Core Release CTest **17/17**（4.51s）、`CPN_REQUIRE_GNU_CPP=1` SwiftPM Release **18 个套件 114/114**（15.569s，含移除 `DisclosureGroup` 修复 CE 空白渲染后新增的像素采样测试 `compileErrorInspectorRendersVisibleLeftAndRightContent` 0.726s）、`verify_macos_build.py` 15 个 Core 对象与可执行文件（`arm64`、`minos 26.0`、`sdk 27.2`、仅系统动态库）、打包前后 `codesign --verify --strict` 及 `Info.plist`（`0.1.1` / `2`）通过；解压后启动 `CPEditorNative.app`，使用 `g++-15` 完成浅色／深色分栏（`AC` 23 ms / `WA` 7 ms）、仅 IO 三栏、Companion 收件箱、Settings 工具链配置与深色 `CE` 编译诊断（506 ms / 339 B）共 6 张真机窗口截图（`docs/screenshots/`），详情见 [v0.1.1 发布说明](releases/v0.1.1.md)。

- **Windows 10 22H2 WinUI 3 真机 Debug 部署启动与 Release 全量验证**：在 `Windows 10.0.19045` SKU `161` x64 主机完成：
  - `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64 -Deploy -Launch`：Core CTest **17/17**、四组便携/桥接测试（`committed-text-tests`、`core-adapter-tests`、`session-tests`、`companion-tests`）、`editor-build` 与 `app-build` 均 0 警告 0 错误通过；修复了 `.vcxproj` `<None DeploymentContent>` 打包、`build.ps1` 从 `.build.appxrecipe` 生成 MSIX `layout\` 并自动安装 `Microsoft.VCLibs.140.00.Debug` / `Debug.UWPDesktop`、以及 `AppWindow::Closing` 改用显式 `event_token` 解决 `weak_ref<IAppWindow>` 启动崩溃的问题；实测启动进程无崩溃（`Responding=True`，加载 `WinUIEditor.dll`/`WinUIEdit.dll`/`Microsoft.UI.Xaml.dll`），并在 `LocalState\Recovery\workspace.json` 验证发现本机 MSVC 与 `C:\Python314\python.exe` 工具链及默认工作区恢复落盘。
  - `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64`：`automatedPassed: true`，Core 17/17、便携测试、`editor-build` 与 `app-build` 全量 0 警告 0 错误通过，`.build.appxrecipe` 包含全部 10 份 JSON 配置与 `Toolchains\cpp-msvc.json`。

- **v0.1.0 重建与实机运行核验**：在隔离目录 `out/releases/v0.1.0/` 完成 Release 构建与验证：Core Release CTest 17/17（4.09s）、`CPN_REQUIRE_GNU_CPP=1` SwiftPM Release 18 套件 111/111（14.103s）、`verify_macos_build.py` 15 个 Core 对象与可执行文件（`arm64`、`minos 26.0`、`sdk 27.2`、仅系统动态库）、打包前后 `codesign --verify --strict` 通过；解压后以 `--recovery-file` 启动实机 `CPEditorNative.app`，完成 GNU `g++-15` `bits/stdc++.h` 运行与 CE 诊断等 6 张真机窗口截图（`docs/screenshots/`），详情见 [v0.1.0 发布说明](releases/v0.1.0.md)。
- [macOS CI 45548967251](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/45548967251) 验证提交 `8ddde4f`，Swift、Core 与应用包构建及严格签名检查全部通过。
- [Windows CI 45437684539](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/45437684539) 验证提交 `75e7b52`，Server 2022 x64 Debug／Release 完整 Core、桥接测试与宿主构建通过。
- [macOS CI 45160293245](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/45160293245) 验证 `84bdd71`，Swift 108/108、Core 17/17、应用包构建和严格签名检查全部通过。

- `v0.1.0` 之后的回归新增 7 项测试，复现并修复选区缩进丢字、引号边界误删、闭括号无对应上下文时误跳过、十六进制分隔符／未闭合字符串影响后续输入、局部换行格式和 G++ 路径升级失效。详细场景见 [发布后回归](regressions/macos-post-v0.1.0.md)。
- 本机 Debug 完整 Swift 108/108、Core 17/17；应用构建、严格临时签名及真实窗口的 GNU G++ AC → 单行选区缩进 → 撤销 → 复跑 AC 通过。更早的阶段性结果如下，不能与本轮测试数相加。

- macOS 判题结果过期、运行取消归属、工具链验证与工作区恢复容量已修复。macOS 27.0.1 arm64、Xcode 27.2 本机 Swift 91/91、Core CTest 17/17，临时签名检查、隔离工作区保存和前台样例复跑通过。
- [macOS CI 44327079021](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44327079021) 对 `e199f0a` 用 `xcode-27` ARM64 runner、Xcode 27.1／SDK 27.0 完成 Swift 91/91、Core CTest 17/17、应用包构建及临时签名核验。最低系统 macOS 26 实机、整应用性能与发布验收仍待补齐。

- `out/macos/build-verification.json` 与 `out/macos/cursor-position-perf/benchmark.json`：Xcode 27.2／SDK 27.2／macOS 26.0 下 15 个 Core 对象与最终可执行文件的 `LC_BUILD_VERSION` 核验、工具链环境 17/17 Core CTest、81 项 Swift 测试（15 套件）、状态栏稀疏位集索引局部基准、`out/macos/layout-audit/` 9 组浅色／深色／紧凑窗口真实界面渲染核验，以及 `./script/build_and_run.sh --verify` + `codesign --verify --strict` 打包启动核验。
- `out/macos/session-resume-verification/verification.json`：前轮 70 项 Swift 测试、打包启动／严格签名、收件箱前台截图／AX与原字节／回执核对。当前 macOS 27.0.1 arm64，不替代最低系统／Intel／系统 IME 或整应用性能预算。
- `out/macos/session-resume-review/verification.json`：原生源写入 B 与文档最后编辑 C/MAX 的原失败及修复复验；同路径／另存实际保存点准确，失败无伪回执。
- `out/macos/run-results-review/verification.json`：跨标签、晚事件、同 ID 新会话、只读 MAX 运行和 shutdown 清理的独立真实 Core 探针。
- [Windows CI 44009461078](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44009461078)：57f4fe7，Server 2022 Datacenter 20348／PowerShell 7.6.10，x64 Debug／Release 各21阶段、Core17/17、Runner／Session／Companion及完整宿主通过。`out/windows/ci/44009461078/ci-readonly-audit/verification.json` 保留报告与 SHA；20个人工场景全 not_run／passed:null，无部署或启动。
