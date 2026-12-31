# 《仁王 3》太刀自定义武技扩展包 | Nioh 3 Katana Custom Skills Mod

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Platform: Windows x64](https://img.shields.io/badge/Platform-Windows%20x64-0078D6.svg)](#30-秒保姆级安装与配置教程)
[![Game: Nioh 3](https://img.shields.io/badge/Game-Nioh%203%20%E4%BB%81%E7%8E%8B3-b31b1b.svg)](#8-大太刀武技一览表--详细出招说明)
[![Zero CE](https://img.shields.io/badge/Zero%20CE-Native%20C%2B%2B%20Plugin-2ea44f.svg)](#核心特性亮点)
[![Releases](https://img.shields.io/github/v/release/heshaoxuan/Niho3Mode_KantanaSkills?label=GitHub%20Release&color=brightgreen)](https://github.com/heshaoxuan/Niho3Mode_KantanaSkills/releases)
[![Gitee Mirror](https://img.shields.io/badge/Gitee-%E5%9B%BD%E5%86%85%E9%95%9C%E5%83%8F%E4%B8%8B%E8%BD%BD-C71D23.svg)](https://gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills/releases)

> **无需 Cheat Engine、无需手动扫内存、无需安装额外运行库！** 为《仁王 3》太刀一口气带来 **8 大原创/移植/强化武技**，自带零依赖中文图形化配置器与一键安装/卸载工具，解压即玩，不污染存档。
>
> **English Summary:** A native C++ x64 plugin for **Nioh 3** adding **8 Katana custom active skills & combat enhancements** (including 5 standalone new skills such as Dragon Flash, Ashina Ichimonji, Katana Godai Rinten, Kunimatsu's Purple Thunder Soumaki, and Sawagiri Dash). Zero Cheat Engine, zero VC++ Redist required (static CRT), pure in-memory hot-patching (save-safe), and ships with a zero-dependency GUI installer & configurator. **Offline single-player only.**

> [!IMPORTANT]
> ### 📦 玩家直接下载（无需编译 / 无需 Cheat Engine）
> - 🌐 **GitHub Releases**：👉 **[前往 GitHub Releases 下载最新玩家安装包 (`Nioh3_Katana_Skills_v*.zip`)](https://github.com/heshaoxuan/Niho3Mode_KantanaSkills/releases)**
> - 🇨🇳 **国内高速镜像（Gitee Releases）**：👉 **[前往 Gitee 发行版下载同版本玩家安装包](https://gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills/releases)**（镜像仓库：[gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills](https://gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills)）
>
> - **只需下载压缩包 `Nioh3_Katana_Skills_v*.zip`**，不要下载 `Source code` 源码包！
> - ⚠️ **安全声明：本 Mod 仅限离线单机游玩与修炼场体验，请勿在联机/希人模式下使用！**

---

## ⚠️ 使用前必看注意事项（安全与避坑清单）

> [!CAUTION]
> 首次安装前请花 **30 秒** 看完以下 6 条清单，可避开 **99%** 的新手踩坑问题！

1. **🛡️ 必须先关闭游戏并备份存档（附带一键还原命令）**
   - 虽然本插件所有修改均为**纯内存热补丁**、绝不会向存档写入自定义技能 ID，但首次安装前仍**务必先关闭《仁王 3》**，点击图形界面中的 **「🛡️ 备份存档」**（或双击 `一键备份存档.bat`）。
   - 存档快照会保存在 `backups\saves\` 目录并附带 **SHA-256 完整性校验清单**。
   - **如何回滚还原存档**：先**关闭《仁王 3》**，在解压目录（或仓库根目录）打开终端运行以下命令即可恢复最新一份备份（脚本在覆盖前会自动额外创建一份 `pre-restore` 保险快照，并逐文件校验 SHA-256）：
     ```powershell
     powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\backup_saves.ps1 -Action Restore -Latest
     ```

2. **🌐 Steam 需要开离线模式吗？游戏内怎么切换离线？**
   - **游戏内（必须）**：请在《仁王 3》游戏内「系统设置」中切换为 **离线模式（Offline Mode）**；**严禁**在常世同行、鸟居门、召唤希人或任何在线多人联机模式下使用本 Mod！
   - **Steam 客户端（非强制，推荐双重保险）**：**不需要**强制将 Steam 设为离线模式——只要游戏内保持离线且不联机，单机游玩和 Steam 成就均可正常触发；但如果你想防止误触联机或防止 Steam 后台自动更新游戏导致插件失效，**推荐**同时将 Steam 切为离线模式（或在 Steam 右键《仁王 3》→ 属性 → 更新，改为「仅在启动游戏时更新」）。
   - **想恢复联机时**：先完全退出《仁王 3》 → 点击 **「🗑️ 一键卸载还原」**（确认游戏根目录的 `dinput8.dll` 与 `plugins\KatanaCustomSkills.dll` 已清除） → 再切回在线模式联机。

3. **📦 必须先完整解压压缩包再运行**
   - 下载 `Nioh3_Katana_Skills_v*.zip` 后，请务必右键 **「全部解压」** 到普通文件夹，**切勿**在 WinRAR / 7-Zip / Windows 压缩包预览窗口里直接双击 `.bat` 文件！否则脚本无法定位同级的 `installer\` 与 `mod_files\` 目录。

4. **🔄 安装、卸载或修改配置后需重启游戏**
   - 请尽量在**关闭《仁王 3》**的状态下执行一键安装或一键卸载。
   - 在配置工具中点击「💾 保存配置」（或手动编辑游戏目录的 `plugins\KatanaCustomSkills.ini`）后，如果《仁王 3》正在运行，请**重启游戏**使新配置生效。

5. **🔓 DLC 与武技解锁前提说明**
   - **5 个独立新武技**（龙闪、苇名流 - 一字斩、五大轮转、紫雷总卷、瞬步·泽雾）以及 **「四方斩·三段直放」** 均会在**内存中自动解锁**，进入游戏「自定义武技」对应段位槽位直接装备即可。
   - **「天风·极速改」**属于原版技能强化，需要你拥有并已在游戏内居合槽位装备 **DLC 2 武技「天风」**。
   - **「巨型突刺」**无需事先解锁「夜叉一文字」，默认在轻装「燕返·贰」后空翻期间按重攻击触发。

6. **🛡️ 杀毒软件 / Windows Defender 拦截排查**
   - 若进游戏后 Mod 完全没有生效，且游戏目录里没有生成 `plugins\dinput8_loader.log`，说明 `dinput8.dll` 已被 Windows Defender 或第三方安全软件误拦截/隔离。
   - 请在「Windows 安全中心 → 病毒和威胁防护 → 管理设置 → 排除项」中，将 **Mod 解压目录** 与 **《仁王 3》游戏根目录** 同时加入排除项，再重新点击 **「⚡ 一键安装 / 更新」**（开源透明度与 `SHA256SUMS.txt` 校验详见下方「常见问题 FAQ & 避坑指南」第 2 条）。

---

## 🎬 实战演示视频 / Video Showcase

> 💡 下方 **[8 大太刀武技详细出招说明](#8-大太刀武技一览表--详细出招说明)** 各小节已内置全部 **8 个武技的实战动图（GIF）演示**，欢迎观看完整高清实机与安装讲解视频：
>
> - 📺 **Bilibili 完整 8 武技实战演示**：👉 **[《仁王 3》太刀 8 大自定义武技实战演示与安装指南 (BV1thS3zsE1w)](https://www.bilibili.com/video/BV1thS3zsE1w/)**
> - YouTube Showcase：`（Coming Soon）`

---

## ✨ 核心特性亮点

- **🚀 告别 Cheat Engine**：纯原生 C++ x64 插件，通过 `dinput8.dll` 代理在游戏启动时自动生效，无需开修改器、无需切屏激活脚本。
- **📦 零运行库依赖**：全静态 CRT（`/MT`）编译，无需额外交代安装 VC++ Redistributable、Python 或 .NET，双击即可运行。
- **🛡️ 纯内存热补丁，绝不污染存档**：所有新增武技条目与自动解锁均只发生在游戏运行内存中，**绝不向存档写入自定义 ID**，游戏关闭时自动还原参数表；卸载后 100% 回归纯净原版，并附带带 SHA-256 完整性校验的**一键存档备份与还原工具**。
- **🔓 5 大独立新武技自动解锁 + 中文 UI**：龙闪、苇名流 - 一字斩、五大轮转、紫雷总卷、瞬步·泽雾均为独立新增武技，**不覆盖任何原版武技**，自动在内存中解锁并注入游戏内「自定义武技」中文名称与描述，完整兼容残心、流转与琢技红字加成。
- **🎛️ 零依赖可视化 Mod 管理器**：双击 `Mod管理器与配置工具.bat` 即可启动原生 Windows 图形配置器——自动检测 Steam 全部游戏库定位《仁王 3》，内置「作者推荐」「原版平衡向」「仅开 5 个独立新武技」三套一键预设，支持对 8 大武技的每一项参数进行可视化微调。
- **🧩 安全共存设计**：安装脚本自动识别游戏目录中是否已有第三方 `dinput8.dll`，如有则自动备份为 `dinput8.dll.thirdparty.bak` 绝不误删覆盖，卸载时自动无损还原。

---

## ⚔️ 8 大太刀武技一览表 & 详细出招说明

**先看槽位，再看按键。** 在《仁王 3》「自定义武技」中选择武士风格的太刀和当前段位，装备武技后，**按该槽位旁显示的实际按键出招**。所有武技均可在「Mod管理器与配置工具」或 `plugins\KatanaCustomSkills.ini` 中单独开关与调参。

- **手柄方案 A（Control Type A）**：查看「组合操作武技 1 / 2」或「长按重攻击」旁的按键提示，别直接套用经典方案。
- **经典手柄（Classic Type B/E）**：以 Xbox 手柄为例，组合操作武技 1（`0x28`）用 `LB+X`，组合操作武技 2（`0x31`）用 `LB+Y`，长按重攻击（`0x03`）为长按 `Y`。龙闪（`0x23`）要先速攻击，再接组合操作武技 1。
- **键鼠（KBM）**：按「自定义武技」中对应槽位旁显示的键或组合键。默认键鼠下，按住鼠标右键可能只会使出普通重攻击。

| # | 武技名称 | INI 配置段 | 类型 | 默认装备位置 / 触发方式 | 核心效果一句话速览 |
| :-: | :--- | :--- | :--- | :--- | :--- |
| 1 | **四方斩·三段直放** | `[Shihogiri]` | 原版直放解锁 | 上/中/下段 组合操作武技 1（可选长按重攻击） | 无需先放圆月剑即可打出四连斩，修复琢技红字加成 |
| 2 | **巨型突刺** | `[GiantThrust]` | 派生连招强化 | 轻装「燕返·贰」后空翻期间按重攻击 | 后空翻取消无缝衔接零蓄力瞬发「夜叉一文字·连」超远突刺 |
| 3 | **天风·极速改** | `[TenpuFast]` | 原版武技强化 | 居合槽位装备「天风」后收刀/残心瞬发 | 起手极速化、残心快收零硬直瞬发，360° 剑气波与特效扩至 15 米 |
| 4 | **龙闪** | `[DragonFlash]` | 独立新武技 (`0xD701`) | 上/中/下段 **速攻击 → 组合操作武技 1** | 极速突进破突，命中瞬移绕背打出超大范围五连斩 + 漫天剑气风暴 |
| 5 | **苇名流 - 一字斩** | `[AshinaIchimonji]` | 独立新武技 (`0xD703`) | 上段 **长按重攻击**（可开中/下段） | 独立上挑+重劈二连强斩，血/精动作值对标满蓄无想剑，不占暗影朗月 |
| 6 | **五大轮转** | `[GodaiRinten]` | 独立跨武器 (`0xD702`) | 上/中/下段 组合操作武技 1（可改为组合操作武技 2 或长按重攻击） | 双刀绝技跨武器移植太刀，左手刀判定重映射至太刀并大幅优化起手 |
| 7 | **紫雷总卷** | `[PurpleThunder]` | 独立 Boss 技 (`0xD704`) | 上/中/下段 组合操作武技 2 | 实时加载德川国松原版动作与特效，三连挥砍唤起裂纹后引动紫雷轰击 |
| 8 | **瞬步·泽雾** | `[SawagiriDash]` | 独立新武技 (`0xD705`) | 上/中/下段 组合操作武技 2 | 直接前冲拔刀：空挥取消收刀跑图、中人形触发原版定身、中霸体接 6.5m 空间二连斩 |

---

### 1. 四方斩·三段直放 (`[Shihogiri]`)

![四方斩·三段直放演示](docs/media/shihogiri.gif)

- **装备与出招**：进入游戏内「自定义武技」→ 太刀 上/中/下段 **组合操作武技 1**（默认槽位 `0x28`）选择**「四方斩」**。
- **机制亮点**：无需先释放圆月剑，直接按槽位提示即可施展原版圆月剑派生的四连斩（`0x6339`）。内置 `FixTakumiDamage=1` 自动修正动作归属键为 `0x4743`，让**琢技红字伤害**与「武技伤害」词条完整生效，保留原版残心与流转手感。
- **常用可调项**：可在 INI/GUI 中改为长按重攻击（`0x03`），也可单独开关各段位。

### 2. 巨型突刺 (`[GiantThrust]`)

![巨型突刺演示](docs/media/giant_thrust.gif)

- **触发方式**：轻装触发**「燕返·贰」**（`0x630F`），在后空翻过程中按下**重攻击**即可取消后空翻并衔接超远距离突刺。
- **机制亮点**：默认派生零蓄力瞬发的**「夜叉一文字·连」**（`0x6404`，自动从第 74 帧切入，免蓄力直刺）；无需事先解锁夜叉一文字即可体验。
- **常用可调项**：支持开启「燕返 壹」（`EnableOnTsubame1=1`）触发；支持切换为原版夜叉一文字瞬发（`0x632E`）、满蓄（`0x632F`）或可蓄力起手（`0x632D`）；将 `StartFrame` 设为 `18` 可保留完整蓄力阶段。

### 3. 天风·极速改 (`[TenpuFast]`)

![天风·极速改演示](docs/media/tenpu_fast.gif)

- **触发方式**：在居合槽位装备 DLC 2 武技**「天风」**（`0x6402`），正常收刀居合或在**残心快速收刀**瞬间即可触发。
- **机制亮点**：
  - 前摇大幅加速（`StartupSpeedPct=260`，进入起始帧跳至 `20`，约 0.3 秒即可出刀）；
  - `InstantKiPulseCast=1` 打破残心快收的 18 帧硬直限制，实现连段中无缝秒出天风；
  - 终段 360° 剑气波判定半径由原版 6 米扩大至 **15 米**，且 `SyncVisualVfxScale=1` 实时同步缩放剑气视觉特效，打击感与判定范围完全一致。

### 4. 龙闪 (`[DragonFlash]`)

![龙闪演示](docs/media/dragon_flash.gif)

- **装备与出招**：在「自定义武技」→ 太刀 上/中/下段 **「速攻击 → 组合操作武技 1」**（槽位 `0x23`）装备**「龙闪」**（内存中自动解锁，原版「斩钉截铁·重击」`0xCCF6` 100% 保留）。
- **机制亮点**：
  - 起手极速向前突进破突（`0x6392`），命中敌人瞬间**瞬移至敌人背后并强制面向敌背**，随后展开超大范围（默认 5 米）强化五连斩（`0x6316`）并叠加每波 4 道立体分层剑气风暴特效！
  - 内置**多射线地形/墙体/悬崖/天花板安全检测**，避免绕背时卡进墙体或掉下悬崖；若突进未命中则直接在原地释放五连斩。
- **常用可调项**：突进速度、绕背距离（`BehindDistanceMeters`）、五连斩半径（`SlashRadiusMeters`）、额外剑气特效密度（`ExtraSlashVfxPerWave`）。

### 5. 苇名流 - 一字斩 (`[AshinaIchimonji]`)

![苇名流 - 一字斩演示](docs/media/ashina_ichimonji.gif)

- **装备与出招**：在「自定义武技」→ 太刀 **上段 长按重攻击**（槽位 `0x03`）装备**「苇名流 - 一字斩」**（内存中自动解锁，原版「暗影朗月」`0x6CB8` 与中段暗影剑派生连招 100% 保留不受影响）。
- **机制亮点**：独立施展上挑接重劈的凌厉二连斩（`0x6407`），默认两段动作值合计 **234 血伤 / 108 削精**（对标满蓄无想剑），完整吃满琢技加成，爆发极高。
- **常用可调项**：可自由开启中/下段装配，或微调两段攻击的血量与精力动作值（`Hit1HpMv` / `Hit1KiMv` / `Hit2HpMv` / `Hit2KiMv`）。

### 6. 五大轮转 (`[GodaiRinten]`)

![五大轮转演示](docs/media/godai_rinten.gif)

- **装备与出招**：在「自定义武技」→ 太刀 上/中/下段 **组合操作武技 1**（默认槽位 `0x28`，支持改绑组合操作武技 2 或长按重攻击）装备**「五大轮转」**（内存中自动解锁）。
- **机制亮点**：真正的跨武器移植！插件按需加载双刀的 G1A 骨骼动画与 TMG_PACK 时间轴，并将原本属于左手刀的攻击判定与打击点全部重映射至太刀刀身。同时跳过冗长前摇（`EntryStartFrame=14`）并提速起手（`StartupSpeedPct=240`，从原版 ~0.86s 优化至 ~0.27s），单持太刀流畅挥出五行连斩。

### 7. 紫雷总卷 (`[PurpleThunder]`)

![紫雷总卷演示](docs/media/purple_thunder.gif)

- **装备与出招**：在「自定义武技」→ 太刀 上/中/下段 **组合操作武技 2**（槽位 `0x31`）装备**「紫雷总卷」**（内存中自动解锁，原版「总卷」`0xAC06` 100% 保留）。
- **机制亮点**：
  - 实时通过游戏底层 `GlobalResMgr` 按需动态加载 **Boss 德川国松** 的原版动作、时间轴与紫雷特效资源（**修炼场与所有主线/支线关卡均可使用**！）；
  - 以原版 Boss 姿态向四周挥出三连斩并在地面唤起紫雷裂纹，随后怒吼引动大范围紫色落雷风暴轰击周围敌人（默认 5.6 米半径），全程自带雷属性积蓄，并已重新调校玩家专用加速曲线、残心窗口与琢技红字加成。
- **常用可调项**：前摇与引雷加速倍率（`SpinSpeedPct` / `LightningWindupSpeedPct`）、外圈落雷范围（`LightningRadiusMeters`）及伤害动作值（`BoltHpMv` / `BoltKiMv`）。

### 8. 瞬步·泽雾 (`[SawagiriDash]`)

![瞬步·泽雾演示](docs/media/sawagiri_dash.gif)

- **装备与出招**：在「自定义武技」→ 太刀 上/中/下段 **组合操作武技 2**（槽位 `0x31`）装备**「瞬步·泽雾」**（内存中自动解锁，原版「秘剑·泽雾」`0xF2F5` 100% 保留）。
- **机制亮点**：无需等待敌人攻击防反，直接施展「秘剑·泽雾」朝前疾步穿身拔刀，并针对不同战况自动触发三种分支效果：
  1. **空挥赶路**：未命中敌人时于第 34 帧自动跳过收刀直接恢复站姿，堪称极速跑图与拉扯神技；
  2. **命中人形 / 可控持械妖怪**：无缝转入原版泽雾处决控制（敌方进入 `0x16BD` 定身状态 + 原版居合二连斩 + 收刀）；
  3. **命中大型妖怪 / 霸体 Boss**：不强行触发异常定身，先造成前冲穿身斩击，随后顺畅衔接大范围（默认 6.5 米）延迟空间二连斩并帅气收刀！
- **常用可调项**：疾步冲刺速度（`DashSpeedPct`）、穿身判定半径（`HitRadiusCm`）、延迟空间斩半径（`FinishRadiusCm`）与各段血/精动作值。

---

## 🚀 30 秒保姆级安装与配置教程

### 方式一：新手傻瓜式图形界面（强烈推荐 ⭐）

1. 前往 **[GitHub Releases](https://github.com/heshaoxuan/Niho3Mode_KantanaSkills/releases)** 或国内镜像 **[Gitee 发行版](https://gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills/releases)** 下载最新版 **`Nioh3_Katana_Skills_v*.zip`**。
2. 将压缩包**完整解压**到任意文件夹（⚠️ 请勿在压缩软件预览窗口内直接双击运行）。
3. 双击 **`Mod管理器与配置工具.bat`** 打开可视化管理界面。
4. 工具会自动扫描 Steam 全部库目录并定位你的《仁王 3》路径（如果放在自定义目录未自动识别，点 **「浏览目录」** 选中 `Nioh3.exe` 所在文件夹即可）。
5. 点击顶部 **「🛡️ 备份存档」** 为你的存档先留一份安全快照（默认保存在 `backups\saves\`）。
6. 点击 **「⚡ 一键安装 / 更新」** 部署 Mod 文件。
7. 在 8 个武技选项卡中勾选/微调喜欢的招式参数（也可直接点击顶部的 **「作者推荐」「原版平衡向」「仅开 5 个独立新武技」** 一键预设），点击底部 **「💾 保存配置」**。
8. 启动《仁王 3》进入**「自定义武技」**界面装备对应武技，前往修炼场即可畅玩！

> 💡 偏好纯命令行脚本的玩家，也可在解压后依次双击 **`一键备份存档.bat`** → **`一键安装.bat`**。

### 方式二：老玩家手动拖放安装

1. 解压玩家安装包后，打开其中的 **`mod_files\`** 文件夹。
2. 将里面的 **`dinput8.dll`** 和整个 **`plugins\`** 文件夹，直接复制粘贴到《仁王 3》游戏根目录（即 `Nioh3.exe` 所在目录）：
   ```text
   <你的 Nioh3 游戏目录>\
   ├── Nioh3.exe
   ├── dinput8.dll                      <-- 从 mod_files\ 复制
   └── plugins\                         <-- 从 mod_files\ 复制
       ├── KatanaCustomSkills.dll
       └── KatanaCustomSkills.ini
   ```
3. 如需调整武技开关或数值，用记事本打开游戏目录下的 `plugins\KatanaCustomSkills.ini`，按双语注释修改并保存，**重启游戏**即刻生效。

### 🧹 一键卸载还原纯净原版

- **方法 A（图形界面）**：打开 `Mod管理器与配置工具.bat` → 点击顶部 **「🗑️ 一键卸载还原」**。
- **方法 B（脚本一键卸载）**：直接双击解压目录中的 **`一键卸载还原.bat`**（仓库源码对应 `uninstall_mod.bat`）。
- **方法 C（手动清理）**：删除游戏根目录的 `dinput8.dll`（若存在 `dinput8.dll.thirdparty.bak` 则重命名回 `dinput8.dll`），并删除 `plugins\KatanaCustomSkills.dll`、`KatanaCustomSkills.ini`、`KatanaCustomSkills.log` 和 `dinput8_loader.log`。

---

## ❓ 常见问题 FAQ & 避坑指南

### ⚠️ 1. 可以联机使用吗？会封号或损坏存档吗？
- **严禁联机使用！** 本 Mod 专为**离线单机游玩与修炼场体验**设计，请绝对不要在常世同行、召唤希人或任何在线多人模式下启用。需要联机时请先点击「一键卸载还原」。
- **不会污染存档**：所有新增武技条目和自动解锁逻辑全部运行在内存中，不会向存档文件写入任何自定义技能 ID。即便如此，依然强烈建议首次安装前点击一次「备份存档」。

### 🛡️ 2. Windows Defender / 杀毒软件报毒怎么办？
- **为什么会误报？**
  本 Mod 使用单机游戏社区最通用的 `dinput8.dll` 代理机制（与 ReFramework、Special K、Elden Mod Loader 等知名工具原理相同），在游戏启动时加载 `plugins\KatanaCustomSkills.dll` 并对游戏进程内存中的动作表进行热修补。由于开源个人项目没有花费高昂费用购买商业 EV 代码签名，Windows Defender 及部分国产安全软件可能会基于启发式规则将其误报为可疑 DLL。
- **100% 开源透明可验证**：
  本仓库公开全部 C++ 与脚本源码；官方发布的每一个 Release 安装包均由 **GitHub Actions 官方云端服务器**直接从本仓库源码自动编译生成，并附带 **`SHA256SUMS.txt`** 校验文件。你也可以在本地使用 Visual Studio 亲自编译核对。
- **解决方法**：
  1. 打开 **Windows 安全中心 → 病毒和威胁防护 → 管理设置 → 排除项 → 添加或删除排除项**；
  2. 将 Mod 解压文件夹与《仁王 3》游戏根目录添加为排除文件夹；
  3. 如果文件已被误隔离，请在「保护历史记录」中还原 `dinput8.dll` / `KatanaCustomSkills.dll`，或重新点击「一键安装」。

### 🔍 3. 如何确认 Mod 是否正常生效？失效了怎么排查？
启动《仁王 3》并进入游戏后，请检查游戏目录 `plugins\` 文件夹中是否生成了以下两份日志文件：
1. **`plugins\dinput8_loader.log`**：正常应包含 `Loading KatanaCustomSkills.dll` 与 `Initialized`。如果连这个文件都没有生成，说明 `dinput8.dll` 未放对目录或已被杀毒软件拦截删除。
2. **`plugins\KatanaCustomSkills.log`**：正常应包含 `Resolved all five signatures`、`Patched C4/SkillText tables` 以及进入地图/修炼场后各个武技的 `Patched ...` 记录。

> 如遇到异常需要反馈，请在 [GitHub Issues](https://github.com/heshaoxuan/Niho3Mode_KantanaSkills/issues) 提交 Bug 报告时，**务必附上 `plugins\dinput8_loader.log`、`plugins\KatanaCustomSkills.log` 以及你的 `plugins\KatanaCustomSkills.ini`**，以便第一时间帮你定位！

### 🎮 4. 为什么替换完技能不生效，或按下后只出普通重攻击？

1. **更新到 `v1.1.1` 并重启游戏。** 该版适配《仁王 3》Ver. 3.01.01，修复副武器槽（槽位 2）、全屏切换（`Alt+Enter`）以及堆内存非连续分布时「紫雷总卷（`LB+Y`）」/跨包动作表随机失效的问题，并加固游戏退出时的资源包释放与防残留机制。「五大轮转」会自动加载双刀资源，「紫雷总卷」会在切换地图后重新获取德川国松的资源。
2. **核对段位和装备重量。**「苇名流·一字斩」默认在**上段**的「长按重攻击」槽位。「巨型突刺」默认需要**轻装**，在「燕返·贰」后空翻期间按重攻击。
3. **核对风格和按键。** 切到**武士风格的太刀**，忍刀无法触发这些太刀武技。在「自定义武技」确认当前段位装备的是「组合操作武技 1」还是「组合操作武技 2」，按对应槽位旁显示的键或组合键。只按重攻击键不会触发这两个槽位。
4. **查看诊断日志。** 进入地图并尝试出招后，打开游戏目录下的 `plugins\KatanaCustomSkills.log`，查找对应武技的补丁状态和资源加载记录。

### 🧩 5. 如何与其他基于 `dinput8.dll` 的 Mod 共存？
- **安全自动备份**：我们的安装脚本在部署前会检测目标目录的 `dinput8.dll` 是否包含内置标记 `NIOH3_KATANA_DINPUT8_PROXY_V1`。如果检测到你已安装其他 Mod 的 `dinput8.dll`，脚本会先将其安全备份为 `dinput8.dll.thirdparty.bak`（卸载时自动无损还原）。
- **多插件加载支持**：我们的 `dinput8.dll` 加载器会自动扫描并加载游戏目录 `plugins\` 下的**所有 `*.dll` 插件**（同时兼容导出 `nioh3_plugin_initialize` 的插件与普通 `DllMain` 插件）。如果你原本使用的第三方 `dinput8.dll`（例如通用 Mod Loader）同样支持自动加载 `plugins\*.dll`，也可以保留原有 `dinput8.dll`，仅将 `KatanaCustomSkills.dll` 与 `KatanaCustomSkills.ini` 放入对应插件文件夹即可共存。

### 🔄 6. 《仁王 3》游戏版本更新后失效怎么办？
- 本插件全部采用 **AOB 特征码动态定位**而非硬编码固定偏移地址，大多数小版本热修后无需更新即可继续使用。
- 如果游戏发布大型更新或 DLC 导致底层函数指令变化、部分特征码无法匹配，插件会在日志中记录警告并安全跳过失效模块，避免强行写入导致闪退或损档。届时请前往 **[GitHub Releases](https://github.com/heshaoxuan/Niho3Mode_KantanaSkills/releases)** 或 **[Gitee 发行版](https://gitee.com/Roland_Xuan/Niho3Mode_KantanaSkills/releases)** 检查适配新版，或附带 `KatanaCustomSkills.log` 提交 Issue。

---

## 🛠️ 开发者编译与项目目录结构

### 本地编译要求
- Windows 10 / 11 (x64)
- Visual Studio 2022（勾选「使用 C++ 的桌面开发」工作负载）或 MSVC Build Tools x64

### 构建、测试与打包命令

```powershell
# 1. 一键编译 dinput8.dll、KatanaCustomSkills.dll 与离线测试（自动检测 VS2022 / MSVC 环境）
cmd /c plugin\build_plugin.bat

# 2. 运行离线 C++ 核心单元测试（覆盖 INI 解析、AOB 扫描、表补丁及 14 字节跳板 Hook 实测）
dist\test_plugin_core.exe

# 3. 打包标准玩家 Release ZIP 与 SHA256SUMS.txt（输出至 release_out\）
cmd /c package_release.bat v1.1.1
```

> 每次推送 `v*` 标签时，`.github/workflows/build-and-release.yml` 会自动在 GitHub Actions `windows-latest` 环境中执行完整编译、单元测试、打包及 SHA-256 生成并发布 Release。

### 项目目录结构

| 路径 | 说明 |
| :--- | :--- |
| `plugin/loader/` | 轻量 `dinput8.dll` 代理插件加载器（转发全部 6 个系统导出，扫描加载 `plugins\*.dll`） |
| `plugin/katana_mod/` | 原生太刀武技插件核心源码（`katana_core.h` / `katana_mod.cpp`，AOB 扫描、安全 Hook、动作/参数表热补丁） |
| `plugin/KatanaCustomSkills.ini` | 默认双语配置文件（所有默认值与 C++ `ModConfig` 严格一致） |
| `plugin/tests/test_plugin_core.cpp` | 离线 C++ 单元测试套件 |
| `plugin/build_plugin.bat` | 自动检测 MSVC 工具链的一键编译脚本（静态 CRT `/MT`） |
| `installer/find_nioh3.ps1` | Steam 注册表与 `libraryfolders.vdf` 游戏目录自动查找脚本 |
| `installer/KatanaConfigGUI.ps1` | 零依赖 Windows PowerShell + WPF 可视化 Mod 管理器与参数配置工具 |
| `Mod管理器与配置工具.bat` | 图形化配置工具双击启动入口 |
| `install_mod.bat` / `uninstall_mod.bat` | 自动寻路、安全备份/还原第三方 `dinput8.dll` 的安装与卸载脚本 |
| `backup_now.bat` / `tools/backup_saves.ps1` | 带 SHA-256 校验的《仁王 3》存档备份与还原工具 |
| `package_release.bat` | 玩家发行版 ZIP 与 `SHA256SUMS.txt` 打包脚本 |
| `docs/USAGE_RELEASE.txt` | 随玩家压缩包分发的纯文本 `使用说明.txt` 源文件 |
| `docs/media/` | 8 大太刀武技实战动图（GIF）演示素材 |
| `.github/workflows/build-and-release.yml` | GitHub Actions 自动编译、测试与 Release 发布流水线 |
| `legacy_ce/` | 早期 Phase 1 Cheat Engine 原型归档（**仅供历史研究参考，普通玩家无需使用**） |

---

## 📄 开源协议 / License

本项目采用 **[MIT License](LICENSE)** 开源发布。欢迎 Star、提交 Issue 反馈手感建议或提交 Pull Request！
