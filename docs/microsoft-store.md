# AC++ · Microsoft Store 提交准备

采用 MSIX 或 PWA 应用中的桌面 MSIX 路径，仅面向 Windows x64。GitHub ZIP 用于开发人员模式预览。商店包通过 Store 安装，不随包发布 Install.ps1、旁加载框架和测试证书。

## 首次提交记录

商店产品 ID 为 `9N0V7409QKXC`。首次上传的 x64 包为 `ACpp-1.1.5.0-x64.msix`，对应 GitHub 预览版 v0.1.5。SHA-256 为 `73397B05CAADC6F542CAC40B043FE77DA7310D1DF7B08E4F74EE3EEA2663A568`。已核对 Partner Center 识别的版本和架构，仅选择 Windows 10/11 Desktop。初始草稿定价为免费，发布控制设为认证后手动发布。上传验证和正式认证是独立步骤。

[Windows 10 实机截图](screenshots/windows-acpp-samples.png) 使用独立测试身份和本地 MSVC 编译最长递增子序列程序，三组样例全部通过。测试覆盖常规输入、严格递减和包含重复元素的序列。未在全新系统执行 WACK。

## 构建

在仓库根目录使用 Windows 上的 PowerShell 7。先运行 `./tools/windows/verify.ps1 -Configuration Release -Platform x64` 和 `./tools/windows/package-preview.ps1`。从 Partner Center 产品标识页获取三项值，保存在本地变量中，并指定商店专用的四段版本。

```powershell
./tools/windows/package-store.ps1 -IdentityName $name -Publisher $publisher -PublisherDisplayName $display -StoreVersion $version
```

仓库和 GitHub 版本保持 0.1.x。商店包版本的首段必须非零、末段为零，本系列映射为 1.1.x.0。脚本核对 ZIP 摘要，替换临时目录中的身份和包版本，按新身份重建 PRI 并核对名称，用 MakeAppx 打包再解包。每次输出在 out/store 下的独立目录，仅选择对应正式身份的 MSIX 上传。商店与预览版包身份不同，用户应先另存草稿，不能假定会自动跨包迁移。

## 商品页英文文案摘要

[商店图标 PNG（300 × 300）](branding/acpp-store-300.png)

- 名称为 AC++。分类为 Developer tools。用 C++、competitive programming、code editor、algorithm practice 作为搜索词。
- 简介：Write C++ solutions, run sample tests locally and compare results in one Windows editor. A separate compiler is required.
- 详情：Edit a solution, add sample input and expected output, then compile and run the cases side by side. Compare results, inspect compiler output and keep drafts between sessions. Choose a default C++ compiler and generate suggested filenames from problem titles. Optional Competitive Companion import uses a local listener.
- 系统要求：Windows 10 version 1809 or later on x64. Install a compatible compiler separately to build C++ programs. GNU G++ is the default. AC++ does not include a compiler. Run only trusted code and checkers.
- [隐私说明](https://github.com/A-BenLi06/CPeditor-Native/blob/main/docs/privacy-windows.md) · [支持页](https://github.com/A-BenLi06/CPeditor-Native/issues) · [许可证](https://github.com/A-BenLi06/CPeditor-Native/blob/main/LICENSE)

## 审核说明摘要

AC++ is a WinUI 3 desktop code editor. It requires runFullTrust to read and save user-selected files, discover installed local toolchains, and start compilers, user programs and optional checkers under the current user account. No administrator rights or account sign-in are required. Programs are not security-sandboxed. The optional Competitive Companion listener accepts local requests on 127.0.0.1 and can be stopped from the app.

For testing, start with a new C++ document. Enter a program that prints 42, enter 42 as the expected output and select Compile & Run with GNU G++ available on PATH. Change the expected output to 41 and compare the verdict. Editing and saving work without a compiler.

## 送审前检查

核对产品身份、名称和上传验证结果。检查真实新版本桌面截图，确认没有私人源码、路径或通知。用干净系统验证安装、启动、缺少编译器时的行为、运行与卸载，检查键盘和读屏操作并运行 Windows App Certification Kit。由发布者核对市场、价格、分级、隐私披露和发布时机后再送审。

参考 [微软上架清单](https://learn.microsoft.com/en-us/windows/apps/publish/store-readiness-checklist)、[包版本要求](https://learn.microsoft.com/en-us/windows/apps/publish/publish-your-app/msix/app-package-requirements) 和 [商店政策](https://learn.microsoft.com/en-us/windows/apps/publish/store-policies)。
