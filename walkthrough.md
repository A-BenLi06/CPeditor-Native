# 改动与验证记录

## 2026-11-16T20:11:27+08:00 — 首次源码获取与原生架构设计

### 改动内容

- 将空的 CPEditor-Native 目录初始化为 Git 仓库，分支为 `main`。
- 将 `https://github.com/cpeditor/cpeditor` 克隆为 `references/cpeditor`，固定在 `77e563b4719fcc9d2bde5b2f651ceb25c4a48e2c`，并初始化其全部六个嵌套上游子模块。7.0.2 标签及历史可用于用户提供的评估基线。
- 添加根目录协作要求以及构建/IDE 输出排除规则，没有修改原版 CP Editor 实现。
- 添加 README 和五份设计文档，当时以英文编写，涵盖架构、Core 契约、源码迁移、编辑器评估和实施验收条件。

### 设计思路

当前上游快照声明 7.3.0/C++14/Qt 6，而用户提供的评估基于 7.0.2/Qt 5。上游 Core、测试模型、设置、会话和扩展仍包含 Qt/UI 依赖。因此设计保留有价值的竞赛语义与明确的导入兼容性，同时规划不依赖 Qt 的 C++20 服务层及原生进程、文件和协议适配器。WinUI 3/C++/WinRT 与 SwiftUI/AppKit 分别管理原生文档、编辑器和窗口行为。Windows 调用引擎的 C++ 接口；Swift 使用稳定 C ABI，明确生命周期与事件所有权。

编辑器选择仍须通过实际原型验收。源码研究修正了 WinUIEdit 的 MIT 许可描述，确认了 STTextView 当前 GPL/商业许可及 CodeEditorView 缺少 C++ 词法配置的情况。CodeEdit/BriskEdit 作为架构参考，CPH-NG 作为工作流参考。依赖与来源说明基于不可变源码提交，而非浮动的 README 描述。

Core 规则区分空输入、缺少预期输出与预期输出为空、checker 错误和解答判题结果。保留 CP Editor 的换行符及 Unicode 空白比较语义，并引入明确的源码版本、稳定测试 ID、原始输出字节限制、进程取消和安全恢复。只读审查修正了状态图的 checker 前提、后台标签页撤销历史保留以及已完成事件的背压。

### 验证与范围

- 确认已获取的 CP Editor 版本、7.0.2 基线和全部嵌套子模块检出状态；上游工作区干净。
- 通过本地 Git 历史及固定版本的 GitHub 源码 URL 检查实现、依赖清单和许可证；独立只读审查覆盖 Core 迁移与两端编辑器方案。
- 设计文档区分已观察事实、拟议契约和未执行验收条件。
- 提交前的最终仓库与文档完整性检查记录如下。
- 执行主机为 macOS，shell 为 zsh，未安装 PowerShell 7。主要目标环境仍为 Windows 10 22H2 专业工作站版/PowerShell 7。没有执行原生/编辑器构建、原版应用构建、运行时性能测试、旧版导出样本生成或部署；这些属于文档中后续实施阶段的工作。

### 2026-11-16T20:11:53+08:00 — 最终完整性检查结果

- 八份 UTF-8 Markdown 文档、十五个本地链接及三十二条固定版本 CP Editor 源文件路径/行号引用通过完整性检查。
- 递归子模块状态确认参考版本准确固定，六个嵌套模块均已初始化；源码差异为空。
- Core 一致性审查发现的问题已修正；最终 macOS/编辑器/桥接审查未发现实质问题。
- 空白字符检查通过，完整的架构与源码获取变更可进行首次 Git 提交。

## 2026-11-16T21:17:43+08:00 — 项目文档中文化

### 改动内容

- 将 README、五份设计文档、AGENTS.md 和 walkthrough 历史记录全部翻译为简体中文，同时翻译 Mermaid 可见说明、目录布局注释和 .gitignore 注释。
- 保留原有文件路径、命令、API/类型/字段标识符、版本号、提交哈希与引用 URL；历史记录保留原始时间戳与当时的事实。
- 更新仓库语言要求：项目文档使用中文，应用默认语言为英文，用户可见文本通过原生本地化资源管理。
- 澄清判题结果段落的中文表述：仅 MemoryLimitExceeded 依赖内存限制后端，其他基础结果不能误读为可选。

### 改动思路

按用户最新要求，将文档语言统一为中文，方便直接阅读架构、迁移与验收说明。保留技术标识符和固定版本引用，使中文说明仍能准确对应源码与接口；区分文档语言要求和产品语言设置。此次没有改变架构方案或上游参考版本。

### 验证结果

- 八份 Markdown 文档均可按 UTF-8 读取，标题及说明已中文化。
- 十五个本地链接与三十二条固定版本 CP Editor 源码路径/行号引用通过检查，全部链接目标与翻译前一致。
- 技术标识符集合、原有标题/表格结构、命令代码块、Mermaid 状态转换/组件关系和拟议目录布局检查通过。
- 翻译自查及最终核对保留源码观察、拟议设计和未验证行为的区别；空白字符检查通过。
- CP Editor 及全部嵌套子模块的工作区保持干净；本次仅修改项目文档与注释，无需执行应用构建或运行时测试。

## 2026-11-16T22:35:47+08:00 — 实施启动与可移植领域基础

### 改动与思路

- 创建 CMake/C++20 构建入口、UTF-8 解码与 UTF-8/UTF-16/UTF-32 位置索引、CP Editor 兼容比较规则及独立 SHA-256 摘要实现。
- 位置转换拒绝编码字符/代理对/CRLF 内部位置；比较保留原始 NUL，并区分文本编码错误与字节精确比较。
- 定义无 UI 类型的原生进程接口，明确结构化 argv、并发管道、取消/限额/最终排空及能力报告；后端正在独立实施。
- 固定 WinUIEdit 研究/原型源码和 MIT 的 nlohmann/json v3.12.0；记录自有源码 GPL-3.0-or-later 与第三方来源。
- 添加任务所有权、问题/经验文档与实施状态，更新 README，保留完整里程碑及未完成验收项。Windows/macOS 原型及进程后端并行开发，未纳入本次已完成声明。

### 验证

- 在实际 macOS 27.0.1 arm64/Apple Clang 21 上执行 cmake --preset dev、cmake --build --preset dev；领域构建成功。
- ctest --preset dev -R '^domain$' 通过 1/1 测试入口，覆盖比较模式、混合换行、Unicode 空白、NUL、无效 UTF-8、代理对/组合字符位置往返和 SHA-256 标准向量（含百万字节多块输入）。
- Qt 6.10 的 QChar 公开实现确认空白定义包含分隔类别及 U+0085 等控制例外；仍需后续实际 Qt 导出样本验证完整迁移。
- 尚未通过 Windows 目标构建/运行、macOS 双编辑器 UI、完整进程/C ABI、性能或发布验证；这些保持进行中。

## 2026-11-16T23:13:50+08:00 — 两端原生编辑器原型与运行入口

### 改动与思路

- 添加真实 WinUI 3/C++/WinRT/WinUIEdit Windows 宿主、固定 NuGet 依赖、UTF-8 文件事务／快照诊断、英文 resw 及 PowerShell 7 工具发现和构建启动脚本。
- 添加 macOS SwiftUI/AppKit 双编辑器对照应用，固定 CodeEditorView/STTextView 及传递包锁，保留独立缓冲区与 UndoManager；添加英文原生资源、中文说明和第三方许可。
- CodeEditorView 的组合输入通知早于 marked 状态更新，通过原生主线程事务结束后的 capture 修复，未插入计时延迟或强制结束输入。真实 UI 又发现撤销菜单接收者缺失，修复标准 AppKit undo:/redo: 响应链，并持续挂载文本组件以保留切换文档后的原生历史。
- 添加可复现的 app 打包／启动／验证脚本及 Codex Run 入口。脚本保护未保存文档；根 agent 通过原生菜单处理本次创建的临时测试文本，未覆盖源码样本。

### 验证与限制

- macOS 27.0.1 arm64：Swift build、9 项模型／真实原生编辑器测试、脚本 --verify、ad-hoc codesign 与实际 app 启动通过；根 CUA 验证中文／emoji 粘贴、ST 菜单撤销及最新 CEV 菜单撤销，恢复源码与保存状态。
- Windows：9 个 XML、34 条工程引用、7 个 XAML handler、18 个资源键、2 profiles、4 包版本、6 PNG 静态检查通过。没有 Windows SDK／PowerShell 主机，未执行 Windows 编译、部署或 UI。
- M0 目标平台验收尚未通过：macOS 14／Intel、系统中文候选窗口、辅助功能、DPI／Spaces、UU／Windows 虚拟桌面及性能数据仍待采集。WinUIEdit 未公开 composition 事务，native-buffer 诊断不会被描述为已提交 Core 快照。

## 2026-11-16T23:18:49+08:00 — 原生进程、批量判题与有界 C ABI

### 改动与思路

- 实现 POSIX 进程组／Windows Job Object、结构化 argv、并发 stdin/stdout/stderr、超时／取消、有限输出保留和最终排空；进程创建失败与启动后 I/O 错误分开分类。
- 实现严格工具链 profile、独立临时 workspace、原子 FileStore、批量单次编译／多样例比较；保留稳定源码／测试 ID、revision、SHA-256、空答案与无答案以及原始 NUL 字节。保存失败前后的提交状态通过 AtomicWriteError 明确区分，路径拒绝 NUL／无效 UTF-8，POSIX 覆盖文件保留权限。
- 修复数字截断／版本溢出、重复字段、文件名别名、非法占位符／变量、检查取消和异常覆盖成功编译状态等实际审查问题；诊断内容有界，比较／解码按批次响应取消。
- 实现固定 worker JobRegistry，提交前预留容量，进度合并／轮转排空、可靠终态、精确 ack、显式 release 与并发关闭；每个接受任务预留异常终态。
- 实现 ABI 1：C 头、整数句柄、异常边界、请求复制、有限 JSON 事件／输出缓冲区和匹配释放；无效／过期句柄及容量不足均返回结构化错误，成功分配后才消费事件。添加完整静态聚合库 libcpn_core.a 供 Swift 等原生客户端。
- CLI 使用共享结果序列化，修复非法缩进字节与 stdout 写失败检查；添加数据驱动 Clang／GCC Windows／Python profiles 和中文当前 API 文档。

### 验证与限制

- macOS 27.0.1 arm64／Apple Clang 21，以 macOS 14 deployment target 构建；普通 CMake 与完整 -Werror／ASan+UBSan 构建均成功，8/8 CTest 入口通过（C header、API、jobs、files、JSON、domain、process、batch）。
- 真实进程测试 20 项通过；并发 gate 测试覆盖容量、排队取消、旧 ack、终态、异常、固定 worker／并发关闭及清理。子 agent TSan 检查覆盖 JobRegistry 与其测试，未把它报告为全 Core TSan。
- CLI 真实 C++ 编译／3 样例均 AC，输出按 UTF-8 解析成功，revision、固定摘要及原始 stdout（含空样例）一致。ABI 验证包含调用方修改请求、容量拒绝不消费终态、buffer 在 engine destroy 后继续读取／释放及双重释放错误。
- Windows 后端源码已完成，但没有 Windows 编译／运行证据。内存硬限制与硬启动期限明确不支持；POSIX 进程组不能保证清理主动脱离进程组的进程。完整原生面板、会话／Companion／高级服务和分发仍在实施。

## 2026-11-16T23:40:39+08:00 — macOS 原生编译运行与测试面板

### 改动与思路

- 添加 Swift C 头桥接及单一串行 Core actor，直接链接 CMake 聚合归档，不通过 CLI 中转；后台提交／排空／取消，解码后释放 buffer 和终态 job，退出时异步等待引擎清理。
- 添加原生测试输入／预期输出编辑、启用／删除／添加、严格 JSON 导入、比较策略，以及工具链选择／加载／JSON 编辑。配置及默认 C++17 参数来自资源，用户文本仍为英文。
- 运行使用已提交源码快照，面板按文档 ID／revision 判断结果与当前源码关系，编译运行期间仍可编辑；原生编辑器及撤销历史持续挂载。关闭文档时取消相应工作。
- 构建脚本先构建 Core，可用 CPN_CORE_LIBRARY_DIR／CPN_CORE_PREBUILT 指定已有库；打包并保留实际启动与签名检查结果。

### 验证与限制

- 13 项 Swift／原生／真实 C ABI 测试通过，包含未保存 C++→AC、运行期间源码变化→旧结果、1 job／1 buffer 配额下取消后重跑和资源释放；既有 IME／撤销回归保持通过。
- 最新 script --verify、真实 app 启动和 codesign --verify --strict 通过。根 CUA 实际导入三个样例并点击 Run All，sample-1／sample-2／empty-stdin 均 AC，面板显示源码匹配。
- 当前测试用例和运行配置仍仅存于工作区内存；共享会话恢复接入在下一变更。没有把局部原生链路当作完整 M4／M6 验收。

## 2026-11-16T23:57:23+08:00 — 共享会话恢复、合作锁与 ABI

### 改动与思路

- 添加严格版本化 WorkspaceSession：稳定文档 ID／revision、未保存源码与摘要、保存点、原路径、测试和原样保留的有版本原生偏好。恢复文件与用户源文件／编译产物隔离。
- FileStore 新增可选读取及 POSIX flock／Windows LockFileEx 合作锁；持久锁文件不删除，超时／取消独立处理。保存采用预期摘要、备份、再次校验和原子替换，损坏／未来版本保持原件。
- 新增 session load／save C ABI；写入前预留返回 buffer，容量不足不产生隐藏的磁盘副作用。替换已发生但持久化未确认有独立状态。
- 修复 libc++ 对两个缺失路径的 equivalent 特殊错误，先检查存在再判断别名；不把普通 I/O 错误忽略为无别名。中文文档记录精确格式、限额与并发边界。

### 验证与范围

- macOS 普通及完整 -Werror／ASan+UBSan 构建成功，10/10 CTest 入口通过。会话覆盖原始字节、数字与schema校验、损坏保留、提交前后故障、两实例冲突及取消；真实 helper 验证跨进程锁。
- 合作锁不保证绕过锁的外部writer无法竞争最终replace；文档明确此限制。Windows编译／运行与两端原生会话接入保持待验收，未纳入本次完成声明。

## 2026-11-17T00:21:45+08:00 — Windows 验证入口与 WinUIEdit 快照事务补丁

### 改动与思路

- 按用户“先提供 Windows 验证脚本”的选择，新增 PowerShell 7 工具发现、固定源码准备和统一 verify 入口。脚本建立官方 MSVC 开发环境，构建 Core／执行 CTest，构建源码控件和宿主，并可显式部署／请求启动。
- 逐阶段保存退出码、日志、版本、源码／依赖／产物 SHA256、binlog 和报告；中文手工实测模板的 10 个场景默认未执行。启动请求与真实UI验收独立；空CTest计划被拒绝，交叉架构不伪称执行测试。
- 固定 WinUIEdit 源码以git archive导出独立副本，应用哈希锁定的patch／overlay；不修改研究子模块，身份或文件变化拒绝复用且保留改动。修正Windows receipt路径分隔符规范化。
- 补齐Scintilla committed事务的原生锁／队列barrier、净文本revision和原子字节／光标快照，覆盖先SetText再composition-start。新增快照跟踪可用性，永久fault与暂时pending分开；异常在原生边界处理，跟踪失效不阻断后续原生输入。
- 统一CppWinRT依赖、保留实际WIL、移除未使用WebView2构建残留；通过正常WinMD项目引用连接源码控件。当前宿主仍为M0，Core UI草稿没有纳入本阶段提交。

### 验证与限制

- macOS ARM64上的PowerShell7.7语法解析4文件通过；实际准备、重复校验、故意篡改拒绝且未覆盖、恢复后校验通过。最终patch SHA256为 1c5d596b71af578dd07708a6a87bf0fb0c600da5ccb3fbb61e3838aa5319d32e；9个after文件和overlay哈希独立核对一致。
- Clang C++20严格警告和ASan／UBSan便携状态测试通过，含组合输入、取消、嵌套、NUL及分配／消费者异常注入。根重新编译运行了状态测试。
- 非Windows执行verify实际退出1并生成失败报告，自动通过标志false，10项实测均not_run／null；子模块保持干净。Windows MSVC／MIDL／WinRT／UI／TSF／IME／DPI／UU和性能尚未执行，必须使用目标机验证入口采集。

## 2026-11-17T00:26:18+08:00 — 外部 checker、批量接入与严格 CLI

### 改动与思路

- 添加独立 ExternalCheckerService，raw input／actual／expected 三文件、结构化 argv、单次模板展开、独立工作区及清理。默认testlib0为AC、1／2为WA，其余包含7为CheckerError；显式自定义二元映射可覆盖，未实现评分解析。
- 将CommandTemplate／ProcessExecutor提取为公共command.hpp，消除Batch与checker头循环。批量请求按值拥有可选配置，解答正常且有答案才运行；结果与JSON／C ABI保留独立checker进程、原始输出、限额和取消。
- checker输出共享batch总保留预算。独立审查复现违约执行器100字节输出使3字节预算下溢并误判AC，修复build／solver回收时的防御截断、totals／truncated与OLE分类，补 regression并防御剩余空间减法。
- CLI增加--checker；原有默认TestDocument宏会忽略字段并将缺input置空，改为共享parse_test_cases。统一strict schema、base64、空／缺答案、4096测试限额和参数拒绝；中文文档记录实际能力与限制。

### 验证与范围

- macOS普通及完整-Werror／ASan+UBSan构建成功，12/12 CTest通过。真实helper、受控异常／取消、预算故障、Unicode／NUL／0xFF、C ABI终态与释放均覆盖。
- 子agent执行17次真实CLI验证；根另执行raw-byte AC／空答案／Unchecked以及7项严格schema／参数检查。checker崩溃／超时／超限保持独立错误，不伪装解答TLE／RE。
- Windows真实运行、原生checker设置／诊断面板、checker编译、完整评分、压力／交互和其余高级服务仍未完成，未将此局部功能当作完整产品验收。

## 2026-11-17T00:35:08+08:00 — 关联 GitHub 远端仓库

### 改动与思路

- 将 origin 关联至 https://github.com/A-BenLi06/CPeditor-Native.git，获取远端 main，并设置本地 main 的 upstream 和 origin/HEAD。
- 更新 README 的仓库地址与同步状态；仅提交本次文档记录，保留主线程正在进行的原生应用改动及其暂存状态。

### 验证与范围

- git ls-remote 和 fetch 成功；远端 main 为 76b7d5b8710c71b5668bf77c539ed657a48e288f（Initial commit）。
- git merge-base 确认当前本地与远端没有共同祖先。此次完成远端关联，不合并、不覆盖远端，也不推送尚未整合的代码；后续同步需要保留并整合双方历史。

## 2026-11-17T00:36:24+08:00 — 会话请求信封严格校验

- 独立检查发现会话本体已严格校验，但C ABI保存信封和paths对象仍忽略未知字段。新增允许字段校验，拼错expected token或文件路径键在任何磁盘操作和buffer配额分配之前被拒绝。
- 新回归在已占用全部buffer配额的情况下提交未知外层／paths字段，确认返回InvalidArgument、无buffer且未写恢复文件，不能被Capacity错误掩盖。
- 普通及完整严格警告ASan／UBSan构建的session_api、C header检查均2/2通过；其他未改逻辑沿用上一变更12/12证据。同步更新中文会话文档。

## 2026-11-17T00:44:44+08:00 — macOS 原生会话、源文件保存与关闭流程

### 改动与思路

- 通过独立后台Core actor接入会话load／save，稳定工作区／文档／测试身份、保存点、未保存正文、工具链／样例／选区和原生偏好完整恢复。候选全部验证及真实native buffer匹配后一次应用；撤销历史和preedit不序列化。
- SourceDocument与ID／快照按UTF-8字节比较，修复Swift规范等价导致版本或身份合并；revision耗尽明确拒绝／报告并可复制实际live buffer为新文档，不能回绕。
- 未知原生偏好原样保留。审查发现自身未来namespace追加v1导致重复，修复为保留未来版本而不追加旧版，显示设置兼容性提示；源码／样例仍可恢复保存。
- 源文件后台NSFileCoordinator、有界循环读取、原磁盘摘要校验和原子写入；BOM／CRLF／NUL不转换。保存旧快照时的新编辑仍dirty。关闭单文档冻结native输入／Undo，重新检查保存期间新编辑，恢复移除成功才释放容器。
- 窗口／退出先捕获committed buffer、flush恢复，再关闭两Core引擎。I/O失败保留原件并提供独立恢复导出／取消关闭；sticky取消跨引擎创建时点保留。打开／导入／导出／备份加载的异步任务协调关闭，避免丢失晚完成的操作。
- 单Window暂时控制默认恢复文件归属，新增--recovery-file用于独立工作区；产品仍英文资源，项目文档中文。

### 验证与范围

- 30项Swift测试通过（7模型／15真实原生集成／8 Core ABI，双编辑器参数化执行两组件）；包含BOM／CRLF／NUL、未知与自身未来偏好、max版本、源文件冲突／Save As、受控writer期间新编辑、持锁flush／shutdown、取消先于引擎创建等回归。
- root实际重新打包并--verify启动、严格codesign验证通过。CUA在独立out恢复文件／源码上验证未保存中文／emoji／组合字符、样例7+8→15 AC、退出重启恢复；注入外部修改后Save拒绝覆盖，另存新文件并保持原始文件，恢复后Run All再次AC。
- 磁盘独立核对UTF-8正文、SHA256、revision、稳定document ID、保存点、样例原始字节和另存路径一致。参考fixture和用户默认恢复文件未修改。
- macOS14／Intel、系统IME候选、多显示器／Spaces／性能和发布仍未验收；Windows原生全链路和其余竞赛／高级功能继续实施，目标未标完成。

## 2026-11-17T01:01:12+08:00 — 提交后自动推送要求

### 改动与思路

- 在 AGENTS.md 中新增每次 Git 提交后自动 push 的要求，目标沿用当前分支配置的上游远端，避免固定仓库地址或分支名。
- 仅在 push 成功后报告已同步；失败时保留本地提交并记录、报告实际原因。

### 验证与范围

- 检查目标文档不存在其他待提交改动，并执行 Markdown 空白检查；本次提交只包含 AGENTS.md 和改动记录。
- git push --dry-run origin main 与首次提交后的 git push origin main 均实际被 non-fast-forward 拒绝：本地与远端历史尚未整合。本地提交已保留；补充失败记录后再次执行普通 push，最终同步状态以推送结果为准。

## 2026-11-17T01:05:02+08:00 — Windows 多标签、Core 运行与可靠保存基线

### 改动与思路

- Windows 宿主接入持续挂载的每文档原生编辑器、独立撤销／光标／样例／运行身份及英文资源；配置定义工具链、比较策略、限额与状态映射。Python 首先使用纯文本 lexer，不声明语法高亮已完成。
- WinUIEditAdapter 使用哈希锁定补丁的 guarded committed API，原子读取正文／revision／选区。Run 先拥有样例和配置，在 composition／原生队列释放后捕获正文；待提交意图可取消，tracking 永久失效明确失败，不回退读取 preedit。
- CoreRunner 在后台协调线程拥有 C ABI 引擎；提交前预留追踪节点，取消按 token 去重，终态校验后 release，buffer RAII。关闭 join 在后台，外部并发 close 串行化；同worker回调重入 close 在改变状态前拒绝。交付异常可观察，generation过滤旧UI事件。
- 独立审查修复保存B期间编辑C、随后undo回原保存点A却错误clean的问题：以实际落盘正文为权威基线；正常使用native savepoint，失效期间每committed revision缓存比较，回到B后恢复native保存点。失败不更新基线，保存期间可继续输入。
- Windows verify增加正式Core桥接构建／测试及报告标志；Debug／Release CRT与Core一致。中文Windows说明、测试复现文档及总架构更新为两端共用C ABI；当前Windows会话与源文件外部冲突仍未接入。

### 验证与范围

- macOS ARM64中文路径上的正式桥接普通、完整Core两侧ASan／UBSan、TSan严格编译与实际子进程测试通过，命令／主机／+08:00时间戳／归档SHA记录于out/windows/research/core-adapter-validation.json。当前Apple运行时不支持LeakSanitizer，拒绝日志保留，没有泄漏检测结论。
- 根另独立以-Werror编译正式桥接并链接out/core/dev/libcpn_core.a，全部回归通过；含UINT64_MAX／2^53+1、raw NUL、空／缺答案、CE／RE、取消、有限配额下释放重跑、回调拒绝及并发close。保存基线回归复验通过。
- 根实际PowerShell7.7解析4脚本通过，非Windowsverify退出1，所有自动／UI通过标志false，10项人工not_run／null；XML／JSON、XAML事件、英文资源和实际打包profile路径检查通过。
- Windows MSVC／MIDL／WinUI／TSF／IME／DPI／UU和性能尚未执行；请按目标机脚本采集真实证据，未将便携结果计作原生验收或完整产品完成。

## 2026-11-17T01:11:09+08:00 — 共享 Companion 解码器与导入架构边界

### 改动与思路

- 新增无 I/O 的 C++20 Companion 解码器，进入cpn_services和单一Core归档。已知字段严格类型，未知外部元数据完整保留；原始payload不经DOM重序列化，Unicode／NUL／未知大整数词法和空白原样保存。
- 递归拒绝所有对象重复键，约束正文／深度／节点／各字符串／合计字符串／样例／批次边界，累计比较剩余预算防溢出。空答案不转为无答案，来源ms／MB仅存数据，不擅自改成执行限制。
- 交互／文件／regex／未知testType给出结构化普通stdio不兼容理由。源码路径、Java类名、远端filename与pattern均只保存，不打开、解释或执行。固定TaskBuilder的空taskClass合法，独立核实后补夹具；fixed TestType只有single/multiNumber，未知multiEOF明确不兼容。
- 中文Companion文档记录上游Any监听、解析前202、URL覆盖样例及扩展不检查response.ok的源码证据；设计回环HTTP、持久有界收件箱、稳定身份、去重／更新、会话先保存再Applied确认，但这些接入尚未实现。
- CTest使用相对fixture参数和明确工作目录，支持Windows中文工作区而不依赖窄argv的ACP。更新README／Core API／实施状态入口，不新增空网络构建目标。

### 验证与范围

- 子agent普通及-Werror ASan／UBSan独立测试通过；4个fixture包含官方builder默认值回归与现代／旧载荷／不支持模式。未知字段、递归与escaped重复键、raw UTF8／surrogate／NFD／NUL、UINT64来源数据及每项预算均覆盖。
- 根另在out/core/companion-review及companion-review-sanitize进行干净完整CMake构建，两套均13/13 CTest通过；sanitizer两侧完整instrument，显式detect_leaks=0，当前平台不支持LSan。
- 尚未实现HTTP监听、导入收件箱／ABI、稳定ID分配、原生导入UI或实际扩展联调；解码器通过不计为完整Companion功能／目标Windows／产品完成。

## 2026-11-17T01:15:41+08:00 — 保留双方历史并恢复上游同步

- 发现并读取新提交的AGENTS要求：每次创建提交后立即推送到当前上游。补推Windows／Companion两个本地提交时，普通git push实际被non-fast-forward拒绝，完整本地提交保留。
- 获取origin/main并确认远端只有初始化GPLv3 LICENSE；采用保留双方父提交的merge整合独立历史，不覆盖远端历史。唯一add/add冲突为同一GPLv3全文的空白差异；独立按空白分词逐字核对相同后保留远端完整文本。自有源码GPL-3.0-or-later声明和第三方来源不改变。
- 更新README同步说明，合并只纳入LICENSE／README／本记录，不暂存原生checker正在进行的改动。完成合并提交后立即普通push，最终同步状态以实际推送和远端HEAD核对为准。

## 2026-11-17T01:46:38+08:00 — macOS 外部 checker 与可靠配置窗口

### 改动与思路

- 接入版本 1 checker JSON、英文配置窗口／开关、严格有界校验与不可变 Run 请求；配置字段和状态在桥接模型集中声明，资源定义草稿及预览／偏好容量。
- 分开显示解答与 checker verdict／进程是否尝试／退出或 signal／错误／耗时／总字节和截断；原始 stdout／stderr 为 Data，非文本输出使用有界 hex。空答案运行 checker，无答案保持 Unchecked，checker 错误不替代解答的 TLE／RE。
- 独立偏好保存 enabled 与原始 JSON。修复 UTF-8 分隔符与 Swift 字素簇校验不一致、满 16 条 owner 偏好追加导致保存失败、v1 与未来版本共存的恢复拒绝；保留未知原件并在新增配置前校验槽位和完整偏好大小。
- 根 CUA 实际发现首次 checker 配置窗口空白，工具链存在同一数据流模式。改为带身份／内容的单一 draft 和 sheet(item:)，独立窗口初始化并拥有文本／错误，取消丢弃草稿、有效 Apply 才关闭；使用原生 Escape／Return，没有延时或 onAppear 灌入。

### 验证与范围

- 根独立执行完整 Swift 测试：41 项通过（7 模型、21 原生／恢复／配置、13 C ABI／checker）；新增真实附属窗口覆盖首次正文、取消重开、无效与有效 Apply，参数化覆盖 checker/toolchain 与默认/已有配置。
- 根实际打包启动并严格 codesign 验证通过。独立 CUA 通过 raw-byte AC／WA／独立 CheckerError 退出 7＋0.5／Unchecked、浮点版本拒绝、hex 与总字节、退出重启的禁用状态／原配置、修复后两个首次配置按钮入口及恢复后的再次运行。
- 独立磁盘核对配置 JSON 字节、稳定 ID／revision、源码 SHA-256、input／expected 的 NUL／0xFF 与无答案一致。证据文件为 out/macos/checker-verification/20261117T012243+0800/verification.json，未修改参考 fixture 或默认恢复数据。
- 此变更仅完成 macOS checker 接入，不计为 Windows／最低 macOS／系统 IME／UU／DPI／性能或完整产品验收。Windows 会话恢复与共享 Inbox 草稿分别在其他所有者范围内实施，不纳入本提交。

## 2026-11-17T01:49:28+08:00 — 复用 PowerShell 入口的 Windows CI

### 改动与思路

- 新增 GitHub Actions Windows Server 2022 / PowerShell 7 / x64 Debug 与 Release 矩阵，直接执行 tools/windows/verify.ps1，复用工具发现、固定源码准备、Core／桥接测试和 WinUI 应用构建，不另写旁路构建逻辑。
- checkout 与 upload-artifact 固定到实际核实的官方标签 SHA；工作流权限仅 contents:read，获取所有固定子模块且不保留 Git 凭据。每次运行保留逐阶段日志、JSON、binlog 与中文人工模板，失败阶段同样上传已产生的证据。
- 自动流程不请求部署／启动，Windows Server runner 结果与目标 Windows 10 22H2／系统 IME／UU／DPI／虚拟桌面实测分开。更新 README 的 CI 入口和证据边界。

### 验证与范围

- 官方 actions/checkout v5 与 actions/upload-artifact v4 标签 SHA 通过 git ls-remote 核实；当前仓库 Actions 已开启，此变更没有修改平台权限或设置。
- YAML 解析、触发器和 PowerShell 入口检查通过；静态确认 Debug／Release 矩阵和有界超时、日志范围。实际 Windows 构建结论必须等待本次 push 触发的对应提交运行，不预先宣称通过。
- 仅提交工作流、README 与本记录；Windows 会话和共享 Inbox 的在途草稿不纳入此提交。

## 2026-11-17T01:57:11+08:00 — Windows CI 取消竞态与固定补丁字节

### 改动与思路

- 实际 Windows Server 2022 Debug CI 的 domain 测试失败于“in-progress comparison cancellation”。原测试用 1ms 休眠推断比较仍在运行，Windows 定时器／线程调度不保证此条件；取消与正常完成可以合法竞争。去掉休眠，接受精确答案的正常完成或 Cancelled，保留 3s 响应上界，并 join 后再次验证已取消 token 必须立即返回 Cancelled。没有改变比较算法或增加产品延时。
- Release CI 的 Core 13/13、正式桥接测试实际通过，随后准备阶段拒绝 CommittedTextState.h 的原字节 SHA。根仓库添加 patches/winuiedit/** 的 -text 属性，避免 Windows autocrlf 改写 overlay／混合换行补丁；原 SHA 和篡改拒绝保持有效。
- 清理 Windows 进程后端的局部 result 遮蔽警告，取消仍返回同一结果语义。

### 验证与范围

- macOS 上 domain 连续 20 次通过；core.autocrlf=true 的独立 checkout-index 副本与 source-lock 的 overlay／patch SHA 均完全一致。
- 原运行 https://github.com/A-BenLi06/CPeditor-Native/actions/runs/43922420294 的 Debug 12/13、Release 13/13 与 bridge-tests 日志保留在 out/windows/ci/43922420294；本修复实际 Windows 构建需等待提交触发的后续 CI。
- 仅提交测试／进程警告／属性及本记录，共享 Inbox 与 Windows 恢复草稿另行验收。CI 不计为目标 Windows 10／IME／UU／DPI／虚拟桌面验收。

## 2026-11-17T01:58:59+08:00 — Companion 持久收件箱与原子会话导入回执

### 改动与思路

- 新增 CompanionInboxService 与纯 prepare_import_application，接入服务库／单一 Core 归档及 CTest。完整原始载荷按 workspace 绑定的稳定身份保存，相同投递用摘要加最终字节比较去重；更新保留原样例与文档并记录 previous link。
- 有界正文／记录／Pending／批次／样例容量，合作锁下重读最新文件，备份和主文件原子事务保留替换标志／持久性不明。内部未知／浮点版本严格拒绝，外部未知原文完整保留，不自动删 Applied／偏好腾空间。
- 文档与 workspace 回执放在同一个候选；实际恢复保存后，mark_applied 按 Inbox → Session 锁序读取并验证磁盘回执。删除文档后仍防重放；Applied 与旧恢复缺回执明确冲突，不猜测重建。
- 独立审查发现合法旧 main 与较新 backup 会复用序列并覆盖唯一新原文；已验证历史非回退前缀、同 revision 同逻辑快照、Applied 证据单调，并补回滚／分叉回归。保留冲突原件，不用 max(counter) 掩盖问题。
- 中文文档明确当前服务与后续 C ABI／HTTP／原生接入边界、容量／错误和运行能力门禁。

### 验证与范围

- 根独立普通 Core 14/14 CTest 通过；干净 out/core/inbox-review-sanitize 完整两侧 -Werror ASan／UBSan 14/14 通过。当前 Apple 运行时不支持 LSan，显式 detect_leaks=0，不声称泄漏检测通过。
- 覆盖原字节／稳定身份、异常与容量、未知 schema／偏好、候选保存失败／确认失败、实际磁盘回执、回滚／分叉／同 revision、两实例及真实跨进程合作锁；独立审查与作者修复复核均通过。
- 本提交不纳入 Windows 会话草稿；未实现 HTTP／C ABI 导入／原生界面，不计为完整 Companion 或目标 Windows／最低 macOS／产品发布验收。

## 2026-11-17T02:10:47+08:00 — WinUI 元数据的 WebView2 WinRT 依赖

### 改动与思路

- Windows Server 2022 的 dbecc57 x64 Debug／Release 均实际通过完整 Core 14/14（含持久收件箱）和正式运行桥接。下一失败为 WinUI XAML WinMD 引用的 Microsoft.Web.WebView2.Core.CoreWebView2 无法生成投影。
- 恢复固定 WinUIEdit 上游 WebView2 1.0.4022.49 package/import，并明确 WinUI3 WebView2UseWinRT；宿主以相同锁定版本声明package/target/property。原准备补丁误将元数据所需 SDK 当作未使用包移除，本次修复实际依赖，不隐藏缺失类型。
- 更新 patch／工程产物SHA与中文来源／状态记录；没有改变输入状态机、Scintilla原生渲染或参考子模块。宿主只暂存3行WebView2 hunk，会话工程草稿继续留在工作区。

### 验证与范围

- 根独立执行 PowerShell7 prepare-winuiedit，导出新副本并应用补丁，所有before/after/overlay SHA均通过；证据 out/windows/research/root-webview2-review.log 与准备回执。包含CRLF的.patch按core.whitespace=cr-at-eol检查，保持原字节。
- 两端原生构建结果等待本次提交触发CI；现有Core通过不等同WinUI运行、目标Windows 10、IME／UU／DPI或发布验收。

## 2026-11-17T02:21:24+08:00 — Scintilla 平台层 C++20 字符与空窗口返回

### 改动与思路

- 7e2678f Windows CI 已通过WinRT元数据阶段，Debug编辑器编译发现两处char8_t字面量不能传std::string_view。补丁明确保留UTF-8字符类型和长度，并以char字节视图交给Scintilla API；不关闭char8_t或降低C++20标准。
- 同轮编译发现GetClientPosition在空Wrapper路径没有返回值，补丁返回空矩形，保持有Wrapper时原客户区计算。新增PlatWin.cxx before/after锁与更新Scintilla产物／patch SHA，参考子模块不修改。
- `.patch` 的diff context有必需前导空格，其后上游tab会被父仓库普通缩进规则误识别。添加专用whitespace属性；实际源码新增行仍在prepare中用--whitespace=error-all验证，不降低源码完整性校验。

### 验证与范围

- 根独立PowerShell7重新导出／应用完整补丁，所有固定文件与overlay SHA通过；C++20／-Werror的字节视图API类型检查通过。证据out/windows/research/root-cpp20-review.log及准备回执。
- 完整WinUI编译仍等待本次提交触发的Windows CI；Windows会话与Companion ABI草稿分别继续独立审查，未纳入此修复提交。

## 2026-11-17T02:29:51+08:00 — 空客户区的显式矩形构造

- 82bc6d0 Windows CI 发现根新增return {}不能调用上游PRectangle的explicit构造函数。改用实际Geometry.h定义的PRectangle::FromInts(0,0,0,0)，保留空Wrapper时确定返回空矩形的语义。
- 根使用实际固定Geometry.h对返回表达式及char8_t字节视图进行C++20／-Werror编译检查，重新PowerShell导出／应用补丁及全部after SHA校验均通过。证据out/windows/research/root-explicit-rectangle-review.log。
- 更新PlatWin产物与patch SHA，参考子模块不修改；完整Windows结果等待后续CI，其他ABI／Windows会话草稿不纳入此修复提交。

## 2026-11-17T02:30:35+08:00 — Companion 四接口 C ABI 与非消费分页

### 改动与思路

- ABI 1新增page／accept／prepare／mark_applied JSON符号。workspace和绝对路径显式，字段集中定义；原始payload必须字符串，递归重复／未知字段、浮点或溢出数字、错误路径／有界限额与defaults在副作用前完整验证。
- page计入完整envelope／标点／canonical item实际字节，不消费、首项不容则Capacity、前缀只推进已返回sequence；prepare从最新持久Inbox生成文档与回执的单一候选，mark读取实际恢复回执。
- accept／mark在写前同时预留64KiB ABI配额与字符串容量；有限无DOM响应不在替换后分配，保留替换／持久性不明状态。写响应含scalar身份与test_count，载荷和test ID数组由有界分页取回。诊断locale替换不改原文。
- CMake新15项入口、中文Core API/Companion契约与状态登记已更新，HTTP／原生导入仍按后续工作记录。

### 验证与范围

- 根独立完整普通和-Werror两侧ASan／UBSan均15/15 CTest通过。作者纯C头／四符号链接运行与Swift typecheck通过；证据out/companion-abi/verification.json。
- 独立只读审查910个分页边界普通／ASan+UBSan均通过，含转义workspace身份、跨两位sequence、整页末项has_more尺寸；原真实ABI套件另复验通过且主源码SHA未改变，证据out/companion-abi/review/verification.json。
- 套件含配额满不写盘、坏输入／defaults、原文未知数值词法、4096样例有限写回应、实际回执／删除防重放／未来偏好／旧恢复／更新、销毁后buffer和真实持锁下close。Apple ASan不支持LSan，detect_leaks=0，不声称泄漏检测或Windows原生验收通过。
- 本提交仅C ABI／CMake／契约与记录；Windows会话及HTTP草稿未纳入。

## 2026-11-17T02:45:53+08:00 — 补齐 WinUIEdit 提示箭头与折叠文本的 C++20 字节接口

- 真实 Windows CI 501ad0d 的 x64 Debug／Release 均通过 Core 15/15 与正式 Runner 桥接；编辑器编译仍有 CallTip 两处 UTF-8 绘制与 CodeEditorHandler 折叠文本的 char8_t 类型错误。固定编译源码范围内的三处 u8 使用已逐一检查，前一轮只修复 ScintillaWin，未覆盖这两个文件。
- 提示箭头用显式长度的 u8string_view → string_view；折叠文本按真实 ScintillaCall::SetDefaultFoldDisplayText(const char *) 契约保留字面量的 NUL 结尾和静态生命周期，不关闭 char8_t 或降低语言标准。新增两个文件的 before／after SHA，更新完整 patch SHA；研究子模块不修改。
- 根独立 PowerShell 7 全量导出／应用补丁与所有 SHA 通过；实际 CallTip.cxx 在 C++20／完整严格警告／-Werror 下编译通过，实际 ScintillaCall 方法签名及七字节／终止符检查通过。CodeEditorHandler 全文件语法检查通过，保留上游三个未处理 Unset 的 Clang 警告，不声称该完整文件 -Werror 通过。证据位于 out/windows/research/root-calltip-utf8-review-final.log 与 utf8-patch-files；原 CI 失败日志保留在 out/windows/ci/43929600541。
- 完整 WinUI 编译继续由本提交触发的 Windows CI 验证；Windows 10 目标机脚本与 IME／UU／虚拟桌面实测仍待执行。Windows 恢复、HTTP 与 macOS 导入草稿不纳入此修复提交。

## 2026-11-17T02:56:46+08:00 — 有界回环 HTTP 服务与固定 Boost 依赖

### 改动与思路

- 新增单异步网络线程＋单有界持久接纳worker的CompanionListener。显式v4 loopback／可用v6only loopback，Beast完整解析分段、Content-Length和chunked；严格Host／JSON类型／编码／Expect，虚函数明确拒绝所有trailer。
- Header／连接／读取／写入／整请求／原始body所有权／接纳队列均有界；202仅在实际持久Accepted或精确Duplicate后返回，持久性未知保留替换标志。stop取消socket与锁等待并join，fatal网络失败可观察。
- 独立review真实FileStore callback＋外部stop握手复现start重入join死锁；根将start／stop共用自身线程检查放在join锁之前，追加同一真实并发场景，原探针普通及ASan+UBSan复验均退出0，原失败证据保留。
- CMake通过版本化lock校验官方Boost1.92.0 b2-nodocs归档与BSL原文，使用内部system headers、header-only Asio／Beast，Windows显式ws2_32／mswsock；工作流新增cmake路径触发。中文HTTP／架构／Companion与许可、状态文档同步。

### 验证与范围

- 根独立普通与完整C／C++两侧-Werror ASan+UBSan均16/16 CTest通过，完整服务依赖instrument的TSan HTTP1/1通过；独立补充分帧及实际EMFILE fatal accept清理普通／ASan通过。根证据out/research/http/root-verification.json及review/verification-fixed.json。
- 作者三模式7组真实socket通过；慢接收探针实际响应完整缓冲，write_timeouts=0，不声称观察到阻塞写超时。AppleASan未启用LSan。原生文件I/O不保证硬抢占。
- 当前提供共享C++监听服务；生命周期C ABI、两端应用启动和实际扩展、目标Windows10及最低macOS仍未验收。Windows会话和macOSInbox草稿不纳入提交。

## 2026-11-17T03:07:06+08:00 — 保留校验许可原文的跨平台原始字节

- c59c7a1 WindowsCI在CMake配置时正确拒绝Bundled Boost license SHA不一致；Git默认autocrlf把新许可证LF转换为CRLF。为third_party/licenses的锁定许可原文设置-text，保持官方字节及现有SHA，不改哈希值或关闭完整性检查。工作流加入.gitattributes变更触发。
- 根用core.autocrlf=true导出完整独立index副本，许可SHA与官方lock完全一致；对该独立副本执行CMake配置通过，Boost版本／归档／源与捆绑许可验证仍保留。证据out/windows/research/root-license-autocrlf-configure.log。原失败日志out/windows/ci/43934149039保留。
- 此修复不改变HTTP或判题语义；后续真实WindowsCI继续验证16项Core及控件／应用产物。Windows与macOS恢复草稿继续分别审查，不纳入提交。

## 2026-11-17T03:10:39+08:00 — Windows 会话恢复、源文件事务与最终版本保存

### 改动与思路

- 新SessionWorker后台C ABI engine与有界队列／锁等待取消／并发close；RecoveryModel完整候选先校验再应用，保留稳定ID、raw样例／空与缺答案、BOM／CRLF／NUL、保存点与opaque偏好；SourceStore记录原始磁盘摘要，合作锁＋原子替换，新目标no-replace提交。
- MainWindow接入自动恢复、Retry／SaveRecoveryAs、完整捕获及关闭后重新核对磁盘。位置偏好真正持久化后才采用新路径；locator失败保留旧paths／token、阻止普通Retry／关闭并显示副本位置。私有恢复／备份／锁／locator／SourceLocks及别名不能作为源文件或导出目标，导出改为不预建文件的COM picker。
- UINT64_MAX是合法最终版本，允许原生恢复并以只读能力保留完整exact会话，未改变逻辑仍读取实际磁盘核对后可关闭。最后MAX-1提交先排除既有Open／SourceSave，FinalPersistenceLease在fallible UI之前登记所有权，同UI段冻结／捕获；普通保存允许继续编辑。MAX副本已写但locator失败也消费预算并保留exact副本，不能重新开放编辑丢C。
- 独立复审依据官方WinUI文档确认TextChanged异步可丢最后样例；改用BeforeTextChanging同步预算拒绝和TextChanging同步更新raw bytes／checked revision，UI刷新派发到后续Dispatcher，禁止在同步事件修改visual tree。追踪异常显式拒绝运行／保存旧内容。两次独立probe复验C/MAX持久往返与gate异常释放均通过。
- 真实4c18ee2 CI控件0 Errors但脚本错误假设OutDir不含project子目录。工程／ProjectReference／命令统一GenerateProjectSpecificOutputFolder=false；Restore后独立MSBuild17.8+ getProperty严格核对OutDir／TargetDir／TargetPath／AppxLayoutDir，构建后叶文件校验，不递归猜产物。

### 验证与范围

- 根独立严格普通及完整归档两侧ASan+UBSan13组真实Core／文件I/O通过，证据out/windows/research/root-sync-session/verification.json；作者普通／ASan+UBSan／TSan13组及XML/XAML/resource/static通过，session-synchronous-validation.json。AppleASan未启用LSan。独立原边界复验与13个OutDir路径／4个PowerShellParser／工程XML通过，final-review/fixed-boundary-evidence.json。
- 根实际在macOS执行verify.ps1，预期退出1，automatedPassed=false、uiValidationCompleted=false、15个人工场景not_run／null；脚本包含目标Windows10／IME／UU／DPI／虚拟桌面及恢复事务的中文实测模板与JSON报告。
- 本次提交Windows源码与PowerShell验证入口；完整MSVC／WinUI／TextChanging／IME／UU与目标机仍待执行，后续CI会继续提供真实失败或通过证据。macOS导入／版本修复及HTTP生命周期ABI草稿不纳入。

## 2026-11-17T03:22:33+08:00 — 修复 Windows XAML 应用声明单位

- 594a9cf 的 Windows Server 2022 x64 Debug／Release 均实际通过 Core 16/16、正式 Runner 与 Session 桥接、WinUIEdit 编译和严格 OutDir／产物检查。宿主下一失败为 MDMERGE MDM2025：仅含注释的 App.idl 无法提供有效 App.winmd。日志和下载的分阶段报告保留在 out/windows/ci/43936593315，根汇总为 root-summary.json。
- App.xaml.h 消费标准 App.xaml.g.h；App 启动由 XAML ApplicationDefinition 生成。将 App.idl 改为与固定 WinUIEdit CppDemoWinUI3 相同的空 namespace 声明单位，仅替换工程命名空间，不新增无用途 runtimeclass，也不关闭 MIDL／mdmerge。
- 根逐字核对固定参考源码声明与本工程名替换结果，并完成 whitespace 检查；本机为 macOS，未执行 MIDL。后续 CI 继续验证宿主编译；目标 Windows10／IME／UU／DPI及多桌面仍待用户脚本实测。其他 Windows Companion、macOS 和 listener ABI 草稿不纳入本次修复提交。

## 2026-11-17T03:33:33+08:00 — 恢复 WinUI 编辑器工程的标准元数据依赖

- a17a1a5 的 Windows CI 两配置已通过 App.winmd 合并，下一错误为宿主 pch.h 找不到 winrt/WinUIEditor.h。真实日志中 CppWinRTDynamicProjectWinMDReferences 为空，编辑器 GetResolvedWinMD 在宿主投影之后才出现；原失败日志 out/windows/ci/43938714853/failed.log 保留。
- 对照固定上游 CppDemoWinUI3 标准 ProjectReference，删除宿主 BuildReference=false，让 MSBuild 在投影之前解析／构建编辑器引用并增量复用既有产物。保留经验证的 AdditionalProperties 与输出路径约束，不复制生成头或屏蔽投影错误。
- 宿主显式添加 Ws2_32.lib／Mswsock.lib，与共享 Core 的网络服务依赖保持一致，为正在独立审查的监听 ABI 所拉入的网络对象提供正确链接。只纳入这一依赖行及工程引用修复，不纳入 Companion UI 草稿。
- 根工程 XML／标准引用／输出约束／链接依赖静态检查及 whitespace 检查通过；本机未执行 WinUI/MSBuild。下次真实 CI 验证投影和宿主编译，目标Windows10／IME／UU实测仍待执行。

## 2026-11-17T03:52:44+08:00 — 修正 MSVC 预编译头与 WinRT 宿主调用

- 7e58970 的 Windows x64 Debug／Release 已将 WinUIEditor.winmd 纳入投影，宿主进入真实 C++ 编译。下一错误为 /Yu 跳过包含 pch.h 前的条件指令导致裸 endif、实现类不存在 this->as、只读声明调用非 const XAML getter，以及 HRESULT 转 to_hstring 的重载歧义。原日志保留在 out/windows/ci/43940614408/failed.log。
- 可移植桥接源码统一首行无条件包含 pch.h，将测试模式的原生依赖条件集中放在 pch.h 内，保持 MSVC PCH 解析顺序与可移植测试一致；不关闭原生 PCH或编译器错误。WindowHandle 通过 get_strong 的 COM指针查询 IWindowNative；CurrentDocument 使用与生成控件 getter 相符的非const方法；未知异常返回原生hresult_error诊断。
- 根实际对六个既有桥接与两个新增 Companion 源文件执行C++20／macOS14／完整严格警告／-Werror语法检查通过，记录out/windows/research/root-pch-portable-syntax.log；新文件与新 SelectedCompanionItem 的同类调整仍留在Companion草稿，不纳入本提交。
- 本次精确暂存HEAD中的独立宿主调用hunk及既有PCH修复；没有纳入 Windows Companion／macOS／共享Core在途变更。完整Windows原生编译及目标机UI/IME/UU仍由后续CI和验证脚本确认。


## 2026-11-17T04:00:35+08:00 — 监听生命周期 C ABI 与提交后分配边界

### 改动与思路

- 为每个 Engine 增加最多一个 CompanionListener，提供 start／stop／info JSON ABI。同配置活动实例幂等、异配置返回 Busy、停止后新建；close／destroy 先取消并 join，再关闭判题任务。缓冲配额和有界响应存储先于绑定／停止，保留全局句柄锁与实例锁的正确顺序。
- 独立审查发现请求 DOM 析构可在发布后再次分配，以及 POSIX rename 后 parent_path／诊断／摘要分配会隐藏真实替换。启动、接纳、确认与会话保存提前提取并清理 DOM；会话保存复用有限回应编码，文件事务在提交前准备路径／异常消息、摘要和诊断存储，提交后使用移动及预留容量。
- 新 ABI 回归测试覆盖严格配置、配额满无副作用、真实 HTTP 持久接纳、取消／端口冲突／并发生命周期和调用线程发布后禁止分配。Windows 两个手工 cl 测试链接入口补齐显式 Winsock 库；尚未纳入 Windows Companion 测试阶段与界面草稿。中文 API、HTTP、会话及状态文档同步。

### 验证与范围

- 根完整普通和 C／C++ 全归档严格警告 -Werror ASan／UBSan 各17/17通过，日志 out/core/verification/listener-root-ctest-final3.log 与 listener-root-sanitize-ctest-final3.log。
- 独立44项检查全通过，含6次链接和38次执行；故障以实际绑定端口、已发布buffer和真实文件inode替换定位，覆盖四类发布、三个实际替换、7个绑定后分配点、停止与写后未知持久性。根复核所有源SHA与证据一致，原失败保留在 out/research/listener-abi-review，最终 verification-fixed.json。
- Apple ASan detect_leaks=0，不声称LSan、最低系统或Windows原生验收。macOS／Windows Companion UI仍在独立复验，未纳入此提交；Windows完整宿主CI和目标Windows10／IME／UU／DPI／虚拟桌面继续分别验证。


## 2026-11-17T04:10:39+08:00 — Windows 原生收件箱、显式监听与验证脚本集成

### 改动与思路

- CompanionModel集中配置、存储owner、来源能力、有界预览和导入delta校验；CompanionWorker用有界后台队列执行真实C ABI并关闭join。MainWindow增加独立Inbox页、文件导入、刷新／分页、显式start／stop与Apply；只有真实恢复回执持久化之后才mark Applied。英文产品文案放原生resw，配置与状态映射使用版本化JSON。
- 持久Inbox owner与恢复另存位置解耦，源／恢复／Inbox所有别名保护、来源普通Run门禁、异步prepare后合并最新用户编辑、关闭协调器和最后版本lease均接入。Apply同步delta完成后释放自身operation，最后恢复保存仍有独占捕获条件。
- 独立复审发现未改Loaded MAX-1启动会自动耗尽版本及首owner用掉最终预算。基线改从实际before-prepare记录生成，真实normalization仍消耗successor；首未持久owner在等待实际在途保存结束后先检查两版本预算，不留只保存身份却无法导入的部分结果。
- PowerShell build schema4与verify schema3新增Companion编译／执行／通过字段并纳入自动成功条件，失败仍保留阶段结果。新增5项Companion人工场景，完整20项默认not_run／passed:null；Activation仅为启动请求。中文Windows说明及状态同步。

### 验证与范围

- 根实际严格普通／完整Core两侧ASan+UBSan六组编译与执行通过，证据 out/windows/research/root-companion；作者完整TSan六组通过，companion-boundary-tsan-validation.json。独立原两P2的普通／ASan探针复验通过，覆盖实际Loaded内容不写、真实normalization写MAX、未持久owner无副作用拒绝和已持久owner最后Apply／回执／mark／重放，证据companion-review/fixed-verification.json。
- 独立Windows脚本11项检查通过，包括4文件PowerShell7 parser、隔离macOS真实拒绝、成功／三字段失败／跨架构／阶段失败fixture和AST架构门禁；源码SHA一致，证据script-companion-audit/verification.json。fixture只替换隔离build输出，不代表MSVC或UI。
- 上一真实6fc3606 CI的WindowsServer2022 x64 Debug／Release已通过Core17/17、Runner／Session、WinUIEdit与完整宿主，报告归档out/windows/ci/43945292954。本提交新增WinUI面板尚待本次CI；目标Windows10、真实扩展、IME／UU／DPI／虚拟桌面仍须脚本实测，不把macOS便携检查当作Windows验收。


## 2026-11-17T11:20:03+08:00 — 修复 Windows Companion 编译单位的类型作用域

- a4d08e3真实Server2022 x64 Debug／Release已通过Core17/17、Runner／Session／Companion六组与WinUIEdit；新增MainWindow.Companion.cpp宿主编译失败，全部首发C2653是UiStrings未导入，后续format／text类型错误为同一未解析类型的表达式失败。原完整日志与阶段报告保留out/windows/ci/43947075390，root-summary.json明确宿主未通过。
- 新编译单位与既有MainWindow.xaml.cpp采用相同的using cpn::windows::UiStrings，保持UiStrings.h的正式命名空间、资源格式化及原生头依赖；不复制格式化函数或屏蔽编译错误。根核对正式声明和头引用，whitespace检查通过。
- 本机仍为macOS ARM64，未做MSVC；完整宿主由本次提交的CI复验，目标Windows10／IME／UU／DPI和原生扩展继续由脚本实测。macOS收件箱和跨标签结果修复未纳入本提交。


## 2026-11-17T12:41:43+08:00 — macOS Companion 收件箱、最终版本事务与文档结果归属

### 改动与思路

- 完成上一会话遗留的 macOS 原生文件收件箱：四个 C ABI 的 Swift actor 桥接、版本化模型／严格来源与回执校验、原生英文资源、独立收件箱 sheet 和有界预览。首次接纳前持久绑定稳定 Inbox 路径，恢复另存与重启沿用同一 owner；Apply 合并最新用户编辑，恢复文件实际保存文档和回执后才 mark Applied。重复／更新／删除防重放、来源普通运行能力和存储别名保护均接入。macOS 此次不含原生 HTTP 启停。
- PersistenceGate 在异步持久操作期间持有唯一 token，最终 workspace 提交排他捕获真实 native buffer 并冻结完整记录；MAX 文档／工作区精确恢复只读，未改 MAX 重新核对实际文件后可关闭。最后文档移除先完成候选模型，失败原位保留同一编辑器／Redo，已替换 MAX 时保留精确空记录，不产生幽灵标签。
- RunController 按字节文档身份及独立运行对象保留状态／结果；切换标签不串台，移除或恢复替换释放记录并取消，晚事件不能重建旧结果。失败关闭保留结果，同 ID 新会话不继承旧任务。
- 本轮独立审查真实复现源写入 B 期间最后编辑 C 达文档 MAX 后，已完成 I/O 的保存点被只读门禁拒绝。SourceSaveLease 仅在可变时为 exact 快照发放，成功按同一 live 凭证单次登记 B 的保存点／另存路径，失败撤销；native capture 后再次检查新写入资格，避免 deferred capture 达 MAX 后仍开始 I/O。已有 workspace operation 覆盖完成确认，最终恢复捕获等待真实保存点。

### 验证与范围

- 实际主机 macOS27.0.1 arm64／Xcode27.2。最终完整 Swift 测试70项（模型8＋原生47＋桥接15）通过；真实NSFileCoordinator的B／C到文档MAX同路径及Save As、失败重试、deferred capture和凭证隔离回归通过。独立原失败probe修复复验退出0，磁盘B、模型C/MAX、恢复保存点B准确；独立跨标签／晚事件／同ID／只读运行与凭证静态复核通过。
- 独立目录的前台CUA通过系统选择器接纳basic与unsupported，Pending→实际恢复回执→Applied；原生未保存解答运行7+8样例AC，不兼容模式禁用Run All；退出重启保留源码／样例／两个Applied，再Apply不新增文档。逐字节核对fixture、两个回执、稳定ID与原三文档通过。前台收件箱流程在最后源写入lease修复前执行，随后最终70项与原探针验证修复，重新打包／LaunchServices进程验证及严格codesign通过；最初因测试sheet未关而退出75的脚本记录保留，正常退出后重跑成功。
- 精简证据：out/macos/session-resume-verification/verification.json、session-resume-review/verification.json、run-results-review/verification.json；前轮final-audit的MAX／关闭／备份冲突证据保留。源码／资源不修改研究子模块。中文README／状态／claims更新。
- 独立核验57f4fe7的Windows CI https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44009461078 ：实际Server2022／PowerShell7.6.10，两配置各21阶段、Core17/17、Runner／Session／Companion和完整宿主通过。out/windows/ci/44009461078/ci-readonly-audit保留报告与SHA；20个人工场景均not_run／passed:null。未声称Windows10、最低macOS／Intel、系统IME／UU／DPI／虚拟桌面、浏览器扩展端到端或性能预算通过；启动／内存／编辑性能测量继续作为后续工作。



## 2026-11-18T02:42:25+08:00 — 接手整合 macOS 26 工具链／状态栏索引并完成 SwiftUI 工作区 UI/UX 重构

### 改动与思路

- 整合上一会话在途的 Xcode 27／macOS 26.0 工具链与构建核验：`Package.swift` 和 `script/macos_toolchain.sh` 统一读取 `AppMetadata.plist` 的最低系统版本 `26.0`，固定 `XcodeDefault` 工具链与 SwiftPM `native` 构建系统；当默认 `out/core/dev` 缓存的编译器／SDK／部署目标变化时自动清理缓存重建，并在 `test_macos.sh` 中补建 `cpn_checker_helper`。`script/verify_macos_build.py` 在退出旧实例前核对 Core 归档全部对象与最终应用二进制的 `LC_BUILD_VERSION`（`minos 26.0`、当前 SDK）。
- 整合状态栏 `TextLineIndex` 稀疏 64 单元 UTF-16 位集行列索引：`SourceDocument` 按已提交 `revision` 缓存单份稀疏块数组，避免每次光标变化对整份文本执行两次 UTF-16 前缀与逆序扫描；提供 `tools/macos/cursor_position_benchmark.sh` 独立 `-O` 局部基准入口。
- 重构 SwiftUI 工作区、导航、菜单与快捷键体验：
  - `CompanionController` 按 `importID` 与 `documentID` 缓存已解码 `CompanionPreview`，消除列表重绘时的重复 JSON 解析；`Workspace` 在不修改会话契约、不占用每所有者 16 条持久化偏好槽位的前提下，为未保存导入文档自动呈现题目标题、比赛分组与时限／内存副标题，并对多个空白未命名文档自动编号。
  - 侧栏补充每文档运行进度／判题汇总胶囊（选中态自动切换高对比前景色）、悬停关闭非活动／活动标签、完整右键菜单（Save／Save As／Reveal in Finder／Open Copy in Other Editor／Close）与底部新建／打开工具条。
  - 工具栏与菜单栏新增 `New Document`、`Run` 菜单及完整快捷键（`⌘R` Run All、`⌘.` Cancel Run、`⌘⇧T` Add Test、`⌘⇧Y` 折叠／展开底部测试面板、`⌘⇧I` Companion Inbox、`⌘⌥L` Wrap Lines、`⌘⇧M` Show Minimap）与悬停提示；底部面板显隐保持 `VSplitView` 内 `NativeEditorDeck` 结构身份不变，不卸载原生编辑器或清空 `UndoManager` 历史，且在隐藏面板时触发 `⌘R` 自动展开并运行。
- 重构 `RunPanelView`、`CompanionInboxView`、`ConfigurationJSONSheet` 并修复 `STTextView` 深色模式：
  - 修复原工具链齿轮 `Menu` 未固定尺寸横向拉伸占满半屏、空样例时底部面板垂直居中产生大面积留白、子工具栏按钮挤压换行等真实布局缺陷；收紧侧栏与左右分栏最小宽度预算以适配 `720pt` 最小窗口宽度。
  - 样例编辑采用 `ViewThatFits` 自适应双栏并排 `Input`／`Expected Output` 代码卡片，支持字节统计、一键复制、复制样例及未启用答案比较时的引导占位；结果区提供语义化 `VerdictBadge`（`AC`／`WA`／`TLE`／`OLE`／`RE`／`CE`／`CheckerError`／`Unchecked`／`Cancelled`）、判题汇总横幅、编译失败默认展开的编译输出卡片与带复制按钮的等宽输出块。
  - Companion 收件箱新增 `All`／`Pending`／`Applied` 分段筛选，将题目标题、状态、来源元数据和主操作 `Apply to Workspace` 固定在右侧详情顶部，下方样例改为双栏等宽代码块预览；JSON 配置窗口统一头部说明与内联错误横幅，保留单一 `NSTextView` 与原生 `Escape`／`Return` 快捷键语义。
  - 视觉快照核验发现深色模式（`.darkAqua`）下 `STTextView` 标识符文本发黑不可见且滚动画布底部发白：在 `EditorContainer.viewDidChangeEffectiveAppearance` 中接入外观回调，通过 `effectiveAppearance.performAsCurrentDrawingAppearance` 动态同步 `textBackgroundColor`、`textColor`、`insertionPointColor` 与词法渲染属性，未引入任何延时技巧。

### 验证与范围

- 实际执行主机：macOS 27.0.1（26A434）arm64、Xcode 27.2（27B52）、Swift 6.4.2、Apple Clang 21、macOS SDK 27.2。本轮所有验证均为 macOS 主机验证，不包含也不代表 Windows 目标机验证。
- 共享 Core：在 `macos_toolchain.sh` 工具链环境下构建并执行 `ctest --test-dir out/core/dev --output-on-failure`，17/17 项测试全部通过（含真实 C++ 编译的 `batch` 测试）。
- Swift 测试套件：执行 `./script/test_macos.sh`，15 个套件共 80 项测试全部通过（新增 `TextPositionTests`、`CursorPositionTests` 与覆盖智能标题／面板折叠保留原生编辑器身份与撤销栈／后台标签关闭／判题汇总优先级／真实离屏快照渲染的 `WorkspaceUXTests`）。
- 性能局部基准与构建产物核验：`./tools/macos/cursor_position_benchmark.sh` 生成 `out/macos/cursor-position-perf/benchmark.json`（约 16 MiB 多行文本近文件尾查询由旧路径双次扫描 p50 约 105–238 ms 降至同版本缓存查询 p50 约 68 ns，无 LF 单长行逻辑索引载荷为 0 字节）；`script/verify_macos_build.py` 核对 15 个 Core 对象与最终可执行文件均为 `minos 26.0`、`sdk 27.2`，回执写入 `out/macos/build-verification.json`。
- 真实应用打包、签名与界面快照核验：使用独立恢复文件 `out/macos/ux-verification/workspace.json` 执行 `./script/build_and_run.sh --verify`、严格 `codesign --verify --strict` 与正常 `AppLifecycle quit` 全部退出 0；真实 AppKit／SwiftUI 渲染快照保存在 `out/macos/layout-audit/`（覆盖浅色／深色工作区、非 stdio 空样例门禁、Companion 收件箱与配置弹窗）。上游研究子模块 `references/cpeditor` 保持干净未修改；macOS 26 实机、Intel、系统中文输入法候选窗口、原生 HTTP 监听界面及性能预算仍待后续目标矩阵验收。

## 2026-11-18T14:51:32+08:00 macOS 原生应用产品化重构：仿上游左编右测布局、去内部原型暴露与双编辑器视觉修复

### 改动与思路

- **工作区结构与视图模式对齐上游 CP Editor（消除内外边距挤压）**：
  - 将原先的“左栏文档列表 + 编辑器 + 底部运行面板”三层堆叠改为原生**顶部文档标签栏**（`DocumentTabBar`）+ **左编右测水平分栏**（`WorkspaceSplitContainer`，自定义 `SplitResizeHandle`）。
  - 在 `Workspace` 中新增 `WorkspaceLayoutMode`（`editorOnly` / `split` / `ioOnly`，保留 `isRunPanelVisible` 兼容计算属性），对应快捷键 `⌃⌘1` / `⌃⌘2` / `⌃⌘3` 与 `⌘⇧Y`。分栏容器通过保持 `leftEditorPane` 始终挂载在视图树中且宽度不为 0 来确保切换视图模式时不卸载 `NativeEditorDeck`、不丢失 `NSTextView`／`STTextView` 实例与 `UndoManager` 撤销栈，并支持 `Save All`（`⌘⌥S`）、`Close Saved Tabs`（`⌘⌥W`）与 `closeOtherDocuments(keeping:)`。
  - 修复 `NativeEditorSession` 中 `NSHostingView`（设置 `sizingOptions = []` 与 `safeAreaRegions = []`）及 `STTextView` 滚动画布（`automaticallyAdjustsContentInsets = false`）引起的额外系统内边距／安全区漂移问题；在 `CodeEditorSurface` 中注入随 `@Environment(\.colorScheme)` 切换的 `@MainActor` 静态 `Theme` 常量，彻底消除 `CodeEditorView` 在深色模式下呈现纯白画布的视觉缺陷。
- **产品化去原型化与菜单收拢**：
  - 移除 `Editor` 顶层菜单、顶层 `Recovery` 调试菜单以及“New Document with STTextView / CodeEditorView”等暴露内部组件名的文案（保留底层 `--editor` 启动参数及内部兼容 API 以不破坏既有验证测试）；将恢复入口收拢至 `File → Workspace Recovery ▸`。
  - 工具栏与菜单聚焦编程竞赛高频动作：简洁语言／工具链菜单、`Run`／`Stop`、收件箱触发器与三段式视图切换；新增内置 `macos-clang-cpp20.json`（并在 `running.json` 注册），`ToolchainProfile` 对常用工具链返回人类可读名称（如 `C++17 (Clang)`、`C++20 (Clang)`）。
- **右侧运行面板、双模配置表与收件箱视觉精修**：
  - `RunPanelView` 重构为右侧窄幅适配布局：紧凑顶栏、`Checker:` 选择菜单、按需展开的 `CompilerOutputBanner`、统一 `TestCaseCardView`（在宽幅并排、`780×520` 紧凑窗口自动切换为竖向堆叠 `Input` / `Expected Output`，下方内联展示 `Output`／stderr／独立 checker 诊断与 `Use Output as Expected` 一键采纳）以及 `More` 批量测试动作菜单。
  - 新增 `ConfigurationSheet` 提供分组原生表单（`Visual`）与原始 `JSON` 切换视图，协议读取与更新经由 `NativeCoreBridge`（`WireModels.swift`、`CheckerConfiguration.swift`）无损保留既有未知 JSON 字段。
  - `CompanionInboxView` 取消触发非焦点黑底高对比的系统 `List` 与 `HSplitView`，改为干净的 `HStack` + 可选中卡片视图；补充与更新 `Localizable.strings` 本地化键。

### 验证与范围

- **实际执行主机**：macOS 27.0.1（26A434）arm64、Xcode 27.2（27B52）、Swift 6.4.2、Apple Clang 21、macOS SDK 27.2。所有验证均为 macOS 主机结果，不代表 Windows 10 22H2 或 macOS 26 实机验证。
- **共享 Core CTest**：在 `script/macos_toolchain.sh` 环境下执行 `ctest --test-dir out/core/dev --output-on-failure`，17/17 项全部通过（Core C++ 代码未改）。
- **Swift 单元测试与离屏界面审计**：执行 `CPN_CORE_PREBUILT=1 CPN_LAYOUT_AUDIT_DIR="$PWD/out/macos/layout-audit" ./script/test_macos.sh`，15 个套件共 81 项测试全部通过；导出并逐张视觉核查 `out/macos/layout-audit/` 下全部 9 张真实 AppKit／SwiftUI 渲染 PNG（覆盖 `CodeEditorView` 与 `STTextView` 浅色／深色、紧凑 `780×520`、`Tests & Output Only` 模式、CE 展开横幅、非 stdio 空状态、Companion 收件箱以及 Toolchain／Checker Visual 配置窗口），无黑底选中、无暗色白底、无按钮挤压与内部组件词汇泄露。
- **真实应用打包、签名与启动**：执行 `./script/build_and_run.sh --verify` 与 `codesign --verify --strict "$PWD/out/macos/CPEditorNative.app"` 全部退出 0，15 个 Core 对象与最终二进制均通过 `LC_BUILD_VERSION`（`minos 26.0`、`sdk 27.2`）核验，应用已启动（PID 97045）并保持运行供检查；上游子模块 `references/cpeditor` 保持干净未修改。

## 2026-11-18T19:04:34+08:00｜接手 Antigravity：macOS 原生设置

- 接续 Antigravity macOS 会话 `a6a09159-88fc-44ba-a826-835df151018a` 的已提交基线 `5710608`。保留左编右测工作区和英文默认界面，新增可由应用菜单、`⌘,` 和齿轮打开的 Settings，分为 General、Editor、Run。
- 设置和主窗口共用同一个 `Workspace`。应用外观通过系统偏好独立保存，布局只作用于当前窗口；换行、缩略图、工具链及判题继续使用版本化工作区恢复契约，不复制协议字段。冻结或忙碌时按原有持久化边界禁用设置修改。
- 工具栏、Run 菜单与 checker 入口复用 Settings 中的 Visual／JSON 表单。选择工具链立即绑定当前可编辑文档，不必先运行；配置 checker 与启用 checker 分开处理，取消首次配置保持关闭。运行错误由工作区显示，不再依赖右侧测试面板是否可见。
- 自动验证：macOS 27.0.1 arm64、Xcode 27.2、部署下限 macOS 26.0。完整 Swift 复跑 84/84，单独复跑 RunResultsTests 4/4；Swift 首轮有一个 RunResultsTests 失败，未保留断言，未确认原因。Core 在仓库指定工具链环境下 17/17；未加载工具链环境直接执行 CTest 时，真实编译测试失败。日志在 `out/macos/settings-audit/`。
- 真实应用：打包、严格签名核验及启动通过。使用独立恢复文件验证 `⌘,`、齿轮、Run 菜单直达、三页显示、深浅色即时联动及重启恢复、换行恢复、首次 checker 配置取消及显式启用。未修改 Windows 或上游参考子模块；Windows 10 22H2 和 macOS 26 实机未验证。

## 2026-11-18T22:06:02+08:00 — macOS Core 验证入口与持续集成

- Core 的 `batch` 测试会直接调起已配置的 C++ 编译器。macOS 下由 CTest 将配置时选定的 SDK 路径传给该测试，默认 SDK 通过 `xcrun` 解析。开发者直接按根 README 运行 CTest 即可执行真实编译用例。
- 新增 `xcode-27` ARM64 工作流，用项目已有入口运行 Swift 测试、Core CTest、应用包构建和临时签名核验。保留通过或失败日志及 Mach-O 构建回执，触发路径包含共享契约样例。
- 在 macOS 27.0.1 arm64、Xcode 27.2 上，从未载入仓库工具链环境的终端配置、构建并运行 CTest，17 项全部通过。工作流 YAML 已解析并核对提交和 PR 触发路径。GitHub runner 的实测结果在本次提交推送后查验。

## 2026-11-18T22:18:50+08:00 — 修复 macOS 持续集成的 Bash 兼容性

- 首轮 macOS runner 使用 Xcode 27.1。Core CTest 执行成功，Swift 入口在 macOS 系统 Bash 3.2 的 `nounset` 模式下展开空数组时报错，应用包阶段未执行。见 [Actions 44320586299](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44320586299)。
- 将可变参数追加到始终含有必需项的命令数组，用 `"$@"` 原样转发可选目标。用系统 `/bin/bash -euo pipefail` 校验新建构建目录、附加目标、只构建默认目标和预编译 Core 的命令分支。新提交推送后复验 Actions。

## 2026-11-18T22:41:41+08:00 — 修复 macOS 判题结果、工具链与工作区恢复

- 判题历史以提交的源码、路径、样例、工具链、比较方式和 checker 为依据标注过期。期望输出回填仅接收当前运行中完整、正常退出的文本输出。取消请求使用单次运行身份，跨越提交前后的异步边界。
- 工具链配置在应用和导入前复用 Core 校验，并检查工作区偏好容量。恢复旧会话时回退失效工具链，保留源码和样例。共享 ABI 新增校验和会话容量查询，磁盘会话结构沿用版本 1。
- macOS 恢复端使用 Core 支持的较大请求容量，新文档准入检查 Core 字节与计数限制。编辑后容量超限时保留上次有效快照，允许通过缩减内容、逐步关标签恢复保存。主线程比较结构化快照，共用已提交源码摘要。JSON 转义后的大小由 Core 在写入前最终校验。
- macOS 27.0.1 arm64、Xcode 27.2 本机 Swift 91/91、Core 17/17。磁盘空间不足中断过一次验证，调整编译缓存后完整复跑成功。应用包临时签名和启动通过，独立恢复文件校验了源码与摘要。真实界面验证样例 AC → 修改期望后 Outdated → 复跑 WA → 回填完整输出后 AC，并正常退出。日志位于 `out/macos/stability-audit/`。
- 前轮 CI 修复 Bash 后通过 Core，Swift 暴露出恢复导出测试的 5 秒锁等待与调度竞争。本轮用显式开始信号和独立测试锁预算修复，生产超时仍由现有资源配置。参见 [Actions 44322892115](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44322892115)。最低系统 macOS 26、发布签名、公证和整应用性能仍待验收。

## 2026-11-18T22:50:17+08:00 — 补录 macOS 持续集成通过证据

- [Actions 44327079021](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44327079021) 验证 `e199f0a`，Xcode 27.1／SDK 27.0 的 ARM64 runner 通过 Swift 91/91、Core CTest 17/17、应用包构建和严格签名校验。核对归档日志和 Mach-O 回执后更新实施状态。

## 2026-11-20T01:03:45+08:00 — macOS GNU C++、常显样例三栏和原生编辑辅助

- 定位 `bits/stdc++.h` 失败原因为仅有 Apple Clang 工具链。新增版本化 GCC 发现配置、GNU C++17／20 模板，按本机可执行文件动态解析版本与路径，默认要求 GNU G++；旧工作区补入新增配置并保留已有选择。没有 GCC 时阻止默认运行并提示安装，不自动回退 Clang；未注入伪造头文件或混用 C++ 标准库。
- 测试卡片在运行前即显示 Input、Expected Output、Output，宽面板并列、窄面板纵排。输出限高滚动，空输出和未启用校验的期望编辑框始终可见。
- 语言资源声明配对字符与缩进。两种原生编辑器共用纯编辑计划和 AppKit 输入适配器，实现即时括号／引号配对、包裹选区、闭合字符跳过、成对删除、大括号内换行及 Tab／Shift-Tab 缩进。修改经过原生文本接口和独立撤销分组；marked text、多光标及粘贴交给原生组件，未改依赖或上游参考源码。
- macOS 27.0.1 arm64／Xcode 27.2 本机 GNU G++ 必需模式下完整 Swift 101/101 通过（18 套件），包含缺少 G++ 时阻止默认运行及安装后恢复配置的回归测试。新增测试覆盖 Unicode 选区、CRLF、多行缩进、注释／字符串／转义、两个编辑器的撤销和输入法隔离、编译器发现、旧配置恢复与 Core 实际编译 `bits/stdc++.h` 得到 AC。初轮修复 CRLF 被当作单个字素造成的缩进判断错误，以及测试自身关闭自动撤销分组后未给 marked text 开组的问题。
- 导出并检查 1240×780 与 780×520 原生布局；真实应用验证 GNU C++ 样例 AC、运行前可见三栏、键盘输入即时配对、跳过闭括号、成对删除、大括号换行及单步撤销，并保留输入法原生全角输入。已在用户原工作区把当前 test1.cpp 切换至 G++，原样输入 1 2 输出 3；期望输出原本关闭，因此状态为 Unchecked。构建、启动、严格临时签名检查通过，日志和渲染图位于 `out/macos/editing-audit/`，完整测试日志为 `out/macos/editing-full.log`。
- macOS CI 新增 Homebrew GCC 准备与必需模式，防止 GNU 兼容性用例因缺少编译器而跳过。推送后核对持续集成结果。本次未做 Windows 主机验证，也未接入语义补全／LSP。

## 2026-11-20T01:21:21+08:00 — 补强 G++ 缺失状态与安装后恢复

- 缺少 G++ 时按配置身份和编译器路径禁用运行，修改编译参数、超时不会解除缺失状态。安装后恢复待解析配置时只替换编译器路径，保留自定义参数和限制。
- 本机 macOS G++ 专项 5/5 通过，包含修改参数后的禁止运行和安装后的参数保留，日志为 `out/macos/editing-audit/gcc-required.log`。

## 2026-11-20T01:28:13+08:00 — G++ 与编辑体验持续集成通过

- [Actions 44576315420](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44576315420) 对最终代码 `ac67d41` 验证通过，Swift 101/101、Core 17/17、应用打包及严格签名检查全部成功，G++ 必需模式实际编译了 `bits/stdc++.h` 用例。原功能提交 `bc39184` 的 [Actions 44575208398](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/44575208398) 同样全绿。最终本地应用已构建并恢复原工作区，G++ 选择在重启后保留。

## 2026-11-20T01:55:26+08:00 — 准备 v0.1.0 首个预览发布

- 按用户请求创建 v0.1.0 发布，采用自然英文说明功能、安装前提与已知边界，GitHub 标记为预览版。标签包含本次中文发布记录；不修改应用版本或业务代码。
- 从当前固定源码构建 macOS arm64 优化包，Core 17/17、Swift 编辑器与运行器专项 21/21，GNU G++ 实际编译运行通过。完整代码基线 CI 为 Swift 101/101、Core 17/17。
- 附带应用 ZIP、SHA-256、许可证、依赖锁定、源码与重建脚本；解压后签名有效，独立实例启动、恢复保存与退出检查通过。额外的窗口读取因 Codex computer-use 服务退出未完成，未将其报告为 GUI 验收；已有原生集成测试与前轮真实界面证据仍适用。
- 发布范围和证据见 docs/releases/v0.1.0.md。应用未公证，macOS 26、Intel 与 Windows 10 GUI 未补做验证；本轮仅提供 macOS 下载。

## 2026-11-23T18:53:53+08:00 — v0.1.0 后 macOS 编辑与 G++ 恢复回归

- 从发布基线补充 7 项有失败证据的边界回归。修复单行选区 Tab 替换源码、Shift-Tab 末行覆盖／端点映射、字符串边界引号误删、无匹配上下文时跳过闭括号、十六进制分隔符与未闭合普通字符串干扰后续输入，以及 CR／混合换行回车格式。配对仍使用语言资源，数字识别复用语言模式，编辑仍走原生撤销接口。
- 默认 G++ 的已保存版本路径若在配置管理目录内被升级移除，恢复时重新解析可用版本并保留编译参数／限制。原版本仍存在时保留选择，自定义目录路径不改；完全卸载时恢复缺失提示和运行门禁。
- macOS 27.0.1 arm64／Xcode 27.2 本机 Debug Swift 108/108、Core 17/17、Release 编辑／工具链／运行器专项 28/28 通过。真实窗口验证 Input／Expected／Output 常显，GNU G++ AC → 单行选区缩进 → 撤销 → 复跑 AC；构建与严格临时签名校验通过。原生夹具的一次失败源于挂载后尚未真实选中文本，已在夹具中改为原生选区操作，不在产品引入延时。
- 复现与修复矩阵见 docs/regressions/macos-post-v0.1.0.md；日志在 out/macos/post-release-regression/。同步更新状态文档与 macOS 说明；本次不移动 v0.1.0 标签、不替换发布资产。推送后继续核验该提交的 macOS CI。

## 2026-11-23T19:01:10+08:00 — 补录发布后回归 CI 通过证据

- [Actions 45160293245](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/45160293245) 对 `84bdd71` 验证 Swift 108/108、Core 17/17、应用包与严格签名全部成功，核对远端完整日志确认真实 G++ 和升级路径恢复用例均执行通过。更新回归矩阵和实施状态，未移动发布标签。

## 2026-11-24T12:38:23+08:00 — 扁平化 macOS 右侧测试与详情面板，消除卡片嵌套

- 移除外层圆角卡片套内层三栏圆角框的双重容器嵌套：在 `WorkspaceComponents.swift` 抽离共享视觉规范 `PanelSurfaceStyle`、`panelSurfaceWell`、`PanelCellHeaderBar` 与 `PanelBytesContent`，并将 `CodeBlockBox` 标题与操作栏整合进单一容器顶部的 24 pt 细灰条内，消除外部漂浮标题与重复描边。
- 扁平化 `RunPanelView`：将顶部标题栏与判题模式栏合并为统一 `.bar` 顶部工具区，移除未运行计数胶囊底色与冗余灰色下拉底框，对 `more_actions` 隐藏冗余菜单指示器并保留判题模式菜单原生单一展开箭头；将 `TestCaseCardView` 与 `RemovedTestResultCard` 改为全宽贴边分段（`TestCaseSectionView` 与 `RemovedTestResultRow`），仅在已判题时于左侧显示 3 pt 状态色条，内部 Input／Expected Output／Output 合并为单层细线分隔的等高网格（窄窗口通过 `ViewThatFits` 自动退回竖排堆叠），并保留 Expected Output 为空时直接输入即启用的交互。
- 修复此前已判题样例即使无 `stderr`、截断或诊断信息仍渲染底部多余空分割线的问题（通过 `hasDiagnostics` 门控），并将 `CheckerDiagnosticsView` 由灰底卡片改为 2 pt 左侧导引线；同步扁平化 `CompanionInboxView` 右侧详情栏样例区为贴边分段与单层双栏网格。
- 实际执行主机：macOS 27.0.1（26A434）arm64、Xcode 27.2（27B52）、Swift 6.4.2（本次未在 Windows 主机执行或验证）。最终代码后运行 `./script/test_macos.sh` 全量 18 个套件共 108 项测试全部通过；通过 `WorkspaceUXTests.renderLayoutAuditSnapshotsWhenRequested`（含新增的 `10-cev-unchecked-stderr-light.png`）导出并逐张人工核验浅色／深色、CE 编译错、780×520 窄屏、仅 IO 视图、空状态、Companion 详情与 stderr／Unchecked 渲染快照（位于 `out/macos/right-panel-audit/`）；执行 `./script/build_and_run.sh --verify` 打包真实应用并通过 `codesign --verify --strict` 与 `AppLifecycle quit` 退出校验。`references/cpeditor` 子模块保持未修改。

## 2026-11-25T00:28:18+08:00 — 区分编译与运行操作并按 Xcode 风格优化按钮控件

- **核心协议与运行模式分离**：在版本化 Core 批处理契约（`core/include/cpn/batch.hpp`、`core/src/services/json.cpp`、`core/src/services/batch.cpp`、`core/src/services/jobs.cpp`、`docs/core-api.md`）中向后兼容地新增可选 `mode`（默认 `compile_and_run`，支持 `compile_only` 与 `run_only`）和绝对路径 `artifact_path`。`compile_only` 与 `compile_and_run` 可将编译生成的可执行文件原子导出至托管产物路径，并在 `compile_only` 成功后结束批次；`run_only` 跳过编译步骤直接执行该产物（在检查缺失产物前将 `build_outcome` 置为 `NotRequired`，避免误归类为编译失败），并在 `tests/core/json_tests.cpp` 与 `tests/core/batch_tests.cpp` 补充严格校验、无编译器运行及产物刷新的单元测试。
- **macOS 桥接、命令与产物生命周期**：更新 `WireModels.swift`、`RunController.swift`、`Workspace.swift`、`EditorCommands.swift` 与 `Localizable.strings`，为每份文档维护隔离的托管临时产物目录与绑定 `(源码快照, 工具链)` 的产物缓存，并在清理与关闭时回收；主菜单与快捷操作正式区分 **Compile**（`⌘B`）、**Run Without Compiling**（`⌃⌘R`）、**Compile and Run**（`⌘R`）及 **Stop**（`⌘.`）。仅增改测试用例时 `Run` 会复用已有编译产物且 `resultIsCurrent` 仍基于已编译快照保持有效，修改源码后提示构建已过时并保留按旧构建运行或一键重编；解释型工具链（`buildExecutable == nil`）自动隐藏/禁用独立 Compile 入口。同步修复 `VerdictDescriptor.summary` 与 `RunPanelView` 将 `NotRequired` 误判为 `CE` 的问题、支持无测试仅编译完成时显示绿色 `Compiled` 状态及耗时，并精简内建 GCC 工具链显示名称（去除重复 `(GNU) (GCC)` 与内建 ID 后缀）。
- **Xcode 风格工具栏与按钮控件优化**：将主窗口工具栏切换为 `.windowToolbarStyle(.unified)`（`CPEditorNativeApp.swift`），参照 Xcode 布局重构 `WorkspaceView.swift` 工具栏分组（左 `.navigation` 仅保留传输控制按钮，中 `.principal` 显示工具链选择菜单，右 `.primaryAction` 通过 `ToolbarSpacer(.fixed, placement: .primaryAction)` 分隔文件操作、Companion／设置与编辑器布局切换三组，移除工具栏 `.borderedProminent` 强调填充）；统一 `RunPanelView.swift`、`WorkspaceComponents.swift`、`CompanionInboxView.swift` 与 `WorkspaceView.swift` 中按钮的 `.buttonBorderShape(.roundedRectangle(radius:))` 比例，新增可悬停方形图标按钮 `PanelIconButton`（测试面板顶栏 `24×24`、`TestCaseSectionView` 行内 `22×22`、`CopyTextButton` `16×16`），以 `ViewThatFits` 自适应排列测试面板的 `Compile`／`Run`／`Compile & Run` 操作组，并收紧 `PanelCellHeaderBar` 留白避免窄栏标题截断。
- **验证与范围**：实际执行主机为 `macOS 27.0.1（26A434）arm64`、`Xcode 27.2（27B52）`、`Swift 6.4.2`（本次未在 Windows 主机执行或验证）。最终代码后运行 Core 全量构建与 `ctest` 17/17 全部通过，运行 `./script/test_macos.sh` 全量 18 个套件共 110 项测试全部通过（含 `compileOnlyExportsArtifactAndRunOnlyReusesItWithoutRecompiling`、`compileAndRunOnlySeparationTracksArtifactsEditsAndCleanup`、工具链 `displayName` 与 `VerdictDescriptor.summary` 新增断言）；通过 `WorkspaceUXTests.renderLayoutAuditSnapshotsWhenRequested` 导出并核验 `out/macos/toolbar-buttons-audit/` 渲染快照（含新增 `11-window-toolbar-light.png`、`12-window-toolbar-dark.png` 与 `13-cev-compile-only-light.png`）；执行 `./script/build_and_run.sh --verify` 打包真实 `.app` 并通过 `codesign --verify --strict` 与 `AppLifecycle quit` 退出校验。`references/cpeditor` 子模块保持未修改。

## 2026-11-25T12:45:04+08:00 — 优化测试样例区宽松度并改为 Output 先行的横向滚动对照布局

- **设计思路与排版重构**：针对分屏模式下三栏均分过挤且先 Expected 后 Output 不便于及时核对实际输出的问题，在 `RunPanelView.swift` 中新增 `TestCaseColumn` 与 `TestCaseGridMetrics`，将列序固定为 **`Input → Output → Expected Output`**（贴合原版 CP Editor 对照顺序与用户要求），并以最低 `220 pt` 列宽构建可横向滚动的等高三栏对照网格（窄屏下保持 220 pt 列宽横向滚动，不在窄宽窗口塌缩成竖排堆叠；宽于 `662 pt` 的仅 IO 视图自动按视口等宽铺满三栏并隐藏横向滚动条）。
- **空间留白与基线对齐**：在 `WorkspaceComponents.swift` 将 `PanelSurfaceStyle.cellHeaderHeight` 从 `24 pt` 调整为 `26 pt`、`CopyTextButton` 尺寸增至 `18×18`，加大 `PanelCellHeaderBar` 与 `PanelBytesContent` 水平/垂直内边距；在 `RunPanelView.swift` 将 `TestCaseSectionView` 的常规/展开编辑高度由 `68/132 pt` 提高到 `112/224 pt`、调整 `ioTextEditor` 内边距使 `Input`/`Output`/`Expected Output` 首行字符对齐同一视觉基线，并将 `outputPane` 明确设为 `ScrollView(.vertical)` 避免截获横向触控板/滚轮滚动。
- **验证与范围**：实际执行主机为 `macOS 27.0.1（26A434）arm64`、`Xcode 27.2（27B52）`、`Swift 6.4.2`（本次未在 Windows 主机执行或验证；未改动 C++ Core 代码）。最终代码后运行 `./script/test_macos.sh` 全量 18 个套件共 111 项测试全部通过（含 `WorkspaceUXTests.testCaseGridOrderAndHorizontalScrollMetrics` 对列序与 `325`/`507`/`662`/`1214 pt` 视口计算边界的断言）；通过 `WorkspaceUXTests.renderLayoutAuditSnapshotsWhenRequested` 导出 `out/macos/testcase-scroll-audit/` 快照并人工核验 `01`/`02`（分屏明暗色 `Input → Output` 舒展且右侧自然露出 `Expected Output` 滚动提示）、`03`（CE 深色）、`04`（780×520 窄屏不塌缩）、`05`（仅 IO 视图三栏等宽铺满）、`07`（Companion 详情未受回归）与 `10`（stderr/Unchecked 诊断与基线对齐）；执行 `./script/build_and_run.sh --verify` 打包真实 `.app` 并通过 `codesign --verify --strict` 与 `AppLifecycle quit` 退出校验。`references/cpeditor` 子模块保持未修改。


## 2026-11-26T16:02:26+08:00 — 重构中文 README、采集真机与运行截图并重建 v0.1.0 预览发布

- **版本策略与协作规则固化**：按用户要求在 `AGENTS.md`、`README.md`、`docs/releases/v0.1.0.md` 与 Release 说明中明确后续版本按 **`0.1.x` 补丁号持续递增**（`v0.1.0` → `v0.1.1` → `v0.1.2`…），未收到明确升级指令前不提升前两位版本号；本轮保持应用版本号 `0.1.0`（`CMakeLists.txt`、`apps/macos/AppMetadata.plist`、`apps/windows/CPEditorNativeWindows/Package.appxmanifest`），基于最新 `main`（包含 `84bdd71`–`8ddde4f` 修复与界面迭代）重建并替换 `v0.1.0` 标签及 GitHub Pre-release 产物与说明。
- **v0.1.0 macOS arm64 Release 构建、测试与打包**：在隔离目录 `out/releases/v0.1.0/` 执行 `./out/releases/v0.1.0/build.sh` 与 `./out/releases/v0.1.0/package.sh`：
  - 实际构建与测试主机：`macOS 27.0.1（26A434）arm64`、`Xcode 27.2（27B52）`、`SDK 27.2`、`Swift 6.4.2`、`Apple Clang 21`、`Homebrew GCC 15.2.0_1`（`/opt/homebrew/bin/g++-15`）。本次未在 Windows 主机执行或验证。
  - CMake `Release` 共享 Core 全部通过 `ctest` **17/17**（4.09s）；`CPN_REQUIRE_GNU_CPP=1` 条件下 SwiftPM `release` 全量测试 **18 个套件 111/111** 全部通过（14.103s），包含真实 `g++-15` 编译运行 `bits/stdc++.h` 用例。
  - `script/verify_macos_build.py` 核对 15 个 Core Mach-O 对象与 `CPEditorNative` 最终可执行文件均为 `arm64`、`minos 26.0`、`sdk 27.2`，`otool -L` 确认仅链接 `/usr/lib/*` 与 `/System/Library/Frameworks/*` 系统库；`plutil -lint`、打包前与解压后 `codesign --verify --strict` 全部通过；生成 `CPEditor-Native-v0.1.0-macos-arm64.zip` 与 `SHA256SUMS.txt`（`bd8d1627a1f1d352a5ccddcbd8ac95cf596f70368008e94bbc69f917030ef8b6`）。
- **真机启动解压包运行与 6 场景窗口截图采集**：在隔离恢复路径 `out/releases/v0.1.0/showcase/workspace.json` 使用共享 Core C ABI 生成纯洁竞赛演示工作区（不触碰用户默认恢复目录，不含本地用户名路径），实际启动解压版 `CPEditorNative.app` 并由 `g++-15` 执行真实编译与运行，通过 `CGWindowListCopyWindowInfo` + `screencapture -l` 采集并逐张视觉核验 6 张原生窗口截图至 `docs/screenshots/`：
  1. `docs/screenshots/macos-light-run-split.png`：浅色分栏主窗口与 `#include <bits/stdc++.h>` 真实 `AC`（30 ms）／`WA`（19 ms）横向对照。
  2. `docs/screenshots/macos-run-io-only.png`：`⌃⌘3` 仅测试与输出视图三栏完整展开（`Input`、`Output`、`Expected Output`）。
  3. `docs/screenshots/macos-companion-inbox.png`：Companion 收件箱（`All (3)` / `Pending (1)` / `Applied (2)`、`Special I/O` 与来源限制元数据）。
  4. `docs/screenshots/macos-settings-toolchain.png`：原生 Settings → Run → Visual 工具链配置弹窗（`macos-gcc-cpp17` 与发现的 `/opt/homebrew/bin/g++-15`）。
  5. `docs/screenshots/macos-dark-run-split.png`：正常退出后以深色外观重启恢复工作区并再次通过 `g++-15` 复跑得到 `AC`（24 ms）／`WA`（7 ms）。
  6. `docs/screenshots/macos-compile-error-dark.png`：深色模式真实 `g++-15` 编译错误诊断（`Compiler Output` `CE` 横幅与 `Standard Error` 定位信息）。
  - 验证完成后两个演示实例均经 `terminate()` 正常退出，`defaults read org.cpeditor.native.macos workspaceAppearance` 确认恢复为 `system`。
- **文档与发布材料更新**：全面重构根目录 `README.md`（融入 6 张真机运行截图、核心能力、校验下载指南、平台状态与 Mermaid 架构图、核对自 `EditorCommands.swift` 的 macOS 快捷键表、构建入口、`0.1.x` 版本规则与完整文档索引），同步更新 `docs/releases/v0.1.0.md`、`docs/status.md` 与 `out/releases/v0.1.0/release-notes.md`；`references/cpeditor` 子模块保持干净未修改。

## 2026-11-26T16:53:49.6819793+08:00 Windows 10 工作站核对 WinUI 3 构建与运行计划

- 在 19045 / SKU 161 x64、PowerShell 7.6.9、VS 2026 Build Tools 18.6.2 上从普通终端执行验证脚本。原入口只接受 VS 2022，且 64 位注册表的 KitsRoot10 指向缺少 Include 的路径。脚本现在在两个注册表视图查找 SDK，按 VS 实例为 Core、WinUIEdit 和宿主选择同代工具集。
- 独立试跑 VS 18 生成器时，64 位 MSBuild 从错误的 KitsRoot10 寻找 ucrtd.lib，导致 CMake 识别编译器失败。让 ucrt.props 沿用开发环境中的 UCRT 根目录后，使用已校验的 Boost 源码重新配置成功，Debug cpn_domain.lib 构建通过。完整 Core 与测试使用 Ninja 生成器。
- x64 Debug 构建并执行 Core CTest 17/17，committed 状态、Runner、Session 与 Companion 桥接测试通过。普通 PowerShell 使用捕获本机编译器及环境的配置调用 cpn-cli，仓库 unicode.cpp 的三个样例均为 AC。初测出现代码页 936 的 C4819；MSVC 配置显式采用 UTF-8 后编译警告消失，另用含空格与中文的路径验证中文和 emoji 字符串逐字节比较为 AC。
- WinUIEdit 锁定的源码、补丁与 NuGet 还原通过。正式入口在 editor-output-properties 得到只有目录的 TargetPath，断言阻止继续；单独执行 Build 在 CppWinRTVerifyKitVersion 复现 MSB8036。实测 WindowsTargetPlatformVersion 为 10.0.26100.0，TargetPlatformVersion 却为 7.0，当前 VS 实例缺少 Windows Store 10.0 项目目标。已在实施计划和 Windows 构建说明补充组件名、复验顺序和签名分发前的工具链跨机检查。
- 本轮机器证据位于 out/windows/x64/Debug/build-result.json、ctest.log、各桥接日志，以及 out/editor-probe-build.log、out/vs-ucrt-domain.log、out/cli-result-utf8.json 和 out/cli-literal-result.json。宿主部署、窗口激活和窗口内 Run All／取消／恢复待补齐主机组件后验收。

## 2026-11-26T16:56:38+08:00 — 优化 macOS 标签栏 UI，强化当前标签与当前页面的视觉对应

- **设计思路与连接式标签栏重构**：
  - 在 `CodeEditorSurface.swift` 新增 `CodeEditorSurface.canvasBackgroundColor(for:)` 作为 `CodeEditorView` 深／浅色画布背景与当前标签表面色的单一真源，并同步更新 `WorkspaceView.leftEditorPane` 背景，消除接缝色差。
  - 在 `WorkspaceView.swift` 新增 `DocumentTabBarMetrics`（`36 pt` 轨道高度、`5 pt` 顶部留白、`31 pt` 选中标签高度、`7 pt` 顶部圆角、`2 pt` 顶部强调条、`96 pt` 最小标签宽度）与 `OpenBottomTabBorderShape`（仅绘左、上圆角与右边，底部完全开放形成 90° T 型衔接）。
  - 重构 `DocumentTabBar` 与 `DocumentTabItem`：采用下沉式凹槽轨道（浅色 `RGB(0.925, 0.925, 0.935)`／深色 `RGB(0.11, 0.11, 0.125)`）配合顶部与底部 `1 pt` 分割线；当前选中标签贴底不透明填充与当前页面同源的背景色（在 `STTextView` 分栏下为 `.textBackgroundColor`，其余情况及仅测试输出视图为 `canvasBackgroundColor`），直接覆盖其正下方底线并在顶部绘制 `2 pt` 系统强调色指示条（浅色模式叠加轻微上浮阴影），以强调色图标与 `.semibold` `.primary` 标题拉开与非当前标签的层级；非当前标签底部保留 `1 pt` 间隙使轨道底线连续穿过，由 `hoveredTabID` 统一控制相邻非选中、非悬停标签间的 `1 pt × 14 pt` 竖向分隔线；标签内关闭按钮复用 `panelIconHoverChrome(size: 16, cornerRadius: 4)`，右侧新建 `+` 按钮统一替换为 `PanelIconButton`，同时在 `DocumentTabItem` 保留 `.isButton`/`.isSelected` 无障碍特征并保持内部关闭按钮可独立访问。
- **测试与验证**：
  - 实际执行主机为 `macOS 27.0.1（26A434）arm64`、`Xcode 27.2（27B52）`、`Swift 6.4.2`（本次未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持未修改）。
  - 在 `WorkspaceUXTests.swift` 新增 `tabBarMetricsAndSeparatorVisibility()` 单元测试，验证几何常量、分隔线在选中与悬停相邻态的隐藏规则以及各编辑器／布局模式下的表面色一致性。
  - 布局快照检查：通过 `CPN_LAYOUT_AUDIT_DIR="$PWD/out/macos/tabbar-audit"` 运行 `WorkspaceUXTests/renderLayoutAuditSnapshotsWhenRequested`，逐张人工核验 `01`/`02`（`CodeEditorView` 明暗色分栏）、`03`（`STTextView` 深色模式）、`05`（仅测试与输出视图）、`06`（空编辑与提示横幅）及 `11`/`12`（含工具栏整窗明暗色），确认当前标签与编辑器画布无缝融为一体、底线干净断开、顶部强调条与分隔线清晰且无双线或裁剪伪影。
  - 最终代码后运行全量 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个套件共 112 项测试全部通过**（32.113s）。
  - 执行 `./script/build_and_run.sh --build-only` 时，因本机已运行的 `out/macos/CPEditorNative.app`（PID 85132）处于中文输入法组合态，脚本内 `AppLifecycle quit` 按设计保护返回退出码 75（未强杀用户实例）；随后在隔离路径 `out/macos/tabbar-audit/CPEditorNative.app` 完成完整 Debug `.app` 组装、Mach-O 校验（`script/verify_macos_build.py` 核对 15 个 Core 对象、`minos 26.0`、`sdk 27.2`）、`plutil -lint`、`codesign --verify --strict`，以及 `--recovery-file out/macos/tabbar-audit/workspace.json` 独立启动（`AppLifecycle verify`）与干净退出（`AppLifecycle quit`）校验，全部通过。

## 2026-11-26T18:59:28+08:00 — 参考 Xcode 多标签栏将 macOS 标签栏重构为等宽胶囊风格

- **设计思路与 Xcode 风格等宽胶囊重构（`WorkspaceView.swift`）**：
  - 将 `DocumentTabBarMetrics` 调整为 `34 pt` 下沉式轨道高度（`barHeight`）、`24 pt` 居中胶囊高度（`tabCapsuleHeight`）、`8 pt` 水平内边距（`horizontalInset`）与 `140 pt` 最小标签宽度（`minimumTabWidth`），并移除连接式标签专用的 `OpenBottomTabBorderShape` 与 `activeTabSurfaceColor`；新增 `tabWidth(forViewportWidth:tabCount:)` 与 `needsHorizontalScroll(forViewportWidth:tabCount:)` 计算等宽分配与溢出阈值。
  - 重构 `DocumentTabBar`：在固定高度 `GeometryReader` 中读取可用视口宽度，无溢出时通过 `.scrollDisabled(!scrollable)` 禁用横向滚动并令所有标签等宽铺满整条编辑器宽度；标签溢出时回退至 `140 pt` 等宽并在 `ScrollView` 内水平滚动，配合 `ScrollViewReader` 在切换选中标签时自动滚动到位；轨道采用下沉式背景（深色 `RGB(0.13, 0.13, 0.145)`／浅色 `RGB(0.915, 0.915, 0.928)`）与上下 `1 pt` 分割线，右侧保留 `1 pt × 15 pt` 竖隔线及 `+` 新建按钮（`PanelIconButton`）。
  - 重构 `DocumentTabItem`：当前标签渲染为水平缩进 `2 pt` 的 `Capsule(style: .continuous)`（深色亮石板 `RGB(0.285, 0.285, 0.31)` + `Color.white.opacity(0.14)` 内描边；浅色纯白 `.white` + `Color.black.opacity(0.08)` 内描边与柔和阴影）；非选中标签透明底（悬停显示轻微胶囊底色，`Color.white.opacity(0.075)`／`Color.black.opacity(0.05)`），仅在相邻两项均未选中且未悬停时通过零布局宽度 `.overlay(alignment: .trailing)` 绘制 `1 pt × 13 pt` 竖向分隔线；内部采用左（`18×18` 悬停关闭 `×` 或只读锁）、中（两侧 `Spacer(minLength: 4)` 居中包裹文件图标、标题与运行徽章/`ProgressView`）、右（`18×18` 常驻 `6×6` 橙色未保存圆点）三段对称布局，悬停显示关闭按钮时居中标题不发生偏移。
- **测试与验证**：
  - 实际执行主机为 `macOS` arm64、`Xcode 27.2（27B52）`、`SDK 27.2`、`macOS 目标 26.0`（本次未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持干净未修改）。
  - 更新 `WorkspaceUXTests.swift` 中 `tabBarMetricsAndSeparatorVisibility()`，覆盖新尺寸常量（`34`/`24`/`8`/`140`）、`0`/`1`/`3`/`5`/`10` 个标签及 `436`/`435`/`680`/`916` 宽度下的等宽计算与滚动判定、`shouldShowTrailingSeparator` 相邻隐藏规则及明暗主题胶囊配色对比。
  - 全量执行 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个测试套共 112 项测试全部通过**（32.517s）。
  - 通过 `CPN_LAYOUT_AUDIT_DIR="$PWD/out/macos/xcode-tabbar-audit" ./script/test_macos.sh --filter WorkspaceUXTests/renderLayoutAuditSnapshotsWhenRequested` 导出布局快照（`7.702s`），人工核验 `01-cev-split-ac-wa-light.png`、`02-cev-split-ac-wa-dark.png`、`03-st-split-ce-dark.png`、`04-cev-compact-780x520.png`、`05-cev-io-only-light.png`、`11-window-toolbar-light.png` 与 `12-window-toolbar-dark.png`，确认等宽胶囊铺满轨道、明暗对比突出、`WA`/`CE`/`Unchecked` 徽章清晰可读且无分隔线冗余或文本裁剪异常。
  - 检查本机已有 `out/macos/CPEditorNative.app`（PID 85132）处于运行中并保留未打扰；在隔离路径 `out/macos/xcode-tabbar-audit/CPEditorNative.app` 完成 Debug 增量编译、Mach-O 校验（`verify_macos_build.py` 核对 `15` 个 Core 对象、`SDK 27.2`、`macOS 26.0`）、`plutil -lint`、`codesign --force --sign -` 与 `codesign --verify --strict`，随后以 `--recovery-file out/macos/xcode-tabbar-audit/workspace.json` 启动（`PID 90388`、`AppLifecycle verify`）并在 3 秒后执行 `AppLifecycle quit` 干净退出。

## 2026-11-26T21:41:34+08:00 — 采用 macOS 原生 Liquid Glass 标签栏并支持拖动排序与分栏挤压

- **设计思路与主要改动**：
  - **标签拖动排序与持久化（`Workspace.swift`）**：在 `Workspace` 新增 `moveDocument(id:toIndex:)`，非忙且允许持久化变更时对 `sessions` 原子重排（触发 `RecoveryController` 观察保存顺序），同时保持 `NativeEditorDeck` 已挂载编辑器容器、撤销历史与当前 `selection` 完整不变。
  - **分栏左侧限定与测试面板对齐（`WorkspaceView.swift`、`RunPanelView.swift`）**：将 `DocumentTabBar(workspace:)` 从顶层外置通栏移入 `leftEditorPane` 顶部、统一顶部全宽 `Divider()` 并新增 `WorkspaceSplitMetrics`（在 `WorkspaceSplitContainer` 内为左侧应用 `.clipped()`）；同步将 `RunPanelView.headerBar` 高度固定为 `DocumentTabBarMetrics.barHeight`（`38 pt`），确保标签栏绝不延伸到右侧 `Test Cases` 区域上方，且展开或拖宽 `Test Cases` 时左右分栏底线像素级对齐、标签栏随左侧空间实时挤压（仅测试输出模式完全随左侧隐藏）。
  - **macOS 26/27 原生 Liquid Glass 材质与平滑重排（`WorkspaceView.swift`）**：
    - 在 `DocumentTabBar` 内采用 `GlassEffectContainer(spacing: 4)` 与 `.accessibilityAddTraits(.isTabBar)`，选中标签胶囊使用 `.glassEffect(.regular.interactive(), in: Capsule(style: .continuous))` 取代静态填充描边；轨高 `38 pt`、胶囊高 `28 pt`、水平内边距 `6 pt`、最小标签宽 `120 pt`、迟滞防抖 `8 pt`。
    - 在 `DocumentTabBar` 通过 `clampedDragTranslation`、`draggedTabTargetIndex`（迟滞区间保护）与 `tabDisplacementOffset` 实现水平 `DragGesture(minimumDistance: 6, coordinateSpace: .named(trackCoordinateSpace))` 跟随与邻接标签让位动效，并在动画 settle 回调内以无动画事务一次性提交 `moveDocument`。
    - 根据首次实机截图反馈优化 `DocumentTabItem` 内部空间：回收未悬停／未修改时的空占位，改用居中 `centerCluster` 搭配仅按需出现的 `.overlay(alignment: .leading/.trailing)` 关闭 `×`／只读锁与橙色未保存圆点，并通过 `showsCompactVerdictText` 与 `.fixedSize()` 保护 `AC`/`WA`/`CE` 短徽章在挤压窄宽度下不退化为 `(...)` 省略号，较长状态（如 `Unchecked`）在 `< 170 pt` 窄标签下以对应状态图标+悬浮提示呈现。
- **测试与验证**：
  - 实际执行主机为 `macOS` arm64、`Xcode 27.2 Build version 27B52`、`SDK 27.2`、`macOS 目标 26.0`（本次未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持干净未修改）。
  - 更新 `WorkspaceUXTests.swift` 中 `tabBarMetricsAndSeparatorVisibility()`（新增 `WorkspaceSplitMetrics` 守恒、拖动位移钳制、迟滞边界、让位偏移、拖动期分隔线隐藏与 `showsCompactVerdictText` 断言），并新增 `reorderingTabsPersistsOrderAndPreservesEditorsAndSelection()` 测试重排后顺序、编辑缓冲区／撤销栈、`selection` 保留、恢复持久化重开与冻结保护。
  - 全量执行 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个测试套共 113 项测试全部通过**（`32.967s`）。
  - 重新导出 `out/macos/native-tabbar-audit/` 快照（`8.263s`），人工核验 `01-cev-split-ac-wa-light.png`、`04-cev-compact-780x520.png`、`05-cev-io-only-light.png`、`11-window-toolbar-light.png`、`12-window-toolbar-dark.png`；并执行 `./script/build_and_run.sh --verify` 编译、校验（`15` 个 Core 对象、`plutil -lint`、`codesign`）与启动真实 [CPEditorNative.app](file:///Volumes/WD-Blue-SN580-1TB/本地文件/CPEditor-Native/out/macos/CPEditorNative.app)（`PID 11351`），通过 `screencapture` 实机窗口截图 `out/macos/native-tabbar-audit/live-window.png` 核验系统 Liquid Glass 胶囊质感、5 标签 `Untitled`–`Untitled 5` 无截断显示及分栏边界对齐效果（保留运行供用户交互测试）。

## 2026-11-26T22:34:21.1955872+08:00 — 完成 CPeditor-Native WinUI 3 Windows 版本产品化、工具链自动发现与 Windows 10 22H2 验证

- **核心改动与架构对齐（WinUI 3 + C++/WinRT + WinUIEdit）**：
  - **工作区主界面与视图模式**：在 `MainWindow.xaml`、`MainWindow.xaml.h/.cpp` 与 `Strings/en-US/Resources.resw`（`UiStrings.h`、`App.xaml`）实现原生 `MenuBar`（带快捷键加速器；`Ctrl+,` 因 XAML `OemComma` 编译限制在构造函数绑定 `VirtualKey{188}`）、紧凑 Fluent 工具栏、可拖拽分隔条控制的左编右测分栏、三种无损视图模式（**Editor Only** `Ctrl+Shift+1`、**Split** `Ctrl+Shift+2`、**Tests and Output Only** `Ctrl+Shift+3`）与精简状态栏（同步展示 `WinUIEditAdapter` 实时行列、UTF-8/LF、编译状态与快速换行开关）。
  - **Compile / Run Without Compiling / Compile & Run 分离与产物复用**：扩展 `CoreWire.h/.cpp` 协议字段（`mode`、`artifact_path`、`external_checker`、`profile_id`、`source_digest`、`build_elapsed_ms`、`termination`、`exit_code`、`signal`、`stdout_total_bytes`、`stderr_total_bytes`），在 `MainWindow` 为每个文档维护隔离的托管产物缓存与过期判定（源码或配置变化后提示构建过期，仅增改测试样例时 `Run Without Compiling` 直接复用已编译可执行文件，解释型工具链禁用独立 Compile 按钮）。
  - **Output 先行横向三栏测试区与外部 Checker**：重构 `MainWindow.Tests.cpp` 为 `Input → Output → Expected Output` 顺序与等宽列头（含字节数、复制与 `Use Output as Expected` 快捷按钮），新增独立可折叠 `CompilerOutputBanner`、外部 Checker 开关/配置入口、独立 `Checker Diagnostics` 面板及有界十六进制预览。
  - **运行时工具链发现、Visual/JSON 配置、原生设置与编辑辅助**：新增数据驱动模型 `CheckerModel`（`checker-settings.json`）、`ToolchainDiscovery`（`toolchain-discovery.json`，通过 `vswhere.exe`、Windows Kits 注册表与 `PATH` 发现 MSVC/GCC/Clang/Python 并跳过 0 字节 `WindowsApps` 占位）、`RunnerConfiguration` Visual/JSON 双向转换与 `EditorAssist`（`editor-profiles.json`），在 `WinUIEditAdapter` 接入受 `!control_.IsCompositionActive()` 门控的括号/引号配对、回车缩进、Tab 缩进与 Undo/Redo 方法；重构 `MainWindow.Settings.cpp` 提供 General（Light/Dark/System 主题、恢复路径只读框）、Editor（Word Wrap / Auto-pair / Tab 宽度）、Run（Visual/JSON 工具链与 External Checker 配置 + Rescan）三标签设置弹窗，并在 `RecoveryModel` 的 `org.cpeditor.native.windows.workspace` v1 向后兼容持久化界面偏好；升级 `MainWindow.Companion.cpp` 为 All/Pending/Applied 筛选与状态徽章展示。
- **Windows 10 真机构建、MSIX 部署与启动根因修复**：
  - **C++ MSIX 部署内容修复**：将 `CPEditorNativeWindows.vcxproj` 与 `.vcxproj.filters` 中 JSON 配置、许可证文本与 `Toolchains\*.json` 由 `<Content>` 更正为 `<None><DeploymentContent>true</DeploymentContent></None>`（满足 C++ MSBuild `ContentFilesProjectOutputGroup` 收集规则），确保 10 份配置 JSON 完整写入 `.build.appxrecipe`。
  - **MSIX layout 物化与依赖自动安装**：更新 `tools/windows/build.ps1`，在 `-Deploy` / `-Launch` 时解析 `CPEditorNativeWindows.build.appxrecipe`（对 MSBuild `%28`/`%29` 路径转义做 `[Uri]::UnescapeDataString` 解码），生成 `out/windows/<Platform>/<Configuration>/layout\` 并校验关键配置文件，随后从 `<ResolvedSDKReference>` 自动安装当前架构缺失的框架包（本次自动安装了 `Microsoft.VCLibs.140.00.Debug` 与 `Microsoft.VCLibs.140.00.Debug.UWPDesktop`）并调用 `Add-AppxPackage -Register`。
  - **启动崩溃修复**：首次激活在 `MainWindow::MainWindow()` 抛出 `0xc0000005`（PDB 符号解析为 `winrt::weak_ref<IAppWindow>::from_com_ref`，`winrt/base.h:4415`），系 `Microsoft.UI.Windowing.AppWindow` 未实现 `IWeakReferenceSource` 导致 `AppWindow().Closing(auto_revoke, ...)` 空指针解引用。已将 `AppWindow::Closing` 与 `DispatcherQueueTimer::Tick` 改为显式 `winrt::event_token` 订阅与注销。
  - **MSVC Debug 检查迭代器测试超时调整**：在 `Windows 10` Debug 构建下实测 `cpn_companion_api_tests.exe` 单次完整通过耗时 `24.37s`（4096 样例大载荷与 checked iterators 开销紧贴原 30s 阈值），在 `CMakeLists.txt` 将 `companion_api` 的 CTest `TIMEOUT` 从 `30` 提高到 `90`。
- **验证结果与核对范围**：
  - **实际执行主机**：Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` / x64）、PowerShell `7.7.0`、VS 2026 Build Tools（`18.6.3` / `v145` / MSVC `19.51.36246.0` / Windows SDK `10.0.26100.0`）。
  - **Debug x64 验证（`pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64 -Deploy -Launch`）**：退出码 `0`，`automatedPassed: true`、`appBuildCompleted: true`、`deploymentCompleted: true`、`activationRequested: true`；Core CTest **17/17** 与 `committed-text-tests`、`core-adapter-tests`、`session-tests`、`companion-tests`（涵盖 `compile_only`/`run_only` 产物复用、External Checker、ToolchainDiscovery、CheckerModel、EditorAssist 与 WorkspaceUiPreferences 往返）全部通过，`CPEditorNativeWindows.vcxproj` 0 警告 0 错误。确认部署包 `CPEditorNative.Windows.M0_z382nevsts2ce` 正常激活运行且零崩溃（`Responding=True`，已加载 `WinUIEditor.dll`、`WinUIEdit.dll`、`Microsoft.UI.Xaml.dll`），并在 `LocalState\Recovery\workspace.json` 实测写入发现的本机 MSVC `cl.exe`、`C:\Python314\python.exe`、全部 4 组工具链目录及默认文档恢复记录。因命令沙箱位于 `WinSta0\exebox-*`，无法跨桌面枚举或截取交互桌面 `WinSta0\Default` 的窗口图像，交互界面截图、中文 IME、高 DPI 与 UU 远程验证仍标记为待交互桌面手工验收；检查完毕后已关闭 Debug 测试进程。
  - **Release x64 验证（`pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64`）**：退出码 `0`，`automatedPassed: true`、`editorBuildCompleted: true`、`appBuildCompleted: true`、`sessionTestsPassed: true`、`companionTestsPassed: true`、Core CTest **17/17** 与 `CPEditorNativeWindows.vcxproj` 全量 0 警告 0 错误通过，`.build.appxrecipe` 确认打包全部 10 个 JSON 配置文件与 `Toolchains\cpp-msvc.json`。
  - **基线核对**：`references/cpeditor`（`-77e563b4`）与 `third_party/WinUIEdit`（`d9f60dbca`）子模块均保持干净未改动，版本号保持 `0.1.0`。

## 2026-11-28T11:03:28+08:00 — 参考 Xcode 重构全高 Inspector 与胶囊标签栏界面层级

- **设计思路与主要改动**：
  - **全高原生 Inspector 与工具栏层级（`WorkspaceView.swift`）**：
    - 用 `WorkspaceInspectorMetrics`（`minWidth = 320`、`idealWidth = 450`、`maxWidth = 680`、`isInspectorPresented(for:)` 与 `layoutModeAfterInspectorToggle(isPresented:current:)`）替代自绘 `WorkspaceSplitMetrics`／`WorkspaceSplitContainer`／`SplitResizeHandle`，在 `WorkspaceView` 主列挂载原生 `.inspector(isPresented: inspectorPresentedBinding)` 承载右侧 `Test Cases`，使垂直分割线与半透明 Inspector 背景贯穿整个标题栏高度；同时在 `.ioOnly` 时保持 `leftEditorPane` 常驻隐藏挂载并在 `ZStack` 全宽展示 `rightRunPane(inInspector: false)`，不破坏任何编辑器实例与撤销历史。
    - 拆分布局切换器 `layoutModePicker`：分栏展开（`.split`）时置于 `.inspector` 自身 `.toolbar` 顶部右侧，收起或切换（`.editorOnly`／`.ioOnly`）时自动停靠主工具栏末尾，并移除顶部人为通栏 `Divider()`，令统一标题工具栏无缝衔接编辑区头部。
  - **Xcode 风格悬浮全圆角胶囊标签轨道与轻量底栏（`WorkspaceView.swift`）**：
    - 将 `DocumentTabBarMetrics` 调整为 `barHeight = 38`、`pillTrackHeight = 30`、`tabCapsuleHeight = 26`、`horizontalInset = 2`，通过 `pillTrackFillColor` 与 `pillTrackBorderColor` 为标签栏构建独立悬浮 `Capsule(style: .continuous)` 轨道外框，内嵌 `26 pt` 等宽 Liquid Glass 选中胶囊；右侧 `+` 按钮改为 `26×26` 圆形底座控件，整栏背景与窗口标题栏统一为 `.windowBackgroundColor`，仅保留标签轨道下沿与 `EditorStatusView` 上沿 `Divider().opacity(0.45)` 界定代码画布。
  - **单层 Inspector 头部（`RunPanelView.swift`）**：
    - 新增 `isInspector` 参数，移除 `headerBar` 与 `checkerControlBar` 外层的 `.background(.bar)` 盒子与中间分隔线，合二为一后由单条 `Divider().opacity(0.45)` 衔接通知与样例列表；根背景在 Inspector 模式下设为 `Color.clear` 以透出 macOS 原生全高 Inspector 半透明材质。
- **测试与验证**：
  - 实际执行主机为 `macOS` arm64、`Xcode 27.2 Build version 27B52`、`SDK 27.2`、`macOS 目标 26.0`（本次未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持干净未修改）。
  - 更新 `WorkspaceUXTests.swift` 中 `tabBarMetricsAndSeparatorVisibility()`，校验 `38`/`30`/`26`/`2` 新几何尺寸、`904`/`664`/`364`/`363` 等宽滚动边界与 `WorkspaceInspectorMetrics` 全部往返状态转换。
  - 全量执行 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个测试套共 113 项测试全部通过**（`33.204s`）。
  - 导出 `out/macos/xcode-hierarchy-audit/` 快照（`12.300s`）并人工核验 `01`、`02`、`04`、`05`、`11`、`12`；随后运行 `./script/build_and_run.sh --verify` 构建、校验（`15` 个 Core 对象、`plutil -lint`、`codesign`）并启动真实 [CPEditorNative.app](file:///Volumes/WD-Blue-SN580-1TB/本地文件/CPEditor-Native/out/macos/CPEditorNative.app)（`PID 18084`），通过 `screencapture` 采集 `out/macos/xcode-hierarchy-audit/live-window.png` 实机检查确认全高 Inspector 贯穿标题栏、悬浮胶囊轨道与 Liquid Glass 胶囊、紧凑底栏及单层 `Test Cases` 头部视觉层级清晰（窗口保留运行供交互核验）。

## 2026-11-28T12:08:28+08:00 — 右上角工具栏简化为单个 Inspector 切换按钮

- **改动说明（`WorkspaceView.swift`、`WorkspaceUXTests.swift`）**：
  - 将右上角三段布局切换控件 `layoutModePicker` 简化为单个 Xcode 风格 Inspector 切换按钮 `inspectorToggleButton`（系统图标 `sidebar.trailing`，标题随当前 Inspector 展开/收起状态动态切换 `hide_run_panel`／`show_run_panel`，复用 `WorkspaceInspectorMetrics.isInspectorPresented(for:)` 与 `layoutModeAfterInspectorToggle(isPresented:current:)` 实现分栏开启/收起一键切换，同时在 `.ioOnly` 下点击恢复标准分栏）。
  - 在 `.split` 状态下通过 `ToolbarSpacer(.flexible, placement: .primaryAction)` 将单个按钮锚定至右侧 Inspector 标题栏最右角；Inspector 收起或处于 `.ioOnly` 时保持停靠在主工具栏最右侧，且无重复按钮。原 `⌃⌘1`／`⌃⌘2`／`⌃⌘3`／`⇧⌘Y` 菜单快捷键（`EditorCommands.swift`）与设置页布局选择（`SettingsView.swift`）完整保留。
  - 在 `WorkspaceUXTests.tabBarMetricsAndSeparatorVisibility()` 补充单按钮切换（`.split` ⇄ `.editorOnly`、`.ioOnly` → `.split`）状态断言。
- **验证与同步**：
  - 实际执行主机为 `macOS` arm64、`Xcode 27.2 Build version 27B52`、`SDK 27.2`、`macOS 目标 26.0`（未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持未修改）。
  - 全量运行 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个测试套共 113 项测试全部通过**（`34.398s`）。
  - 导出 `out/macos/xcode-inspector-btn-audit/` 快照（`11.383s`）并运行 `./script/build_and_run.sh --verify` 构建、校验（`15` 个 Core 对象、`plutil -lint`、`codesign`）与启动真实 [CPEditorNative.app](file:///Volumes/WD-Blue-SN580-1TB/本地文件/CPEditor-Native/out/macos/CPEditorNative.app)（`PID 26788`），通过 `screencapture` 检查 `live-window.png`、`11-window-toolbar-light.png` 与 `12-window-toolbar-dark.png`，确认右上角仅保留单个圆形 `sidebar.trailing` Liquid Glass 按钮且贴右对齐（窗口保持运行供用户交互体验）。

## 2026-11-28T12:15:14+08:00 — 优化右侧 Inspector 分栏排布与测试卡片视觉呼吸感

- **设计思路与主要改动**：
  - **协调默认分栏宽度（`WorkspaceView.swift`、`WorkspaceComponents.swift`）**：将 `WorkspaceInspectorMetrics.idealWidth` 由 `450 pt` 提高至 `510 pt`（`maxWidth` 增至 `700 pt`），使默认 `1240 pt` 窗口下右侧 `Test Cases` 内两列 `220 pt` `Input` 与 `Output`（含复制按钮）完整展开不裁切并自然露出约 `28 pt` 的 `Expected Output` 横向滚动提示，左侧仍保留约 `730 pt` 可无截断容纳 5 个文档标签；同步为 `PanelIconButton` 增加可配置 `cornerRadius`，并将 `PanelSurfaceStyle.cornerRadius` 微调为 `7 pt` 以贴合外层圆角卡片。
  - **重构右侧 Inspector 头部控件排布（`RunPanelView.swift`）**：
    - `headerBar` 的闲置计数改用胶囊徽章（`1/1`），`+` 与 `⋯` 采用圆形悬停底座（`cornerRadius: 12`），水平与垂直内边距扩展至舒适留白（`horizontal: 14`、`top: 10`、`bottom: 8`）。
    - 优化 `checkerControlBar` 的 `ViewThatFits` 换行分支：宽视图保持单行；默认分栏下改为整行平铺对齐的三键操作条（`Compile` / `Run` / `Compile & Run`，通过 `expanded` 等宽铺满并采用 `.regular` 控件尺寸与 `6 pt` 圆角）+ 下方 Xcode Inspector 属性对照行（左侧 `Checker:` 标签、右侧当前比较模式菜单），彻底消除原左歪右斜的阶梯式换行感。
  - **测试卡片化分层（`RunPanelView.swift`）**：抽取共享 `InspectorCardChrome` 修饰器，为 `CompilerOutputBanner`、`TestCaseSectionView` 与 `RemovedTestResultRow` 统一配备 `10 pt` 圆角卡片底色、细描边与左端内嵌 `3 pt` 胶囊状判题色条，`LazyVStack` 以 `10 pt` 间距与 `12 pt` 边距分隔呈现（移除旧版贴边长横线分隔）。
- **测试与验证**：
  - 实际执行主机为 `macOS` arm64、`Xcode 27.2 Build version 27B52`、`SDK 27.2`、`macOS 目标 26.0`（未在 Windows 主机执行或验证，`references/cpeditor` 子模块保持未修改）。
  - 更新 `WorkspaceUXTests.tabBarMetricsAndSeparatorVisibility()` 中 `idealWidth == 510`、`maxWidth == 700` 断言，全量执行 `CPN_REQUIRE_GNU_CPP=1 ./script/test_macos.sh`：**18 个测试套共 113 项测试全部通过**（`33.654s`）。
  - 导出 `out/macos/inspector-polish-audit/` 快照（`11.401s`）核验 `01`、`02`、`04`、`05`（卡片分组、明暗对照、窄屏控件与全宽单行 `.ioOnly`）；随后运行 `./script/build_and_run.sh --verify` 启动 [CPEditorNative.app](file:///Volumes/WD-Blue-SN580-1TB/本地文件/CPEditor-Native/out/macos/CPEditorNative.app)（`PID 30134`，保留运行在桌面），通过 `screencapture` 检查 `out/macos/inspector-polish-audit/live-window.png`，确认操作栏齐平、`Output` 复制按钮完整可见、`Exp` 右侧自然露出且测试卡片层次分明舒适。


## 2026-11-28T12:35:12+08:00 — 修复 CE 编译错误 `.inspector` 空白渲染并发布 v0.1.1 预览版

- **版本同步与发布策略**：按 `AGENTS.md` 规定 `0.1.x` 补丁号递增规则，将 `CMakeLists.txt`（`PROJECT_VERSION 0.1.1`）、`apps/macos/AppMetadata.plist`（`CFBundleShortVersionString 0.1.1`、`CFBundleVersion 2`）与 `apps/windows/CPEditorNativeWindows/Package.appxmanifest`（`Version="0.1.1.0"`）同步至 `0.1.1`，并新建中文发布说明 `docs/releases/v0.1.1.md`。
- **CE 编译错误卡片空白渲染根因排查与修复（`RunPanelView.swift`、`WorkspaceUXTests.swift`）**：
  - 在采集 `v0.1.1` 实机 `macos-compile-error-dark.png` 并目视审查时，发现当编译失败（`CE`）产生输出横幅时，主窗口内容区与右侧 `.inspector` 整片空白（仅留顶部工具栏与垂直分割线），回查确认自 `7255d98` 引入原生 `.inspector(isPresented:)` 起的 `03-st-split-ce-dark.png` 亦存在同一现象。
  - 将 `CompilerOutputBanner` 从 `RunPanelView` 根 `VStack`（`ScrollView` 外部）迁入右侧 `LazyVStack` 列表顶部（新增 `compilerOutputBuild` 判定），并彻底移除导致 `.inspector` 布局渲染塌陷的 SwiftUI `DisclosureGroup`，改以标准 `VStack` + 全宽可折叠 `Button` 与 `InspectorCardChrome` 实现，在 `buildSucceeded` 转为失败时自动展开。
  - 在 `WorkspaceUXTests.swift` 新增离屏像素采样防回归测试 `compileErrorInspectorRendersVisibleLeftAndRightContent`，同时校验左编右测两个区域在暗色 `CE` 场景下均存在真实对比像素绘制；经 `CPN_LAYOUT_AUDIT_DIR="$PWD/out/macos/ce-fix-audit"` 验证 `03-st-split-ce-dark.png` 完全恢复正常。
- **v0.1.1 macOS arm64 Release 构建、校验、打包与实机截图核验**：
  - 实际执行主机为 `macOS 27.0.1（26A434）arm64`、`Xcode 27.2（27B52）`、`SDK 27.2`、`Swift 6.4.2`、`Apple Clang 21`、`Homebrew GCC 15.2.0_1`（本次未在 Windows 主机执行新验证或打包）。
  - 在 `out/releases/v0.1.1/` 执行 `build.sh` 与 `package.sh`：Core Release CTest **17/17** 通过（`4.51s`）；`CPN_REQUIRE_GNU_CPP=1` 条件下 SwiftPM Release 全量测试 **18 个套件 114/114** 通过（`15.569s`，含 `compileErrorInspectorRendersVisibleLeftAndRightContent` 0.726s）；`script/verify_macos_build.py` 核对 15 个 Core 对象与 `CPEditorNative` 可执行文件均为 `arm64`、`minos 26.0`、`sdk 27.2`，`otool -L` 仅链接系统动态库；`plutil -lint`、打包前与解压后 `codesign --verify --strict` 及 `Info.plist` 版本校验（`0.1.1` / `2`）全部通过；生成 `CPEditor-Native-v0.1.1-macos-arm64.zip`（`2,572,961` 字节）与 `SHA256SUMS.txt`（`83eb8ff9bf2a718c478136bafced6721685a16117d9e107147b303ed6b256e80`）。
  - 通过 `out/releases/v0.1.1/showcase_build/run_capture.sh` 以隔离 `--recovery-file` 启动解压后的 `v0.1.1` `.app`，实机运行 `g++-15` 并重采全部 6 张截图至 `docs/screenshots/`（目视验收 `macos-light-run-split.png`、`macos-dark-run-split.png` 与修复后的 `macos-compile-error-dark.png` 均清晰完整），结束后实例正常退出并恢复 `workspaceAppearance == system`。同步更新 `README.md`、`docs/status.md` 与 `out/releases/v0.1.1/release-notes.md`，`references/cpeditor` 等子模块保持干净未修改。


## 2026-11-28T13:40:17.3944716+08:00 — 参考 v0.1.1 升级 Windows WinUI 3 Fluent 原生控件样式并修复多标签启动崩溃

- **基线核对**：拉取 `origin/main` 至 `f5843b5`（远端最新已发布标签为 `v0.1.1`，无 `v0.1.2` 标签）。依据 `AGENTS.md` 版本迭代规则，保持版本号为 `0.1.1`（`CMakeLists.txt`、`apps/macos/AppMetadata.plist` 与 `apps/windows/CPEditorNativeWindows/Package.appxmanifest` 均为 `0.1.1` / `0.1.1.0`）。
- **设计思路与主要 Fluent WinUI 3 改动**：
  - **共享图标按钮样式与本地化资源（`App.xaml`、`Strings/en-US/Resources.resw`）**：新增 `FluentIconButtonStyle` 与 `FluentRoundIconButtonStyle` 轻量原生样式，并在 `Resources.resw` 补充 `TestCasesTitle`、`CheckerModePrefix`、`CheckerModeExternalFormat`、`UseExternalCheckerMenu`、`ConfigureCheckerMenu`、`EnableAllSamples`、`DisableAllSamples`、`RemoveDisabledSamples`、`ToggleInspectorTip`、`CompanionTip`、`SettingsTip`、`AddSampleTip`、`MoreSamplesTip`、`OutdatedBadge`、`CompanionInboxTitle`、`TopCompileTip`、`TopRunTip`、`TopStopTip`、`DuplicateSampleTip`、`RemoveSampleTip`、`UseOutputTip`、`CopyTextTip` 与 `CompanionFilterAllLabel`。
  - **统一精简顶栏与单个 Inspector 切换（`MainWindow.xaml`、`MainWindow.xaml.h`、`MainWindow.xaml.cpp`）**：合并原两层顶栏与标题下快捷条为单行精简顶栏（左侧 `MenuBar` + 分隔线 + 图标化 `TopCompileButton`/`TopRunButton`/`TopStopButton`；居中 `Profiles`/`Toolchains`；右侧 `CompanionToggleButton`、`SettingsButton` 与单个 `InspectorToggleButton` `&#xE89F;`），保留 `View` 菜单 `Ctrl+1`/`Ctrl+2`/`Ctrl+3` 与 `Ctrl+Shift+Y` 快捷键及完整 `SetViewMode` 状态流转。
  - **左编区原生可拖拽排序 `TabView` 与精简底栏（`MainWindow.xaml`、`MainWindow.xaml.cpp`）**：将 `TabView`（`TabWidthMode="Equal"`、`CanReorderTabs="True"`、`CanDragTabs="True"`、`AllowDropTabs="True"`）收敛到左编列上方，新增 `tab_dirty_dot`（`6×6` 提示点）与 `CornerRadius="9"` 圆角判定徽章，并通过 `mutating_tabs_` 守卫的 `Tabs_TabItemsChanged` 将用户拖拽调整的标签顺序实时写回 `documents_` 与会话恢复。同步将分栏手柄精简为 `7px` 透明交互带 + `1px` 分割线 + `3×32px` 悬停/拖拽圆角把手（右栏默认宽度 `510px`、最小 `360px`、最大 `720px`）。
  - **全高右侧 Inspector、Fluent 测试卡片与编译器输出卡（`MainWindow.xaml`、`MainWindow.xaml.cpp`、`MainWindow.Tests.cpp`）**：
    - 右栏 `TestsPane` 收敛为单层头部（`Test Cases` + 圆角 `SummaryBadge` + 橙色 `OutdatedBadge` + 圆形 `+`/`⋯` 按钮，支持全选启用/全禁用/移除已禁用样例）、等宽三列 `Compile` / `Run` / `Compile & Run` 操作bar（Python 自动扩展 `Run`、运行中显示 `Stop`）与独立 `Checker:` 属性行（采用 WinUI 3 原生 `DropDownButton` 挂载 `ToggleMenuFlyoutItem` + `RadioMenuFlyoutItem`）。
    - 重构 `TestView` 为 `CornerRadius="8"` Fluent 卡片（带内嵌 `3px` 圆角竖条、紧凑图标按钮及 `Input → Output → Expected Output` 横向三栏滚动网格），并将每文档 `compiler_banner` 作为首项融入可滚动 `test_panel`，搭配居中 Fluent 空样例引导卡。
  - **原生 `SelectorBar` 升级（`MainWindow.Companion.cpp`、`MainWindow.Settings.cpp`）**：将 Companion 筛选条与 Settings 分页（`General` / `Editor` / `Run & Toolchains` 及其 `Visual` / `JSON` 子切换）由旧版 `Pivot`/按钮组迁移至 WinUI 3 原生 `SelectorBar` + `SelectorBarItem` 与分层设置卡片。
- **构建部署切换与多标签启动崩溃根因修复**：
  - **MSIX 同包路径切换修复（`tools/windows/build.ps1`）**：在 `Add-AppxPackage -Register` 前检测已安装同名包的 `InstallLocation`；若与当前目标 `Debug`/`Release` `layout` 不一致，先卸载旧配置包再重新注册，避免切换到 `Release` 时仍残留指向旧 `Debug\layout`。
  - **多标签恢复启动 `WinUIEditor.dll` 崩溃修复（`patches/winuiedit/committed-snapshot.patch`、`source-lock.json`、`patches/winuiedit/README.md`）**：Release x64 启动复现多文档恢复场景（`LocalState\Recovery\workspace.json` 含 2 份文档）时，在 `WinUIEditor.dll` 偏移 `0x7c739`（PDB 解析为 `IRangeBase<ScrollBar>::Value`）发生 `0xc0000005` 空指针解引用崩溃。根因为 WinUI 3 下未选中的折叠 `CodeEditorControl` 仍触发 `Loaded` 事件但延后执行 `OnApplyTemplate()`，导致 `MainWrapper::_horizontalScrollBar`/`_verticalScrollBar` 为空；`ScintillaWinUI::ChangeScrollRange` 已有 `if (!_mainWrapper->HasScrollBars()) return false;` 保护，而相邻 `ScintillaWinUI::ChangeScrollPos` 缺失该判断并在 `restore_document` 时直接调用滚动条 `Value()`。已在 `committed-snapshot.patch` 为 `ChangeScrollPos` 补全 `_mainWrapper->HasScrollBars()` 判空保护，并在隔离副本以 `--whitespace=error-all` 校验后同步更新 `source-lock.json`（不改动 `third_party/WinUIEdit` 子模块）。
- **验证结果与实机运行核验**：
  - **实际执行主机**：Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` / x64）、PowerShell `7.7.0`、VS 2026 Build Tools（`18.6.3` / `v145` / MSVC `19.51.36246.0` / Windows SDK `10.0.26100.0`）。
  - **Debug x64 验证（`pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64`）**：退出码 `0`，`automatedPassed: true`，Core CTest **17/17**、`committed-text-tests`、`core-adapter-tests`、`session-tests`、`companion-tests` 全部通过，`WinUIEditor` 按新 `source-lock.json` 重建，`CPEditorNativeWindows.vcxproj` 0 警告 0 错误。
  - **Release x64 验证、部署与激活（`pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`）**：退出码 `0`，`automatedPassed: true`、`appBuildCompleted: true`、`deploymentCompleted: true`、`activationRequested: true`，Core CTest **17/17** 与 4 组便携测试全数通过，`CPEditorNativeWindows.vcxproj` 0 警告 0 错误。
  - **实机驻留核验**：包 `CPEditorNative.Windows.M0`（`0.1.1.0` / `X64`）注册路径指向 `out\windows\x64\Release\layout`，应用启动后间隔复查保持运行且 `Responding=True`（`PID 27792`，加载 `Microsoft.UI.Xaml.dll`、`Microsoft.UI.Xaml.Controls.dll`、`WinUIEditor.dll`），`Application` 日志自启动起 `1000`/`1001` 崩溃事件数为 **0**；窗口保留在交互桌面供用户目视验收（因沙箱桌面隔离 `WinSta0\exebox-*`，仍须在交互桌面手工核验视觉效果与中文 IME 行为）。
  - **基线核对**：`references/cpeditor`（`-77e563b4`）、`third_party/WinUIEdit`（`d9f60dbca`）与 `third_party/json` 均保持干净未改动。


## 2026-11-29T23:16:20.4922444+08:00 — 深化 Windows WinUI 3 原生控件替换与 Fluent 2 动效体验

- **设计思路与主要改动**：
  - **WinRT 动效与材质基础设施（`pch.h`、`App.xaml`、`Strings/en-US/Resources.resw`）**：引入 `Microsoft.UI.Composition`、`Microsoft.UI.Composition.SystemBackdrops`、`Microsoft.UI.Xaml.Hosting`、`Microsoft.UI.Xaml.Media.Animation`、`Microsoft.UI.Xaml.Controls.AnimatedVisuals` 与 `Windows.UI.ViewManagement` 投影头；在 `App.xaml` 补充 `FluentToolbarToggleButtonStyle`，并在 `Resources.resw` 新增 `ToolchainMissingTip`、`SettingsCopyPathTip`、`SettingsVisualTip` 与 `SettingsJsonTip`。
  - **定制 Fluent 标题栏与系统材质（`MainWindow.xaml`、`MainWindow.xaml.h`、`MainWindow.xaml.cpp`）**：
    - `InitializeBackdropAndTitleBar()` 按支持度依次选用 `MicaBackdrop`（`MicaKind::BaseAlt`）或 `DesktopAcrylicBackdrop`，搭配左编区 `SolidBackgroundFillColorBaseBrush` 不透明编辑基底；通过 `ExtendsContentIntoTitleBar(true)` 与专用拖曳列 `AppTitleBarDragArea` 实现 34px+ 集成标题栏（左侧应用角标 + 原生 `MenuBar`，居中实时文档标题，右侧随 DPI 与主题同步更新的 `AppWindowTitleBar` 留白与按键前景）。
  - **原生控件全量替换（`MainWindow.xaml`、`MainWindow.xaml.cpp`、`MainWindow.Companion.cpp`、`MainWindow.Tests.cpp`）**：
    - Settings 按钮升级为内置原生 `<AnimatedIcon>` + `<AnimatedSettingsVisualSource />`（带 `SymbolIconSource` 回退）。
    - Companion 待应用计数与缺失工具链提示分别升级为原生 `InfoBadge`（`AttentionValueInfoBadgeStyle` 与 `CriticalIconInfoBadgeStyle` 交互按钮，点击直接打开 `Run & Toolchains` 配置）。
    - 运行态新增工具栏 `TopRunRing`、`SummaryBadge` 内 `SummaryProgressRing` 与右栏头部底边不打断布局的 `ProgressBar`（`OpacityTransition` 显隐）。
    - 每文档编译器输出由自绘边框折叠条迁移至原生 `Expander`（保留语义彩条与一键复制按钮）。
  - **硬件加速 Composition 动效与隐式过渡（`MainWindow.xaml`、`MainWindow.xaml.cpp`、`MainWindow.Tests.cpp`）**：
    - 封装遵循系统 `UISettings::AnimationsEnabled()` 偏好的 `AnimateSlideFadeIn`（`Translation` + `Opacity` Fluent 减速曲线）、`AnimateScalePop`（判题完成与操作回弹）、`AnimateCopyButtonSuccess`（图标渐变为绿色对勾并延迟恢复，使用 `IconElement::ForegroundProperty()` 清除属性与自释放定时句柄）与右下角非阻塞亚克力悬浮 `CopyToast`（`OpacityTransition` + `TranslationTransition`）。
    - 分栏拖曳把手设置 `InputSystemCursorShape::SizeWestEast` 光标与 `BrushTransition`/`ScalarTransition`/`Vector3Transition` 悬停按压放缩；样例卡片接入悬停背景 `BrushTransition`，列表接入 `AddDeleteThemeTransition`/`RepositionThemeTransition`，Companion 详情面板接入错落入场 `EntranceThemeTransition`。
  - **Settings 对话框原生交互升级（`MainWindow.Settings.cpp`）**：
    - 主题选择（`System` / `Light` / `Dark`）与 Tab 宽度（`2` / `4` / `8`）由 `ComboBox` 升级为单行原生 `RadioButtons`，恢复文件只读文本框旁配一键复制按钮。
    - 编译/运行/Checker 超时输入全部升级为 `NumberBox`（紧凑微调按钮、1–600000 ms 校验含 `std::isnan` 检查），配置应用/错误反馈升级为原生可关闭 `InfoBar`（Success / Error）；`SelectorBar` 主页与 `Visual`/`JSON` 切换均附加方向敏感水平滑入动效。
- **构建与实机验证（Windows 10 22H2 专业工作站版 x64）**：
  - 执行主机：`Microsoft Windows 10.0.19045`（SKU `161` / x64）、PowerShell `7.7.0`、VS 2026 Build Tools（v145 / MSVC `19.51.36246.0` / Windows SDK `10.0.26100.0`）。
  - **Debug x64（`pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64`）**：退出码 `0`，`automatedPassed: true`，Core CTest **17/17** 与 4 组便携测试全数通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**。
  - **Release x64（`pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`）**：退出码 `0`，`automatedPassed: true`、`appBuildCompleted: true`、`deploymentCompleted: true`、`activationRequested: true`，Core CTest **17/17** 与 4 组便携测试通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**。
  - **实机驻留核验**：Release 包 `CPEditorNative.Windows.M0`（`0.1.1.0` / `X64`）在 `out\windows\x64\Release\layout` 激活并稳定运行（`PID 28832`，间隔复查 `Responding=True`，加载 `Microsoft.UI.Xaml.dll`、`Microsoft.UI.Windowing.Core.dll`、`Microsoft.UI.Xaml.Controls.dll`、`WinUIEditor.dll`、`Microsoft.UI.Composition.OSSupport.dll`、`Microsoft.UI.Windowing.dll`，`Application` 日志 `1000`/`1001` 崩溃事件数为 **0**）；窗口已保留运行供交互桌面目视验收。
  - **基线与版本核对**：`references/cpeditor`（`-77e563b4`）、`third_party/WinUIEdit`（`d9f60dbca`）与 `third_party/json` 均保持干净未修改，版本号保持 `0.1.1`。


## 2026-11-30T10:41:59.2528944+08:00 — 重构 Windows WinUI 3 窗口排布与空间利用率

- **设计思路与主要改动**：
  - **紧凑主题度量与本地化资源（`App.xaml`、`Strings/en-US/Resources.resw`）**：覆写 `TabViewHeaderPadding`（`0,6,0,0`）、`TabViewItemMaxWidth`（`200`）、`TabViewItemMinWidth`（`110`）、`MenuBarItemButtonPadding`（`8,3,8,3`）与 `MenuBarItemMargin`（`1,2,1,2`）压缩 Chrome 占位，新增 `FluentStatusButtonStyle` 并补充状态栏 `Pair`/`Wrap`/三态视图、样例折叠与 Companion 图标按钮本地化文案与 Tooltip。
  - **4 区高密度窗口排布（`MainWindow.xaml`、`MainWindow.xaml.h`、`MainWindow.xaml.cpp`）**：
    - **Row 0 原生 `TabView` 标题栏**：将 `TabView` 融入窗口顶部标题栏，`TabStripHeader` 放置应用徽章，`TabStripFooter` 承载居中空白拖曳区 `AppTitleBarDragArea` 与 `TitleBarRightInsetSpacer`（移除多余通栏窗口标题行，显著释放代码区与右栏纵深）。
    - **Row 1 单行统一菜单与上下文命令条**：左侧为紧凑 `MenuBar`；居中聚合语言/工具链、缺失提示与**上下文条件式 `Commands` 快速运行条**（仅在 `EditorOnly` 或开启 `CompanionPane` 时显现，标准分栏不与右栏操作条重复）；右侧集中摆放 Companion 徽章、Inspector 切换按钮与 `AnimatedIcon` 设置按钮。
    - **Row 2 全高 `WorkspaceSplit`**：左列专注编辑画布（仅含 `RecoveryInfoBar` 与不透明 `EditorDeck`）；右栏 `TestsPane` 将 `Checker` `DropDownButton` 移入 `Test Cases` 标题行右侧与 `+`/`⋯` 并排，头部由 3 行压减至 2 行（保留 `ProgressBar` 与 `ProgressRing`）；同步把默认分栏宽调至 `520px`（上限 `760px`），并将 Companion 头部操作按钮改为紧凑图标条且在空闲时自动折叠 `CompanionNotice`（`MainWindow.Companion.cpp`）。
    - **Row 3 28px 全宽交互底栏**：横跨全窗展示语言/光标/编码/字节、`Status` 提示、运行中 Companion 端口、可点击 `StatusAutoPairButton`/`StatusWrapButton` 与 `StatusEditorOnlyButton`/`StatusSplitButton`/`StatusTestsOnlyButton`（通过 `UpdateLayoutModeButtons()` 实时高亮当前视图图标）。
  - **零横向滚动与可折叠样例卡片（`MainWindow.Tests.cpp`）**：
    - 为每个样例卡片增加独立折叠/展开 chevron 按钮与平滑下拉显现动效（`body_host` + `AnimateSlideFadeIn`），在 `MoreSamplesButton` 菜单新增 `Collapse passed (AC) samples` 与 `Expand all samples`；
    - 将 `Input` | `Output` | `Expected` 三列 `MinWidth` 设为 `148px`、`ColumnSpacing=6`、`MinHeight=72px`，默认 `520px` 宽分栏下三栏同屏无横向滚动条且垂直密度大幅提升。
- **构建与实机验证（Windows 10 22H2 专业工作站版 x64）**：
  - 执行主机：`Microsoft Windows 10.0.19045`（SKU `161` / x64）、PowerShell `7.7.0`、VS 2026 Build Tools（v145 / MSVC `19.51.36246.0` / Windows SDK `10.0.26100.0`）。
  - **Debug x64（`pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64`）**：退出码 `0`，`automatedPassed: true`，Core CTest **17/17** 与 4 组便携测试通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**。
  - **Release x64（`pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`）**：退出码 `0`，`automatedPassed: true`、`appBuildCompleted: true`、`deploymentCompleted: true`、`activationRequested: true`，Core CTest **17/17** 与 4 组便携测试通过，`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**。
  - **实机驻留核验**：Release 包 `CPEditorNative.Windows.M0`（`0.1.1.0` / `X64`）在 `out\windows\x64\Release\layout` 激活并稳定运行（`PID 30448`，间隔复查 `Responding=True`，加载 `Microsoft.UI.Xaml.dll`、`Microsoft.UI.Windowing.Core.dll`、`Microsoft.UI.Xaml.Controls.dll`、`WinUIEditor.dll`、`Microsoft.UI.Composition.OSSupport.dll`、`Microsoft.UI.Windowing.dll`，`Application` 日志 `1000`/`1001` 崩溃事件数为 **0**）；窗口保留在桌面供交互目视验收。
  - **基线与版本核对**：`references/cpeditor`（`-77e563b4`）、`third_party/WinUIEdit`（`d9f60dbca`）与 `third_party/json` 均保持干净未修改，版本号保持 `0.1.1`。

## 2026-11-30T11:25:45.7460805+08:00 — 补齐 Windows 工具栏与菜单命令

- 工具栏改用 WinUI 原生 `CommandBar`，增加新建、打开、保存及 C++ 仅运行。编辑器独占或 Companion 打开时显示快速运行，空间不足时将操作移入溢出菜单。工具栏、Run 菜单和测试面板复用同一运行入口，按工具链能力、可用性、编译产物和任务状态启用。Python 使用单一 `Run` 操作。
- Edit 增加当前源码的剪切、复制、粘贴与全选，复用 WinUIEdit 的原生选区和剪贴板。View 菜单同步布局及 Companion 选中状态，测试面板的菜单、快捷键和工具栏使用同一切换逻辑。Run 增加样例管理，Tools 增加工具链设置和 Companion 导入、刷新与监听入口。命令文案、提示和辅助功能名称使用 `Resources.resw`。
- Tools 和缺失工具链徽章直达 Toolchains，Checker 命令直达独立设置页。实测发现 WinUI 1.7 在 Tools 展开时尝试为 `VK_OEM_COMMA` 生成标签并崩溃。使用框架支持的本地化 `KeyboardAcceleratorTextOverride` 显示 `Ctrl+,`，复验菜单和快捷键均可用，最终构建激活后应用程序日志没有新增崩溃。 [WinUI 上游问题](https://github.com/microsoft/microsoft-ui-xaml/issues/708)
- 在 Windows 10 22H2 专业工作站版（19045，x64）、PowerShell 7.6.9 上执行 Release x64 的 `tools/windows/verify.ps1`。Core CTest 17/17、committed text、Core Adapter、Session、Companion 全部通过，WinUI 宿主构建 0 错误、0 警告。
- 在独立恢复工作区实测工具栏文件操作、源码全选／剪切／粘贴及落盘，保存的 C++ 测试文件为 116 字节。在 785 像素宽窗口确认溢出菜单并用它打开 Python 文件，输入 `7` 得到 `14`。C++ 快速编译后仅运行可用，输入 `21` 得到 `42`，从 Run 菜单采用输出为期望值后得到 `1/1 AC`。`Shift+F5` 验证任务进入 `Cancelled`。另核对三种布局及选中状态、本机缺失 GCC 时的运行禁用和直达设置、Checker 路由、Companion 导入徽章及菜单启动和停止回环监听。最终构建再次在 Companion 模式从工具栏触发编译运行，得到 `1/1 AC`。
- 测试后已恢复部署目录的默认恢复配置。命令场景纳入 `tools/windows/verification-scenarios.json`，自动报告和桌面证据分别保存在 `out/windows/x64/Release/verification-report.json` 和 `out/windows/x64/Release/workspace-commands-qa/`。本轮验证范围是 Windows 命令入口。

## 2026-11-30T14:58:49.9352577+08:00 — 独立 WinUI 3 设置窗口

- 将 Settings 做成可缩放的独立 WinUI 3 `Window`。原生 `NavigationView` 承载 General、Editor、Toolchains 和 Checker，宽窗展开左侧类别，窄窗使用折叠导航。用主题资源绘制 Fluent 设置卡片，限制宽屏内容宽度，配置表单独立滚动。 [Microsoft 设置设计指南](https://learn.microsoft.com/windows/apps/design/app-settings/guidelines-for-app-settings)
- General 提供主题和恢复路径。Editor 的换行、自动配对及 Tab 宽度沿用工作区偏好。Toolchains 分开呈现 Build 和 Run，Checker 与 Toolchains 保留 Visual／JSON 编辑和现有验证逻辑，固定操作区显示 Apply 和结果。设置窗复用当前工作区，已有窗口从工具链或 Checker 命令进入对应页面。主窗关闭时回收设置窗，工作区忙或进入持久化限制时显示只读反馈。
- Windows 10 22H2 专业工作站版（19045，x64）、PowerShell 7.6.9 执行 `tools/windows/verify.ps1 -Configuration Release -Platform x64`。Core CTest 17/17、committed text、Core Adapter、Session 和 Companion 全部通过，WinUI 宿主构建 0 错误、0 警告。
- 在独立恢复工作区验证 `Ctrl+,` 可打开设置，重复打开复用同一窗口，单独关闭设置窗保留编辑器，关闭主窗后两窗均退出。实测浅／深色内容和主窗 `Wrap: On` 同步，重启后恢复 Dark 和换行偏好。MSVC Visual 和 Checker JSON 应用均显示成功反馈；593 像素宽时可展开导航、切换页面并看到固定 Apply 区。
- 主窗单独截图返回 `window capture timed out: timed out waiting on channel`，通过可见状态栏核对深色和换行同步。齿轮及 Tools／Run 的直达入口做了代码核对。Windows 10 原生标题栏随系统绘制。证据位于 `out/windows/x64/Release/settings-window-qa/`。测试期间没有新增应用崩溃事件，已恢复部署目录的默认恢复配置。

## 2026-11-30T17:24:58.1386243+08:00 — 页内设置卡片与统一尺寸

- 将 Settings 放回主窗口内居中的 WinUI 3 `ContentDialog`，继续使用四页原生导航、Fluent 设置卡片、Visual／JSON 配置表单和固定的应用反馈区。齿轮及 `Ctrl+,` 打开 General，Tools 和 Run 的对应入口直达配置页。主窗关闭时按原生对话框生命周期收起设置。
- 内容区尺寸只按 XAML 根视口计算，随视口变更重算。四页共享同一外框，长配置内容在页内滚动，校验反馈占用卡片内部空间。设置弹层的宽高资源限定在该实例。常用设置行使用统一最小高度，为窄窗换行预留空间。
- 在 Windows 10 22H2 专业工作站版（19045，x64）、PowerShell 7 上执行 Release x64 `tools/windows/verify.ps1`。Core CTest 17/17、committed text、Core Adapter、Session、Companion 均通过，WinUI 宿主构建 0 错误、0 警告。
- 在独立恢复工作区采集 11 个桌面状态并测量外框。1346 × 853 像素窗口中，General、Editor、Toolchains、Checker、Checker JSON 和工具链应用反馈均为 928 × 703 像素。619 × 853 像素窗口中，折叠导航、页面直达与表单滚动的五个状态均为 575 × 703 像素。复验齿轮、`Ctrl+,`、Tools／Run 直达、Esc 和 Close，测试期间没有新增应用崩溃事件。已恢复部署目录的默认恢复配置。证据位于 `out/windows/x64/Release/settings-card-qa/`。

## 2026-11-30T19:09:28.7835711+08:00 — 独立设置页与紧凑分组设置行

- 将 Settings 切换为主窗口内的独立页面，使用固定页标题和返回入口，外观、编辑器、工具链、Checker 及工作区恢复使用同一滚动区域。紧凑设置行统一图标、标题说明与控件的列布局，使用 Fluent 主题资源。文本在窄窗允许换行以保持可读。[Microsoft 设置设计指南](https://learn.microsoft.com/windows/apps/design/app-settings/guidelines-for-app-settings)
- 工具链和 Checker 使用原生 Expander 收纳 Visual／JSON 表单。菜单和工具链警告能展开并定位对应分组。应用和校验反馈跟随表单。返回时重新显示原来的工作区视图，保留已经加载的源码与会话状态。
- Windows 10 22H2 专业工作站版（19045，x64）、PowerShell 7.6.9 执行 tools/windows/verify.ps1 -Configuration Release -Platform x64。Core CTest 17/17、committed text、Core Adapter、Session 和 Companion 均通过，WinUI 宿主构建 0 警告、0 错误。
- 在隔离工作区通过齿轮和 Ctrl+, 打开设置页。1346 × 853 像素宽窗中，浅、深主题各 7 条紧凑设置行的填充区域均为 64 像素高（不含边框）。609 × 853 像素窄窗可换行并纵向滚动到恢复路径。验证了 Tools 与 Run 的分组直达、工具链 Visual 和 Checker JSON 应用反馈、Back 与 Esc 返回，以及返回时源码、选区、撤销／重做、分栏和换行偏好。测试期间没有新增应用崩溃事件，已恢复部署目录的默认恢复配置。记录见 out/windows/x64/Release/verification-report.json，14 张桌面证据位于 out/windows/x64/Release/settings-page-qa/。

## 2026-12-01T15:07:46.2466096+08:00 — v0.1.2 Windows x64 预览发版

- 将 CMake 与两端清单同步至 0.1.2，Windows 包版本为 0.1.2.0，macOS 内部构建号为 3。本次仅构建并发布 Windows x64，macOS 下载仍指向 v0.1.1。
- 从已验证的 Release x64 构建配方生成安装 ZIP，携带三项原样的 Microsoft 签名框架、注册脚本、许可证与 SHA-256。MSVC 配置使用仓库默认模板，启动时由已有工具链发现逻辑配置目标机路径。开发布局沿用应用的包标识，便于升级保留工作区。[Microsoft 开发布局说明](https://learn.microsoft.com/en-us/windows/apps/develop/testing/loose-file-registration)
- Windows 10 22H2 专业工作站版（19045，x64）、PowerShell 7.6.9 实测 Release x64。Core CTest 17/17、committed text、Core Adapter、Session、Companion 和 WinUI 宿主构建均通过，宿主构建 0 警告、0 错误。
- 在已有框架的目标机校验三项签名、包身份、版本及架构，从解压目录运行 Install.ps1，把 0.1.1.0 注册更新至 0.1.2.0。实际启动进程来自解压目录，恢复已有标签并可通过 Ctrl+, 打开设置，实测期间 0 条新增应用崩溃事件。最终 ZIP 内除修订过的安装说明外，40 个文件逐一校验，与实测载荷一致。全新机器依赖安装未实测。
- 本地发版产物和日志位于 out/releases/v0.1.2/。Windows x64 ZIP 的 SHA-256 为 ef45f69d12b512334a98ad058424096692cf12c822fa2e7b42926ab6817917a6。

## 2026-12-01T15:18:57.6131643+08:00 — v0.1.2 Windows x64 MSIX 测试包

- 对照 GitHub 已发布 ZIP 的 SHA-256 获取 v0.1.2 Windows x64 载荷，用 Windows SDK MakeAppx 生成 0.1.2.0 MSIX，沿用同一应用标识、平台配置和发布版本。包内收录项目与依赖许可。
- 以匹配清单 Publisher 的项目自签名测试证书签名。测试 ZIP 包含 MSIX、公钥证书、三个微软签名运行时、安装说明与 SHA-256 清单。测试者可将证书导入本地计算机的 Trusted People，再通过应用安装程序打开 MSIX。[Microsoft 测试证书指南](https://learn.microsoft.com/windows/msix/package/sign-msix-package-guide)
- 在 Windows 10 22H2 x64 上用 SDK 解包并逐个比对 36 个载荷文件，验证 CMS 签名与随包证书一致。三个框架 Authenticode 验证通过，重新解压 ZIP 后校验和全部一致。构建机没有导入证书，SignTool 系统信任验证返回未受信任。Windows 11 26H2 安装留给目标机检阅。
- 产物位于 out/releases/v0.1.2/msix-test/。MSIX SHA-256 为 bb401c626dccf608e959f92491282934bc3501fa6ce8024a66aa41396f0f9e0c，测试 ZIP SHA-256 为 647213f0729ef7ccb1f5911cc1b22961b722af4c603d425e5a1f93fa8b9f02c9。

## 2026-12-04T01:20:12.3072563+08:00 — 生成 WinUI 3 与 SwiftUI 版 Logo

- 通过内置 ImageGen 分别生成 [WinUI 3 Logo](docs/branding/cpeditor-native-winui3.png) 和 [SwiftUI Logo](docs/branding/cpeditor-native-swiftui.png)。两端共用白色左花括号和绿色对勾，分别对应代码编辑和判题通过。WinUI 3 使用蓝靛色切面，SwiftUI 使用深青色圆角玻璃底板。
- 两份透明 PNG 以独立设计素材保存在 `docs/branding/`。在 Windows 10 22H2（19045）、PowerShell 7.6.9 上核对了原图和仓库副本的 SHA-256，确认图像均为 1254 × 1254 RGBA。在黑白背景下检查了 240、64 和 24 像素预览，轮廓与两枚符号均可辨认。

<details>
<summary>ImageGen 原始提示词</summary>

### WinUI 3

```text
Use case: logo-brand
Asset type: square Windows desktop app logo master for CPEditor-Native (WinUI 3), a competitive programming editor with integrated sample testing.
Primary request: design a single original, immediately readable app icon. Its signature is a bold off-white opening curly brace paired with a single lime-green acceptance check immediately to its right. The brace and check together form one optical unit, horizontally centered, and evoke editing code and passing test cases. Render one { and one check only. Both marks should be large, clean, and readable at 24 pixels. Keep a significant dark gap between them.
Style: restrained Microsoft Fluent-inspired design with an angular cobalt-blue to deep-indigo app tile, moderate rounded corners around 16% radius, two broad subtle overlapping facets and crisp, softly beveled edges. The glyphs are effectively flat, with consistent strong stroke weight. The tile is front facing and centered, with no perspective. Aim for a deliberate product logo, with subtle layered color and a strong compact silhouette.
Composition: square 1024 by 1024 canvas, one isolated logo, full tile roughly 86% of canvas width and height, 7% transparent padding on every side. Genuine alpha transparency outside the tile. No outside glow or offset shadow.
Constraints: dark blue background on the tile, bright off-white brace, lime-green check. No words, letter monograms, extra braces, extra brackets, platform branding, texture, thin decoration, watermark, or presentation mockup.
```

### SwiftUI

```text
Use case: logo-brand
Asset type: square macOS desktop app logo master for CPEditor-Native (SwiftUI), a competitive programming editor with integrated sample testing.
Primary request: design a single original, immediately readable app icon. Its signature is a bold off-white opening curly brace paired with a single spring-green acceptance check immediately to its right. The brace and check together form one optical unit, horizontally centered, and evoke editing code and passing test cases. Render one { and one check only. Both marks should be large, clean, and readable at 24 pixels. Keep a significant dark gap between them.
Style: refined macOS Liquid Glass-inspired treatment with a dark petrol-teal to deep jade continuous-curvature squircle, corner radius around 23%, with subtle translucent depth, a polished edge and a soft upper-left internal reflection. The front glyphs are crisp and nearly flat with rounder stroke ends. The tile is front facing and centered, with no perspective. Aim for an elegant, luminous app logo with a simple silhouette and high contrast.
Composition: square 1024 by 1024 canvas, one isolated logo, full tile roughly 80% of canvas width and height, 10% transparent padding on every side. Genuine alpha transparency outside the tile. No outside glow or offset shadow.
Constraints: dark teal background on the tile, bright off-white brace, spring-green check. No words, letter monograms, extra braces, extra brackets, platform branding, texture, thin decoration, watermark, or presentation mockup.
```

</details>

## 2026-12-04T01:37:14.9855375+08:00 — 按 CP Editor 上游图形和两端规范修订 Logo

- 对照参考子模块锁定的 `77e563b4719fcc9d2bde5b2f651ceb25c4a48e2c`，核对上游的通用图形、Windows 图标和 macOS 图标。两版保留青绿色圆形、白色尖括号和三个方点。 [通用图形](https://github.com/cpeditor/cpeditor/blob/77e563b4719fcc9d2bde5b2f651ceb25c4a48e2c/resources/icon.png) · [Windows 图标](https://github.com/cpeditor/cpeditor/blob/77e563b4719fcc9d2bde5b2f651ceb25c4a48e2c/assets/icon.ico) · [macOS 图标](https://github.com/cpeditor/cpeditor/blob/77e563b4719fcc9d2bde5b2f651ceb25c4a48e2c/dist/mac/cpeditor.icns)
- WinUI 3 使用透明画布上的正视圆形，尖括号和方点采用轻微圆角，青绿色底纹和内部阴影保持克制。 [WinUI 3 Logo](docs/branding/cpeditor-native-winui3.png) · [Microsoft 应用图标设计规范](https://learn.microsoft.com/en-us/windows/apps/design/iconography/app-icon-design) · [Windows 图标资源规范](https://learn.microsoft.com/en-us/windows/apps/design/iconography/app-icon-construction)
- SwiftUI 版延续上游 macOS 的浅色底板和内嵌圆形，导出为四角铺满的 1024 × 1024 不透明 RGB 原稿，把外部圆角和材质留给系统。 [SwiftUI Logo](docs/branding/cpeditor-native-swiftui.png) · [Apple 应用图标设计规范](https://developer.apple.com/design/human-interface-guidelines/app-icons/)
- 在 Windows 10 22H2（19045）、PowerShell 7.6.9 上校验两份 PNG 均为 1024 × 1024。WinUI 3 四角的 Alpha 为 0，SwiftUI 全图不透明。用白色和 `#202020` 背景检查 16、24、32、48 像素预览。WinUI 3 图形中 Alpha 至少为 128 的像素，按前景色值计算，对白色和深色背景达到 3:1 对比度的比例分别为 73.8% 和 98.5%。此轮交付独立 PNG 原稿。

<details>
<summary>内置 ImageGen 的原始提示词</summary>

### WinUI 3

```text
Use case: logo-brand. Redesign the supplied official CP Editor icon specifically as the WinUI 3 / Windows app logo for CPeditor-Native. The supplied image is the exact identity reference.
Preserve its signature: one teal circular medallion, two white opposing angular chevrons and exactly three separate white square dots between them, like <···>. Keep the solid, approximately straight diagonal legs of the chevrons, original left-to-right order, spacing and centered symmetry. Use a single centered teal silhouette with genuine transparent alpha outside the circle. Make the disc about 84% of the square canvas. The white mark is about 82% of the disc width, with clear spacing around each dot.
Apply Microsoft's Windows app icon design guidelines: orthographic front view, simple geometric forms based on a 48-unit grid, slight corner rounding on the white glyphs, two flat visual levels. Use a subtle smooth teal gradient from a lighter upper-left to deeper lower-right, echoing the original teal. Add at most an extremely soft short contact shadow immediately inside the medallion at the white shapes. Keep it clean on light and dark surroundings and legible at 16 and 24 pixels.
One 1024-by-1024 square isolated app logo. No square backplate, enclosing outline, glossy reflection, sticker border, text, checkmark, braces, hard shadow outside the circle, mockup or platform logos.
```

### SwiftUI

```text
Use case: logo-brand. Adapt the attached official CP Editor macOS application icon for CPeditor-Native (SwiftUI on macOS 26). Preserve the three distinctive elements of this macOS-specific reference: a very light neutral plate, a centered teal circular emblem, and the white <···> sign inside the disc. The letterless sign consists of two broad opposing angle brackets with exactly three separate evenly spaced little square white dots between them. Both bracket tips point outward.
Modernize it per Apple's App Icons Human Interface Guidelines for an unmasked static PNG. Extend the warm-white or barely mint-tinted, fully opaque plate all the way to all four sharp corners of the perfectly square canvas. Put a single rich teal disc exactly in the center, about 72% of the canvas width, with a nearly flat fill or barely perceptible teal tonal shift. Make the centered white glyph approximately 81% of the disc width, with restrained corner softening and ample negative space between the two brackets and each of the three dots, for strong small-size legibility. Treat the emblem as one simple motif. Use clean, crisp vector-like surfaces. The background, disc and white mark should read as plain, distinct shapes.
Produce one 1024-by-1024 square app icon master, front view, edge to edge. Let macOS apply its own system mask and lighting: no baked rounded outer corners, no outer margin, no transparency, no specular highlights, no bevel, no shadows, gradients on the glyph, outlines, blur, reflection, glow, mockup, extra text, extra symbols or platform logos.
```

</details>

## 2026-12-05T22:59:09+08:00 — 优化 macOS 工作区的 SwiftUI 动效

- 在文档标签选中、悬停、横向滚动以及仅测试与输出布局切换时加入短过渡。保留原生 Inspector 的分栏行为，动画作用在局部视图上，避免改变原生编辑器的挂载和撤销历史。
- 测试面板的计数、任务状态、判题徽章和图标按钮增加过渡。编译输出卡片沿用滚动区内的可折叠结构，展开时旋转箭头并淡入诊断，测试卡片高度也平滑过渡。动效遵循 macOS「减弱动态效果」设置，开启时标签拖动直接提交新顺序。
- 在 macOS 27.0.1 arm64 执行 `CPN_REQUIRE_GNU_CPP=1 bash script/test_macos.sh`，18 个套件的 114 项测试全部通过，涵盖编译失败时双栏可见、两种编辑器的挂载与撤销历史及标签顺序持久化。重新构建并启动 `out/macos` 应用，实测标签切换、仅测试布局、测试卡片展开和收起。使用 GCC 编译 `1116A.cpp`，确认失败后仍显示编辑器和诊断，且诊断可收起并再次展开。系统级减弱动态效果开关未在本轮手动切换。
- 首次推送因远端 `main` 有更新而被拒绝。获取远端提交后将本次改动变基到远端最新版本，合并 `walkthrough.md` 的追加记录并保留双方内容。
- 基于更新后的主干再次运行全部 114 项 macOS 测试并通过，使用主干已有的 0.1.2 版本元数据重新构建及启动应用，再次确认 GCC 编译失败时双栏可见。

## 2026-12-05T23:13:11+08:00 — 回退通用动效并调整 macOS 标签操作过渡

- 将编译输出、测试面板、徽章、通用按钮和工作区布局恢复到 `df7332a` 之前的实现。在本机 Safari 无痕窗口对照紧凑标签的新建、切换与关闭。
- 将标签宽度变化和开关过渡限定在标签条。切换时由 SwiftUI 的玻璃几何匹配衔接选中胶囊，拖动时标签直接跟随指针，邻居让位，放手后滑入目标位置。以稳定文档 ID 驱动标签变化，使用每次拖放各自的完成标识，并在系统减弱动态效果开启时直接提交排序。
- 在 macOS 27.0.1 arm64 重建并启动 `out/macos` 应用，使用隔离工作区实测新建、关闭、切换、拖动排序以及新增标签超出可见宽度时的选中状态。未逐帧比对 Safari 动画曲线。`CPN_REQUIRE_GNU_CPP=1 bash script/test_macos.sh` 的 114 项测试全部通过，包括编译失败后双栏可见测试。

## 2026-12-05T23:31:39+08:00 — 修复 macOS 标签溢出遮挡新建按钮

- 在实际 14 个标签的仅编辑器窗口复现右侧选中胶囊越过滚动栏并覆盖新建按钮。旧实现把标签材质的合成容器放在滚动区之外，虽然辅助功能树仍列出按钮，绘制结果却遮住了它。
- 先给新建按钮、间距和两侧留白分配宽度，再将剩余宽度作为固定的标签滚动视口。把玻璃合成容器移入滚动区，使选中胶囊和标签内容受同一边界裁切。工作区恢复、选中项变化、标签数量或视口宽度变化时，按需将活动标签滚入视口。
- 在 macOS 27.0.1 arm64 重建并启动本地应用，在实际 14 个标签的分栏和仅编辑器布局目视确认末尾选中胶囊完整且新建按钮独立可见。按屏幕坐标点击标签栏加号，确认新建并选中临时空白标签，再将其关闭并恢复原选中项。增加标签栏宽度预留及滚动阈值断言，`CPN_REQUIRE_GNU_CPP=1 bash script/test_macos.sh` 的 114 项测试全部通过。

## 2026-12-06T17:19:33.7220679+08:00 — 为双端 Logo 增加框架角标

- 为两版 1024 × 1024 Logo 各导出一个带角标的展示版本。右下角以蓝底白字标识 WinUI 3，以橙底白字标识 SwiftUI。两枚角标由内置 ImageGen 生成，使用框架名称与自制底形。 [WinUI 3 角标版](docs/branding/cpeditor-native-winui3-badged.png) · [SwiftUI 角标版](docs/branding/cpeditor-native-swiftui-badged.png) · [Microsoft 品牌指南](https://www.microsoft.com/en-us/legal/intellectualproperty/trademarks) · [Apple 品牌指南](https://www.apple.com/legal/intellectual-property/guidelinesfor3rdparties.html)
- 合成时保留角标自身的宽高比，将两个 330 像素宽的角标按同一右下锚点放置。原画内的尖括号和三个方点与角标之间均有间隔。
- 在 Windows 10 22H2（19045）、PowerShell 7.6.9 上逐像素核对，两个导出文件在各自角标矩形外与原稿完全一致。WinUI 3 仍为四角透明的 RGBA，SwiftUI 为不透明 RGB。以白色和 `#202020` 背景检查 256、128、64、32 和 24 像素。128 像素预览可读出框架名，24 像素下可借蓝、橙两色区分。
- 首次推送因远端 main 已新增三个 macOS 提交而被拒绝。将本次提交重放至远端新版本，并保留双方的记录。

<details>
<summary>内置 ImageGen 的角标提示词</summary>

### WinUI 3

```text
Use case: logo-brand. Produce ONLY a small original framework-identification badge that will be composited onto the lower-right of a CPEditor-Native project icon. Print exactly “WinUI 3” in a bold clean geometric sans-serif, with a single narrow but unmistakably visible space before 3 and precise capitalization. The exact printed text is WinUI 3. Center the text in one row in a solid saturated dark royal blue (#244FBD) horizontal rounded rectangle with modest Fluent-style corner rounding (corner radius about one sixth of its height). Approximate rectangle aspect ratio 2.7:1. White lettering in ideal high contrast, comfortable symmetric padding all around, optically centered. Use a flat crisp front-facing design and uniform clean curves. A very thin warm-white keyline outside the rectangle is optional for separation over teal or dark backgrounds. Badge only, large and centered in the output with true transparent alpha everywhere outside it. No other words, logos, glyphs, color gradients, textures, shadows, reflections, glow, bevel or mockup. No Windows panes, no Microsoft insignia and no official product logo; the custom badge identifies the edition by name.
```

### SwiftUI

```text
Use case: logo-brand. Produce ONLY a small original framework-identification badge that will be composited onto the lower-right of a CPEditor-Native project icon. Print exactly “SwiftUI” in a bold clean geometric sans-serif with precise capitalization and no space. The exact printed text is SwiftUI. Center the text in one row in a solid warm dark burnt orange (#B04425) horizontal rounded rectangle with continuous softly rounded corners (corner radius about one third of its height). Approximate rectangle aspect ratio 2.7:1. White lettering in ideal high contrast, comfortable symmetric padding all around, optically centered. Use a flat crisp front-facing design and uniform clean curves. A very thin warm-white keyline outside the rectangle is optional for separation over teal or dark backgrounds. Badge only, large and centered in the output with true transparent alpha everywhere outside it. No other words, logos, glyphs, color gradients, textures, shadows, reflections, glow, bevel or mockup. No bird or Apple insignia and no official product logo; the custom badge identifies the edition by name.
```

</details>

## 2026-12-06T17:33:24.9565428+08:00 — 接入 macOS SwiftUI 应用图标

- 用批准的 [SwiftUI 角标版](docs/branding/cpeditor-native-swiftui-badged.png) 作为 `.app` 的图标源。现有 SwiftPM 打包脚本用 `sips` 生成 16–512 pt 的标准和 Retina 尺寸，再用 `iconutil` 生成 `Contents/Resources/AppIcon.icns`。`CFBundleIconFile` 指向该资源，暂存包包含图标并签名后才退出旧应用进行替换。 [Apple 应用图标规范](https://developer.apple.com/documentation/bundleresources/information-property-list/cfbundleiconfile)
- macOS CI 将角标原稿纳入触发范围。打包核验会读取最终清单、解包 ICNS、检查最小和最大分辨率的文件，并验证应用包签名。打包步骤独立于测试通过状态运行，便于定位应用包问题。基线 `69692a0` 的现有 Inspector 对比度测试失败曾使该步骤跳过。 [基线 macOS CI](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/47536717980)
- Windows 10 22H2（19045）、PowerShell 7.6.9 上完成 Bash 语法、plist、PNG 规格与工作流配置检查。原生图标打包及签名由 macOS CI 核验。
- 原生 macOS CI 已构建 `CPEditorNative.app`，通过 ICNS 解包及尺寸文件核验、严格签名检查和 Core 17/17。Swift 测试共 114 项，基线同一 Inspector 对比度断言仍失败。Finder 和 Dock 的显示效果留待实机目视核对。 [macOS CI](https://github.com/A-BenLi06/CPeditor-Native/actions/runs/47633752598)

## 2026-12-06T17:41:24.1879443+08:00 — 接入 Windows WinUI 3 应用图标

- 将 [WinUI 3 角标版](docs/branding/cpeditor-native-winui3-badged.png) 接入 MSIX 的开始菜单、任务栏、磁贴、Store 与启动画面资源。PowerShell 7 生成脚本从统一源图导出 22 张 PNG，并使用相同内容生成含 16、24、32、48 和 256 像素的 ICO。项目显式登记图片资源，由 PRI 选择缩放、目标尺寸和显示形式。
- 将 ICO 嵌入 EXE 并提供给 WinUI 3 原生窗口标题栏。应用自绘标签栏使用同套包内图片资源。 [Microsoft 应用图标资源规范](https://learn.microsoft.com/en-us/windows/apps/design/iconography/app-icon-construction) · [标题栏图标文档](https://learn.microsoft.com/en-us/windows/apps/develop/title-bar?tabs=winui3)
- 在 Windows 10 22H2 专业工作站版（19045 x64）、PowerShell 7.6.9 上，Release x64 的应用构建为 0 警告、0 错误，编辑提交文本、Core Adapter、Session 与 Companion 测试均通过。首轮 Core 的 Companion 并发断言失败，在初始化 MSVC 环境后串行复跑通过 17/17。
- 核对 22 张包内 PNG 的 SHA-256、对应的 PRI 资源条目和嵌入 EXE 的 ICO。完成 MakeAppx 验证打包，在已有 v0.1.2 安装旁注册独立测试包族，实际启动 Release EXE 并目视确认带蓝角标的标志出现在窗口标题栏，验证后注销临时包族。证据位于 `out/windows/x64/Release/logo-check-6989fd40/`，串行测试日志位于 `out/windows/x64/Release/ctest-logo-serial.log`。


## 2026-12-06T22:05:12.5805821+08:00 — 精细化 WinUI 3 Fluent 2 状态胶囊、矢量圆点与样例表头对齐

- 针对用户反馈及实机截图定位导致状态标签变形的四处根因：`TestView::verdict_badge` 所在 `StackPanel` 被 WinUI 3 默认 `CheckBox`（`MinHeight="32"`）撑高且徽章未设置 `VerticalAlignment::Center`，使 `AC` 标签被拉成 `28×32px` 矩形；`Expected` 列头 `has_expected_box` 同样受 `MinHeight="32"` 影响导致首行与 `Input`/`Output` 不齐；标签页脏点使用小尺寸 `Border` 在非整数缩放下易出现锯齿；全局状态徽章缺少统一高度、细边框、矢量指示点与 `BlockLineHeight` 光学居中。
- 在 `pch.h` 引入 `<winrt/Microsoft.UI.Xaml.Shapes.h>`，并在 `MainWindow.xaml`、`MainWindow.xaml.h`、`MainWindow.xaml.cpp`、`MainWindow.Tests.cpp`、`MainWindow.Companion.cpp` 与 `MainWindow.Settings.cpp` 完成以下重构：
  - 将 `SummaryBadge`、`OutdatedBadge`、`verdict_badge` 与编译器 `Expander` 头部胶囊统一为 `Height=20`、`CornerRadius=10`、`BorderThickness=1` 跑道形徽章，内置 `5×5` `Shapes::Ellipse` 状态圆点与 `LineStackingStrategy::BlockLineHeight` + `Margin="0,0,0,1"` 光学居中文本（局部显式使用 `Shapes::Ellipse` 限定以避开 `<wingdi.h>` 全局 `::Ellipse` 重名）；补充 `"Outdated"` 与 `"Running"` 语义边框/底色。
  - 将标签栏 `tab_badge` 规范为 `Height=18`、`MinWidth=28`、`CornerRadius=9`、`BorderThickness=1`，并将 `tab_dirty_dot` 替换为平滑矢量 `7×7` `Shapes::Ellipse`。
  - 锁定 `make_column_header` `Height=30`，为样例开关 `enabled_box` 与 `has_expected_box` 设置 `MinHeight=0`、`20×20` 约束，使样例标题栏与三列表头行高严格对齐。
  - 将编译区 `compiler_accent_bar` 升级为 `Expander` 头部的 `compiler_badge` + `compiler_dot` + 次级耗时 `compiler_meta`，在 `WorkspaceStatusBar` 增加 `1×11` 纵向分隔线并将 Companion 监听指示收拢进 `18px` 胶囊（`StatusCompanionBadge`）。
  - 实现 `RefreshThemeSensitiveBadges()` 并接入窗口构造、`ActualThemeChanged` 与 `ApplyWorkspaceUiPreferences()`，确保浅/深主题切换后所有已判题、过期与运行态标签即时同步配色。
- 在目标平台 Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` x64，VS 2026 Build Tools v145 / Windows SDK `10.0.26100.0` / PowerShell 7.7.0）依次执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`，均退出 `0`：`CPEditorNativeWindows.vcxproj` Debug 与 Release 均为 **0 警告 0 错误**；`verification-report.json` 与 `build-result.json` 确认 `automatedPassed`、`coreTestsPassed`、`bridgeTestsPassed`、`sessionTestsPassed`、`companionTestsPassed` 全为 `True`；Release 包 `CPEditorNative.Windows.M0_0.1.2.0_x64__z382nevsts2ce` 成功部署至 `out\windows\x64\Release\layout` 并激活运行（`PID 24928`，相隔 3 秒两次查询均 `Responding: True`，已加载 `125` 个模块，近 15 分钟 `Application` 事件 `1000`/`1001` 崩溃记录为 `0`）。交互式桌面 `WinSta0\Default` 的实际视觉效果留待用户验收；未修改版本号（保持 `0.1.2`）及任何第三方子模块。


## 2026-12-07T00:44:43.3283207+08:00 — 修复 C++/WinRT 单参 CornerRadius/Thickness 初始化及状态徽章细节

- 排查用户反馈「CE 等标签还是不对」与实机截图放大细节：C++/WinRT 中的 `CornerRadius`（`{TopLeft, TopRight, BottomRight, BottomLeft}`）和 `Thickness`（`{Left, Top, Right, Bottom}`）为四分量 POD 结构体；`CornerRadius{10}`、`Thickness{1}`、`Thickness{20}` 这类单参花括号聚合初始化仅赋值首字段并将后三个分量置零（等价于 `{10, 0, 0, 0}`、`{1, 0, 0, 0}`、`{20, 0, 0, 0}`）。XAML 声明的 `SummaryBadge` 使用属性语法正常四角成圆并带完整 1px 边框，而 C++ 代码构建的标签页 `tab_badge`（如 `CE`）、编译器 `c_badge`、样例 `verdict_badge`（如 `Not run`）、样例卡 `outer`、`shell` 框、`c_exp`、`empty_card`、`empty_add_btn`、Companion 预览卡与 Settings `expander` 均出现仅左上角圆弧（斜切鲨鱼鳍形状）和仅左侧有 1px 边框的缺陷。同时一并发现并确认：`NotRun` 样例仍渲染深灰 `stripe` 与 `0 ms`、`c_out_text` 末行被横向滚动条遮挡，以及 `5×5` / `7×7` 圆点在偶数字高容器内存在半像素竖直偏移。
- 在 `MainWindow.xaml.cpp`、`MainWindow.Tests.cpp`、`MainWindow.Companion.cpp`、`MainWindow.Settings.cpp` 与 `MainWindow.xaml` 完成如下修改：
  - 将全仓库 `apps/windows` 内所有非零 `CornerRadius` 与 `Thickness` 初始化统一补全为四分量形式（`{r, r, r, r}`、`{t, t, t, t}` 及列头 `bar` 顶角 `{5, 5, 0, 0}`），并通过 `Select-String` 全局扫描确认仅剩余零值 `Thickness{0}`。
  - 将 `tab_badge` 横向内边距调整为 `Padding(7, 0, 7, 0)`，将 `SummaryDot`、`OutdatedDot`、`StatusCompanionDot`、`tab_dirty_dot`、`c_dot` 与 `verdict_dot` 统一设为 `6×6` 矢量 `Ellipse` 以实现整像素居中。
  - 在 `MainWindow::RenderResult` 中对 `result->verdict == "NotRun"` 的样例显式保持透明 `stripe` 与空耗时文本（不再在未运行状态展示灰色竖条与 `0 ms`）。
  - 在 `AddRestoredDocument` 中为 `c_out_text` 增加 `Padding(0, 0, 0, 14)`，使编译诊断文本与覆盖层横向滚动条留出安全间距。
- 在目标平台 Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` x64，VS 2026 Build Tools `v145` / Windows SDK `10.0.26100.0` / PowerShell `7.7.0`）先后执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch`，均退出 `0`：`CPEditorNativeWindows.vcxproj` 在 Debug 与 Release 下均为 **0 警告 0 错误**；`verification-report.json` 与 `build-result.json` 确认 `automatedPassed`、`coreTestsPassed`、`bridgeTestsPassed`、`sessionTestsPassed`、`companionTestsPassed` 全为 `True`；Release 包 `CPEditorNative.Windows.M0_0.1.2.0_x64__z382nevsts2ce`（`out\windows\x64\Release\layout`）重新激活运行新进程 `PID 63196`（相隔 3 秒两次查询均 `Responding: True`，加载 `125` 个模块，`Application` 事件 `1000`/`1001` 崩溃记录为 `0`）。未改动版本号（`0.1.2`）及任何第三方子模块。

## 2026-12-07T17:18:24.2136555+08:00 Windows 行内状态与测试面板对齐

- 将标签页结果、测试摘要、编译结果、样例判定与 Companion 监听状态改为行内文字，共用 XAML 字号与垂直居中样式。移除胶囊边框、填色、重复圆点、固定行高与逐处微调的像素偏移，保留结果颜色、未保存标记与运行进度提示。
- 工具栏与可滚动测试列表共用 XAML 边距资源，让操作按钮组和下方卡片的左右边缘对齐。
- Windows 10 22H2 x64，PowerShell 7：Release 验证脚本通过，包括 17 项 Core 测试以及运行器、会话、Companion 测试与 WinUI 构建。现有窗口含未保存文档，本次未重新部署，未对新版窗口做实机目视验收。


## 2026-12-13T22:08:08.3233262+08:00 — v0.1.3 Windows x64 预览发布与实机安装验收

- 按 `0.1.x` 版本规则将版本号由 `0.1.2` 递增至 `0.1.3`（更新 `CMakeLists.txt`、`apps/macos/AppMetadata.plist` 为 `0.1.3` / `CFBundleVersion 4`、`Package.appxmanifest` 为 `0.1.3.0`），编写 `docs/releases/v0.1.3.md`（收录自 `v0.1.2` 以来的 WinUI 3 角标图标、四分量 `CornerRadius`/`Thickness` 修复、行内状态与测试面板对齐以及 macOS 源码同步改动）并更新根目录 `README.md` 与 `docs/status.md`。
- 在目标平台 Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` x64，VS 2026 Build Tools `v145` / Windows SDK `10.0.26100.0` / PowerShell `7.7.1`）运行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64` 退出 `0`：`CPEditorNativeWindows.vcxproj` **0 警告 0 错误**，`build-result.json` 与 `verification-report.json` 中 `automatedPassed`、`coreTestsPassed`、`bridgeTestsPassed`、`sessionTestsPassed`、`companionTestsPassed` 全为 `True`；内置 manifest 版本为 `0.1.3.0`。
- 运行 `pwsh -File ./tools/windows/package-preview.ps1` 生成 `out/releases/v0.1.3/CPEditor-Native-v0.1.3-windows-x64.zip`（`35,954,100` 字节，`57` 个文件，SHA-256 为 `b5369f7ef5a6c6fd7308aebfb14a977aa6948d1c80aa256dcbe8098fd932086b`）与 `out/releases/v0.1.3/SHA256SUMS.txt`。
- 在 `out/releases/v0.1.3/extracted-verify/` 完成全量实机安装核验：确认 `SHA256SUMS.txt` 匹配、`App/AppxManifest.xml` 为 `CPEditorNative.Windows.M0` `0.1.3.0` `x64`、`App/Toolchains/cpp-msvc.json` 与 `tools/windows/profiles/cpp-msvc.json` 一致，且 `Microsoft.VCLibs.140.00.appx`、`Microsoft.VCLibs.140.00.UWPDesktop.appx`、`Microsoft.WindowsAppRuntime.1.7.msix` 的 Authenticode 签名均为 `Valid`。从解压目录执行 `Install.ps1` 将已安装应用由 `0.1.2.0` 升级注册至 `0.1.3.0` 并激活启动 `PID 17164`（相隔 2 秒两次查询均 `Responding: True`，加载 `125` 个模块，`Application` 事件 `1000`/`1001` 崩溃记录为 `0`）。本次未在 macOS 主机执行构建或打包，macOS 预览包仍沿用 `v0.1.1`。


## 2026-12-14T18:38:57.1272050+08:00 — 双端增加「默认编译器」设置并统一默认为 G++

- **Windows 端（WinUI 3）**：
  - 修改 `apps/windows/CPEditorNativeWindows/runner-settings.json`，将 `defaultToolchains` 的 `"cpp"` 与 `"plain"` 由 `"cpp-msvc"` 改为 `"cpp-gcc-windows"`（G++），并将 `cpp-gcc-windows` 移至 `toolchains` 列表首位。
  - 扩展 `WorkspaceUiPreferences`（`RecoveryModel.h` / `RecoveryModel.cpp`）支持 `default_toolchains` 工作区偏好序列化、还原与非法语言/缺席工具链校验，保持对旧版未含该字段恢复文件的兼容；在 `MainWindow.xaml.h` / `MainWindow.xaml.cpp` 新增 `DefaultToolchainForLanguage()`，串联新建文档、恢复兜底、切换语言与 `MainWindow.Companion.cpp` 导入默认工具链。
  - 在 `MainWindow.Settings.cpp` 的 `Toolchains` 分组顶部新增 `Default C++ compiler` 下拉框（词条 `SettingsDefaultToolchainLabel` / `SettingsDefaultToolchainDescription` 置于 `Strings/en-US/Resources.resw`），选中后立即持久化至工作区恢复文件而不改动已有文档当前的工具链。
  - 在 `CoreRunnerTests.cpp` 增加 `cpp`/`plain` 默认为 `cpp-gcc-windows` 断言，在 `SessionTests.cpp` 增加 `default_toolchains` 往返持久化及三类非法输入拒绝测试。
- **macOS 端（SwiftUI）**：
  - 延续 `running.json` 中 `"default_profile_id": "macos-gcc-cpp17"`（GNU G++）；在 `RunController.swift` 新增独立 `defaultProfileID` 与 `defaultProfile` 并于 `recoverToolchains` 兼容恢复（缺失旧字段时回退 `macos-gcc-cpp17`）；在 `RecoveryController.swift` 的 `WorkspaceNativePreferences` 添加可选 `defaultProfileID` 字段。
  - 在 `Workspace.swift` 新增 `selectDefaultToolchain(_:)`，在 `createDocument`、`open`、无预设工具链的标签切换及 `companionDefaults` 中使用默认编译器；在 `SettingsView.swift` 的 `Toolchain` 分组顶部新增 `Default Compiler` 选择器（`Localizable.strings` 新增 `settings_default_toolchain`）；在 `SettingsTests.swift` 新增 `defaultToolchainDefaultsToGCCAndPersistsAcrossRecovery` 与只读工作区保护断言。
- **验证状态**：
  - 本机（Windows 10 22H2 专业工作站版 `10.0.19045` / SKU `161` x64，VS 2026 Build Tools `v145` / Windows SDK `10.0.26100.0` / PowerShell `7.7.1`）依次执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`：`CPEditorNativeWindows.vcxproj` 在 Debug 与 Release 下均为 **0 警告 0 错误**，`build-result.json` 与 `verification-report.json` 中 `automatedPassed`、`coreTestsPassed`、`bridgeTestsPassed`、`sessionTestsPassed`、`companionTestsPassed` 全为 `True`；Release 包 `CPEditorNative.Windows.M0_0.1.3.0_x64__z382nevsts2ce`（`out\windows\x64\Release\layout`）已激活运行 `PID 26152`（相隔 3 秒两次查询均 `Responding: True`，加载 `125` 个模块，`Application` 事件 `1000`/`1001` 崩溃记录为 `0`）。
  - 本机为 Windows 主机，未在本机执行 macOS 构建与测试；macOS 改动将在推送后由 GitHub Actions `macOS 原生验证`（`xcode-27`）验证。未改动版本号（保持 `0.1.3`）及任何子模块。


## 2026-12-14T19:20:47.1405826+08:00 — Windows 编辑器默认 Backspace 整级删除软制表符

- **问题与原因**：`WinUIEditAdapter` 启用了 `UseTabs(false)` 以 4 空格替代 `\t` 缩进，但未开启 `BackSpaceUnIndents(true)` 且 `EditorAssist` 仅在行尾/括号对场景接管 `Backspace`；结果在行首缩进处按 Backspace 时默认按单个空格退格（需要按 4 下才能删完一级缩进）。
- **改动实现**：
  - 在 `EditorAssist.h` / `EditorAssist.cpp` 新增 `EditorAssist::plan_backspace_unindent(line_before_caret, indent_width)`：当光标位于当前行前导空白内且光标前以空格结尾时，按当前 `tab_width`（如 4 或 2）计算需删除至上一制表位的空格数（余数非 0 则对齐删除余数个，整除则整级删除 `indent_width` 个；仅 1 格或光标前含非空白/制表符结尾时交回原生单字退格），避免误伤行中空格或已插入的代码。
  - 在 `WinUIEditAdapter.cpp` 构造及 `set_tab_width()` 中显式开启 `editor_.BackSpaceUnIndents(true)`，并调整 `handle_preview_key_down()` 对 `VirtualKey::Back` 的路由顺序：有选区时走原生删除；无选区时若开启 `Pair` 先尝试 `plan_backspace`（空括号/引号配对删除），未命中则执行 `plan_backspace_unindent`（包含 `Pair` 关闭状态，且保持单步撤销 `BeginUndoAction`/`EndUndoAction` 与 IME 组合输入保护）。
  - 在 `apps/windows/tests/CoreRunnerTests.cpp` 的 `editor_assist_tests()` 新增 9 组断言，覆盖 `4` 空格、`8` 空格、`6→4` 制表位对齐、`3` 空格、单空格回退、`\t` 后软缩进、裸 `\t`、行中空格不误删以及 `tab_width == 2` 等边界场景。
- **验证与实机状态**：
  - 在目标机 Windows 10 22H2 专业工作站版（`10.0.19045` / SKU `161` x64，VS 2026 Build Tools `v145` / Windows SDK `10.0.26100.0` / PowerShell `7.7.1`）先后执行 `pwsh -File ./tools/windows/verify.ps1 -Configuration Debug -Platform x64` 与 `pwsh -File ./tools/windows/verify.ps1 -Configuration Release -Platform x64 -Deploy -Launch` 均退出 `0`：`CPEditorNativeWindows.vcxproj` 在 Debug 与 Release 下均为 **0 警告 0 错误**，`build-result.json` 与 `verification-report.json` 中 `automatedPassed`、`coreTestsPassed`、`bridgeTestsPassed`、`sessionTestsPassed`、`companionTestsPassed` 全为 `True`。
  - Release 包 `CPEditorNative.Windows.M0`（`0.1.3.0`，`out\windows\x64\Release\layout`）已部署激活并稳定运行 `PID 8460`（相隔 3 秒两次查询均 `Responding: True`，加载 `125` 个模块，`Application` 事件 `1000`/`1001` 崩溃记录为 `0`）。未改动版本号（`0.1.3`）及任何第三方子模块。

## 2026-12-14T22:02:17+08:00 macOS 编译与运行状态样式

- 参照 WinUI 3 的 InlineStatusTextStyle 和 VerdictBrush，标签页、运行摘要、编译输出和样例统一采用 12 点常规彩色文字，去掉状态胶囊。按浅色和深色外观切换颜色，过期状态单独标明。
- 保留判题汇总优先级和标签页动效。窄标签页的长状态沿用图标或进度指示器，悬停显示文字。
- macOS 新增状态配色分类测试，启用 GNU C++ 的 18 组 116 项测试通过。build_and_run.sh --verify 重建并启动成功。未在 Windows 运行或逐项对照截图。

## 2026-12-29T13:18:09.0047446+08:00 Windows 与 macOS 的正则文件名建议

- 两端在 Settings → Editor 增加 Suggested filename。首次保存与另存为时，优先用 Companion 题目名，其次用原文件主名或未命名标签标题。使用首次匹配和模板构造建议名，例如正则 ^([A-Z][0-9]*) 配合模板 CF_$1 可把 A2. Sum 转成 CF_A2.cpp。用户可在原生保存框里继续修改。
- Windows 使用系统 ICU，macOS 使用 NSRegularExpression，支持完整匹配、编号捕获组和字面美元符号。沿用文档或语言扩展名，空规则、未命中、路径字符与不可用名称回退到原建议。应用设置前检查表达式、捕获组与偏好容量。
- 规则写入工作区原生偏好，导入题名在文档偏好容量允许时随会话恢复，兼容旧会话。两端补充提取、Unicode、保留名、非法规则与恢复测试。
- Windows 10 22H2 x64、PowerShell 7：Release 的 17 项 Core 测试、桥接、会话与 Companion 测试均通过，单独重编会话测试后再次通过。WinUIEditor 旧响应文件引用了本机 SDK 已替换的 ProfileRetailInfoContract 1.0，备份后由 MSBuild 重新生成，继续应用构建。macOS 由推送触发原生工作流，本机未执行 macOS 测试。

## 2026-12-29T13:26:31.6076131+08:00 从文档读取恢复快照中的题名

- Windows 重新生成过期 SDK 响应文件后，WinUIEditor 与 Release x64 应用均构建成功，应用项目 0 警告、0 错误。macOS 首轮原生工作流的文件名规则和设置恢复测试通过，另有 Companion 导入及恢复刷新断言失败，以及上一版已出现的编译面板对比度断言失败。
- 快照此前读取收件箱的可观察预览，使翻页、导入和启动刷新都能额外触发会话保存。改用导入时写入文档的题名，显示和保存框仍可查询收件箱。补充从真实 Companion 导入到建议文件名的集成断言。已通过差异检查，推送后由 macOS 原生工作流复测。

## 2026-12-29T14:04:46.5193917+08:00 准备 v0.1.4 Windows x64 预览发布

- 沿用最近两版的 Windows x64 预览分发方式。将 CMake 和 macOS 短版本同步为 0.1.4，macOS 构建号为 5，Windows 包版本为 0.1.4.0。更新下载入口、实施状态与发布说明，列出正则建议名、默认 G++、软制表符退格和 macOS 状态样式调整。
- Windows 10 22H2 x64、PowerShell 7.7：执行 tools/windows/verify.ps1 -Configuration Release -Platform x64 通过，Core 17/17、宿主桥接、会话、Companion 和 WinUI 3 均通过，主项目 0 警告 0 错误。
- 使用 package-preview.ps1 打包并独立解压校验。ZIP 共 35,971,169 字节、57 个文件，SHA-256 为 f9cf1b451100ca0aaf9f3d9d88c5061ccf15b1f4669dce73455accd66dffc589。已核对架构、版本、EXE、安装脚本、说明、MSVC 默认配置与 3 个依赖包签名。此次未在本机安装或启动。
- macOS 源码随标签收录。此前 22cc440 的原生验证通过文件名、恢复和 Companion 用例，仍有编译错误面板对比度测试失败。本版仅附 Windows 二进制包及校验文件。

## 2026-12-29T17:46:53.3162552+08:00 双端独立品牌 Runquill

- 使用 Runquill 作为产品显示名，更新 Windows 窗口、开始菜单、恢复说明、安装提示与后续 ZIP 名称，以及 macOS 菜单、窗口、Finder 应用包与 CI 检查路径。将比较器显示名简化为 Strict，原有比较逻辑和存储标识继续沿用。保留包身份、恢复路径和工作区命名空间，方便已有用户继续使用本地会话。README 说明旧版下载和截图对应的品牌及上游关系。
- 通过内置 ImageGen 生成[透明羽笔原稿](docs/branding/runquill.png)和[暖白底 macOS 原稿](docs/branding/runquill-macos.png)。用项目脚本生成 Windows 的 22 个 PNG 和多尺寸 ICO。旧图只供历史记录引用。公开搜索初筛没有发现同名代码编辑器，未完成商标权属检索。
- Windows 10 22H2 x64、PowerShell 7.7：MSBuild Release x64 应用构建 0 警告 0 错误。使用 MakePri 核对编译后名称，检查 16、32、48、256 像素效果，逐项验证 ICO 五个图层与 PNG 一致。校验两端显示名、macOS plist、Bash 与 PowerShell 脚本语法。macOS 原生构建由 GitHub Actions 执行。
- ImageGen 原稿提示词：A single striking original app icon logo for Runquill, a programming editor. On a transparent canvas, an iconic bold geometric folded-paper quill feather, pointing from a sharp lower-left writing tip diagonally up to a softly curved broad upper-right tip, like an elegantly cut racing feather. The feather is a compact silhouette with an asymmetric deep triangular cutout on the right edge, and a strong diagonal negative-space slit for the shaft. Use just three large, clean, contiguous folded planes: bright golden apricot orange upper left, intense tangerine and deep vermilion red lower right, and a small dark indigo ink nib at the bottom left. The diagonal cut suggests speed. Very simple crisp flat vector-like shapes, excellent contrast and legibility at 16px. One single connected symbol. Icon occupies 88% of square canvas, centered with even transparent margin, no background plate, no shadows, no framing shape, no outline, no typography, no writing, no letters, no extra details, no dots, no code brackets, no teal, no bevel, no mockups. Square 1:1.
- ImageGen macOS 变体提示词：Create the macOS app icon artwork for this exact Runquill brand. Preserve this supplied orange red folded feather symbol exactly, its silhouette and colors and diagonal cut. Scale it to 70% of total canvas width and height centered optically. Set on a soft, opaque warm porcelain white, very subtly shaded full-bleed square background going all the way to all four corners. Add the slightest soft contact shadow under the feather to give physical depth. No app tile edges, no rounded corners, no outer margins or frames, no text, no additions, no extra marks. Square 1:1 high resolution master.

## 2026-12-29T23:39:36.9685155+08:00 AC++ 品牌标志

- 以 ImageGen 的绿色 AC++ 字标初稿为基础，手绘 SVG 路径，用镂空对勾表达评测通过，将两个加号放入 C 的开口。调整边距和字腔，避免透明边缘杂点。
- 新增 docs/branding/acpp.svg 和透明 acpp.png。仅交付标志，未替换双端应用资源。
- Windows 上用 resvg 从矢量源导出 2048 × 1536 PNG，并检查 384 和 48 像素宽预览，确认对勾和两个加号可辨。

## 2026-12-30T23:47:12.0703835+08:00 AC++ 采用 C<< 标志

- 按用户选定的右上方案重绘 docs/branding/acpp.svg，以 C 的开口容纳 C++ 流插入运算符，复用同一个小于号路径，保持笔画、间距和中心线一致。单色 #00865B，去掉对勾和双加号。
- Windows 上通过 resvg 导出 2048 × 2048 透明 acpp.png，核对尺寸和角落透明度，检查 256、48、32、16 像素预览。仅更新品牌母版，未改动应用打包资源。

## 2026-12-30T23:47:43.0325696+08:00 AC++ 改用左上角的 <<_ 标志

- 根据最新选择替换 C<< 母版。用两个同形的流插入符号笔画和下划线光标呈现代码编辑场景，保留单色绿和透明背景。
- Windows 上通过 resvg 从 docs/branding/acpp.svg 导出 2048 × 2048 的 acpp.png，检查尺寸、角落透明度和 256、48、32、16 像素预览。未更改双端应用打包资源。

## 2026-12-30T23:52:40.4624642+08:00 AC++ 双端品牌与 v0.1.5 预览构建

- 双端显示名统一为 AC++，保留包标识和会话位置。用同一透明母版生成 Windows 磁贴、ICO 和 macOS ICNS。版本更新为 0.1.5，macOS 构建号为 6。
- 下载文件使用 ACpp。macOS CI 在校验图标和临时签名后归档应用与许可，再解压验证签名，便于核对发布附件。
- Windows 10 22H2、PowerShell 7 已生成 Windows 资源，Release x64 Core 测试 17/17 通过。完整宿主构建和远端 macOS 验证结果将在发布记录中补充。

## 2026-12-31T00:01:52.9522777+08:00 v0.1.5 发布核验及 Microsoft Store 准备

- Windows 10 22H2 Release x64 自动验证通过。核对 22 枚 PNG、ICO 的五档图像与 PRI 中的 AC++ 标题。Windows 预览包补带 Boost 许可。
- macOS Actions 52785300982 的 Core、ICNS、应用打包及解压后的严格签名校验通过，ZIP 内确认 AC++.app、0.1.5、构建号 6 和可执行权限。Swift 116/117，WorkspaceUXTests.swift:701 既有编译错误视图左侧对比度测试失败，已在发布说明披露。两份 ZIP 统一计算 SHA-256。
- 新增隐私说明、商店图标、商品页和审核说明草稿。商店打包参数与仓库版本解耦，重建资源映射，测试身份试包 1.1.5.0 通过 MakeAppx 打包、解包和显示名检查，资源项数均为 384。未做全新系统与 WACK 认证。Partner Center 查询时 AC++ 可用，尚未送审。

## 2026-12-31T14:25:52.2598531+08:00 AC++ 商店首次提交准备与 Windows 实机验证

- 在 Partner Center 预留 AC++，创建首个提交草稿。按产品标识重建 x64 MSIX 及资源索引，核对解包后的发布者、架构与版本。保留首次上传文件的校验值和商品截图，便于后续版本复核。
- Windows 10 22H2 上临时注册独立的测试包布局，在 MSVC 下运行最长递增子序列示例，三组样例均通过。截图检查确认不含桌面通知，完成后移除本次创建的独立测试注册。
- Partner Center 已显示定价、属性、包和英文商品页均完成，额外审核说明保存成功。仅分发给桌面设备，认证后手动发布。年龄分级预览仍需发布者确认成年声明和 IARC 条款；此记录不代表已认证或已公开发布。
