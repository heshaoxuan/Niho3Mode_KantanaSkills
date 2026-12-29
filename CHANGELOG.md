# 更新日志 / Changelog

All notable changes to **Nioh 3 Katana Custom Skills Mod** will be documented in this file.

---

## [v1.1.0] - 2026-12-29

### ⚔️ 武技与版本兼容性 / Skills & Compatibility
- 武士风格太刀现支持主武器槽（槽位 1）和副武器槽（槽位 2），修复切到副武器后自定义武技不生效的问题。
- 适配《仁王 3》Ver. 3.01.01，修复四方斩动作 `0x6339` 涉及 `0x40BA` 的琢技（Takumi）加成问题，并为 `ActorSyncRot` 采用跨版本 AOB 特征码。
- 四方斩（Shihogiri）自动解锁时同步解除 `row+0x20` 的前置武技限制。
- 五大轮转按需加载双刀资源包，紫雷总卷按需加载德川国松资源包。切换地图后自动重新获取所需资源。
- 修复按 `Alt+Enter` 切换全屏或游戏重建窗口后武技失效的问题。

### 🧩 插件与诊断 / Plugin & Diagnostics
- 根据 `PatchStatus` 仅启用补丁已生效的武技路由，将参数缓冲区容量扩大至 5120 条。
- 在 `plugins\KatanaCustomSkills.log` 中新增结构化诊断日志，便于排查武技未生效的问题。

### 📖 操作说明 / Controls
- 修正配置器、INI 和使用说明中的按键提示。经典手柄方案（Type B/E）的「组合操作武技 1 / 2」对应 `LB+X` / `LB+Y`。方案 A（Control Type A）和键鼠（KBM）玩家请按游戏内「自定义武技」对应槽位旁显示的按键操作，注意区分「组合操作武技」与「长按重攻击」。

---

## [v1.0.1] - 文档与使用前安全注意事项完善 (Documentation & Safety Guide Update)

### 📖 文档更新 / Documentation
- 在 `README.md` 与随压缩包分发的 `docs/USAGE_RELEASE.txt`（`使用说明.txt`）顶部新增醒目的 **「使用前必看注意事项（安全与避坑清单）」**，集中覆盖 6 项高频问题：
  1. 关闭游戏后先备份存档，并给出带 `pre-restore` 自动保险快照与 SHA-256 校验的精确存档还原命令；
  2. 明确区分 **游戏内离线模式（必须）** 与 **Steam 客户端离线模式（非强制、推荐双重保险）**，并补充恢复联机前的完整卸载检查步骤；
  3. 提醒务必先完整解压压缩包后再运行 `.bat`，切勿在压缩软件预览窗口中直接双击；
  4. 提醒安装、卸载与保存配置后需重启《仁王 3》生效；
  5. 明确标注 5 个独立新武技与四方斩内存自动解锁、「天风·极速改」需拥有并装备 DLC 2 武技「天风」、「巨型突刺」免解锁开箱即用；
  6. 补充 `plugins\dinput8_loader.log` 缺失时的 Windows Defender / 杀毒软件白名单排查指引。

---

## [v1.0.0] - 首次开源正式版 (Initial Open-Source Release)

### ⚔️ 8 大太刀武技与招式强化 / 8 Katana Custom Skills & Enhancements
- **四方斩·三段直放 (`[Shihogiri]`)**：上/中/下段 `LB + X`（可选长按 `Y`）无需先放圆月剑直接释放原版四方斩四连斩，自动解锁并修复琢技红字与武技伤害词条加成。
- **巨型突刺 (`[GiantThrust]`)**：轻装触发「燕返 贰」（可选支持「燕返 壹」）后按 `Y` 丝滑衔接零蓄力瞬发「夜叉一文字·连」超远突刺，支持切换原版瞬发、满蓄与可蓄力版本。
- **天风·极速改 (`[TenpuFast]`)**：全面加速 DLC 2 居合武技「天风」前摇、支持残心快收零硬直瞬发，终段 360° 剑气波扩展至 15 米并同步按比例放大剑气特效。
- **龙闪 (`[DragonFlash]`)**：全新独立武技（`0xD701`，速攻击 → `LB + X`），极速突进命中后绕背瞬移（内置多射线墙体/悬崖安全防卡死检测）并释放超大范围强化五连斩与立体剑气风暴；原版「斩钉截铁·重击」100% 保留。
- **苇名流 - 一字斩 (`[AshinaIchimonji]`)**：全新独立武技（`0xD703`，上段长按 `Y`），上挑+重劈二连强斩，血伤与削精动作值对标满蓄无想剑并享琢技加成；原版「暗影朗月」100% 保留。
- **五大轮转 (`[GodaiRinten]`)**：独立跨武器移植武技（`0xD702`，默认 `LB + X`，支持 `LB + Y` / 长按 `Y`），直接复用双刀常驻 G1A 与 TMG_PACK 动画并将左手刀攻击判定重映射至太刀，大幅优化起手速度。
- **紫雷总卷 (`[PurpleThunder]`)**：独立 Boss 绝技（`0xD704`，`LB + Y`），在 `GlobalResMgr` 中按需动态加载德川国松原版动作、时间轴与紫雷特效（修炼场与全关卡通用），三连挥砍唤起紫雷裂纹后引动大范围雷暴轰击；原版「总卷」100% 保留。
- **瞬步·泽雾 (`[SawagiriDash]`)**：独立武技（`0xD705`，`LB + Y`），直接施展前冲疾步拔刀：空挥自动跳过收刀流畅跑图、命中人形/可控持械妖怪触发原版泽雾定身处决、命中大型妖怪/霸体 Boss 无缝衔接 6.5 米延迟空间二连斩；原版「秘剑·泽雾」100% 保留。

### 🧩 原生零 CE 插件核心 / Native Zero-CE Plugin Engine
- 轻量 `dinput8.dll` 代理插件加载器，自动加载 `plugins\*.dll` 并输出 `plugins\dinput8_loader.log` 诊断日志。
- 纯静态 CRT（`/MT`）编译，无需安装 VC++ Redistributable 或 Cheat Engine。
- 全部采用 AOB 特征码动态定位 + 14 字节安全跳板 Hook + 纯内存 `C4` / `SkillText` / `F0` 动作表热补丁，绝不向存档写入自定义 ID；游戏主窗口关闭时通过 `WM_DESTROY` 守卫自动还原原始参数表指针。
- 5 个独立新武技内置中文名称与招式描述本地化注入及内存自动解锁。

### 🎛️ 可视化配置器与一键安装器 / GUI Configurator & Auto-Detect Installer
- 新增零依赖 Windows 图形界面 **`Mod管理器与配置工具.bat`**（PowerShell + WPF），开箱即用，支持 8 大武技全参数可视化调节与三套一键预设方案（作者推荐 / 原版平衡向 / 仅开 5 个独立新武技）。
- 新增 **`installer/find_nioh3.ps1`**，自动读取 Steam 注册表与 `libraryfolders.vdf` 全库定位《仁王 3》目录，未找到时弹出目录选择窗口。
- 升级安装/卸载脚本（打包为 `一键安装.bat` / `一键卸载还原.bat`）：自动保留玩家已修改的 INI 配置，自动将已有第三方 `dinput8.dll` 安全备份为 `dinput8.dll.thirdparty.bak` 并在卸载时无损还原。
- 附带 **`一键备份存档.bat`**（`tools/backup_saves.ps1`），支持带 SHA-256 校验的存档快照备份与安全还原。

### 🤖 自动化构建与工程质量 / CI, Testing & Documentation
- 升级 `plugin/build_plugin.bat` 自动检测 MSVC / VS2022 x64 工具链（无硬编码本机路径），完善离线 C++ 单元测试 `dist\test_plugin_core.exe`。
- 新增 `package_release.bat` 一键打包玩家发行版 ZIP 与 `SHA256SUMS.txt`。
- 配置 GitHub Actions 工作流（`.github/workflows/build-and-release.yml`），实现自动编译、单元测试与标签触发 Release 发布。
- 升级 `plugin/KatanaCustomSkills.ini` 为中英双语详注配置，新增完整 `README.md` 与随包分发的 `使用说明.txt`。
- 将早期 Phase 1 Cheat Engine 原型归档至 `legacy_ce/` 仅供历史参考。
