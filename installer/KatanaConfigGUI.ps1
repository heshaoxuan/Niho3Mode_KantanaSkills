#Requires -Version 5.1
<#
.SYNOPSIS
    Nioh 3 Katana Custom Skills — Zero-Dependency WPF Mod Manager & Skill Configurator.
.DESCRIPTION
    Manages Steam auto-detection, one-click install/uninstall, save backup, presets,
    and full visual configuration for all 8 Katana custom skills (77 INI settings).
    Supports -SelfTest (headless validation) and -ScreenshotPath <png> (automated UI capture).
#>
[CmdletBinding()]
param(
    [switch]$SelfTest,
    [string]$ScreenshotPath = '',
    [string]$GameDir = ''
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

if ([System.Threading.Thread]::CurrentThread.ApartmentState -ne [System.Threading.ApartmentState]::STA) {
    [Console]::Error.WriteLine('[FAIL] KatanaConfigGUI.ps1 requires -STA mode. Run with: powershell -STA -File installer\KatanaConfigGUI.ps1')
    exit 1
}

Add-Type -AssemblyName PresentationFramework
Add-Type -AssemblyName PresentationCore
Add-Type -AssemblyName WindowsBase
Add-Type -AssemblyName System.Windows.Forms

$Script:Inv = [System.Globalization.CultureInfo]::InvariantCulture
$Script:AppRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$Script:FinderScript = Join-Path $PSScriptRoot 'find_nioh3.ps1'
$Script:BackupScript = Join-Path $Script:AppRoot 'tools\backup_saves.ps1'
$Script:Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$Script:SyncingUi = $false
$Script:IsDirty = $false
$Script:ActiveTabIndex = 0
$Script:ControlMap = @{}       # "Section.Key" -> @{ Kind = ...; Control = ...; TextBox = ...; Field = ... }
$Script:SidebarButtons = @()   # List of @{ Border; Dot; Title; Sub; Section; Index }
$Script:TabPanels = @()        # List of ScrollViewer panels for each skill

# ==============================================================================
# Authoritative Skill Schema — 100% synced with plugin/katana_mod/katana_core.h
# ==============================================================================
$Script:SkillSchemas = @(
    [ordered]@{
        Section     = 'Shihogiri'
        Title       = '四方斩·三段直放'
        Badge       = '槽位优化'
        BadgeColor  = '#38BDF8'
        EquipSlot   = '自定义武技 → 太刀 → 组合操作武技 1 或长按重攻击'
        InputMethod = '默认使用组合操作武技 1 (经典 LB+X / 键鼠见游戏内提示)'
        Description = '无需圆月剑前置派生，直接释放原生「四方斩」四连斩（0x6339），支持上/中/下三段架势，并自动修复琢技红字与武技伤害词条加成。'
        Groups      = @(
            [ordered]@{
                Title  = '基础槽位与架势'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用四方斩·三段直放'; Hint='开启后四方斩可直接在太刀武技自定义槽位装备并释放'; Aliases=@('shihogirienabled'); IsMaster=$true }
                    @{ Key='CommandSlot'; Type='enumHex'; Width=2; Default=0x28; Label='指令槽位'; Hint='方案 A 和键鼠请按「自定义武技」中对应槽位旁显示的按键'; Aliases=@('shihogiricommandslot'); Options=@(
                        @{ Value=0x28; Label='0x28 — 组合操作武技 1 (经典 LB+X / 键鼠见游戏内提示)（默认）' }
                        @{ Value=0x03; Label='0x03 — 长按重攻击 (长按 Y)' }
                    ) }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true; Label='允许上段装备'; Hint='允许在上段架势装备此武技'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$true; Label='允许中段装备'; Hint='允许在中段架势装备此武技'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$true; Label='允许下段装备'; Hint='允许在下段架势装备此武技'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '进阶动作与伤害修正'
                Fields = @(
                    @{ Key='FixTakumiDamage'; Type='bool'; Default=$true; Label='修复琢技与武技增伤词条'; Hint='将 0x6339 动作归属修正为四方斩 (0x4743)，确保琢技红字与武技伤害%生效'; Aliases=@() }
                    @{ Key='TargetActionId';  Type='hex16'; Default=0x6339; Min=0; Max=65535; Label='目标动作 ID (十六进制)'; Hint='默认 0x6339（原生圆月剑→X 四连斩），不建议随意修改'; Aliases=@('targetaction','shihogiritargetaction') }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'GiantThrust'
        Title       = '巨型突刺'
        Badge       = '燕返派生'
        BadgeColor  = '#FB923C'
        EquipSlot   = '太刀「燕返·二」（轻装，默认）或「燕返·一」（需开启）'
        InputMethod = '燕返后空翻期间按重攻击，立即取消并突进刺击'
        Description = '在燕返后跳窗口中无缝派生「夜叉一文字·连」零蓄力高速突刺，极大提升中距离追击与收割节奏。'
        Groups      = @(
            [ordered]@{
                Title  = '触发条件与派生目标'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用巨型突刺'; Hint='开启燕返后跳接重攻击的突刺派生'; Aliases=@('giantthrustenabled'); IsMaster=$true }
                    @{ Key='EnableOnTsubame2'; Type='bool'; Default=$true; Label='燕返·二 (0x630F) 触发'; Hint='在「燕返·二」后跳期间允许按重攻击派生突刺'; Aliases=@() }
                    @{ Key='EnableOnTsubame1'; Type='bool'; Default=$false; Label='燕返·一 (0x630D) 触发'; Hint='同时允许在基础「燕返·一」后跳期间派生突刺'; Aliases=@() }
                    @{ Key='TargetActionId'; Type='enumHex'; Width=4; Default=0x6404; AllowCustomHex=$true; Label='派生突刺动作'; Hint='选择燕返后接续的突刺招式版本'; Aliases=@('action','giantthrustaction','targetaction'); Options=@(
                        @{ Value=0x6404; Label='0x6404 — 夜叉一文字·连 (默认推荐，零蓄力突进)' }
                        @{ Value=0x632E; Label='0x632E — 瞬发突刺' }
                        @{ Value=0x632F; Label='0x632F — 满蓄突刺' }
                        @{ Value=0x632D; Label='0x632D — 可蓄力起手' }
                    ) }
                    @{ Key='RequireYashaUnlocked'; Type='bool'; Default=$false; Label='要求已习得夜叉一文字'; Hint='关闭时无需解锁夜叉一文字即可直接派生'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '派生帧数与取消窗口'
                Fields = @(
                    @{ Key='StartFrame';       Type='int'; Default=0;  Min=0; Max=120; Step=1; Unit='帧'; Label='突刺切入起始帧'; Hint='0 = 自动（0x6404 用第 74 帧零蓄力瞬发，0x632E/F 用第 40 帧；填 18 可恢复蓄力）'; Aliases=@('entrystartframe') }
                    @{ Key='BufferStartFrame'; Type='int'; Default=10; Min=1; Max=120; Step=1; Unit='帧'; Label='预输入起始帧'; Hint='燕返开始后第几帧起接受重攻击预输入（范围 1 ~ 120）'; Aliases=@() }
                    @{ Key='CancelStartFrame'; Type='int'; Default=22; Min=2; Max=180; Step=1; Unit='帧'; Label='取消派生生效帧'; Hint='必须大于预输入起始帧（范围 Buffer+1 ~ 180）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'TenpuFast'
        Title       = '天风·极速改'
        Badge       = '极速剑气'
        BadgeColor  = '#2DD4BF'
        EquipSlot   = '武技自定义 → 太刀 → 居合/收刀槽位（需装备原版 DLC2「天风」）'
        InputMethod = '收刀长按重攻击 (RB+Y) 或 残心瞬间快收刀无缝直放'
        Description = '大幅压缩天风冗长前摇，允许在残心快收刀阶段零延迟瞬发，并将终结 360° 剑气判定范围与视觉特效等比放大。'
        Groups      = @(
            [ordered]@{
                Title  = '开关与手感优化'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用天风·极速改'; Hint='开启天风极速前摇、残心直放与剑气范围强化'; Aliases=@('tenpufastenabled'); IsMaster=$true }
                    @{ Key='InstantKiPulseCast'; Type='bool'; Default=$true; Label='残心快收刀瞬间直放'; Hint='免去 18 帧收刀硬直等待，残心收刀即刻出招'; Aliases=@() }
                    @{ Key='SyncVisualVfxScale'; Type='bool'; Default=$true; Label='视觉剑气特效同步缩放'; Hint='根据最终剑气半径等比例放大视觉剑气光效'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '剑气范围与速度参数'
                Fields = @(
                    @{ Key='FinalWaveRadiusMeters'; Type='float'; Default=15.0; Min=3.0; Max=24.0; Step=0.5; Unit='米'; Label='终结 360° 剑气最大半径'; Hint='原版为 6.0 米，默认 15.0 米（范围 3.0 ~ 24.0）'; Aliases=@() }
                    @{ Key='StartupSpeedPct';       Type='int';   Default=260;  Min=60;  Max=600;  Step=5;   Unit='%';  Label='前摇动画加速百分比'; Hint='覆盖第 0~67 帧，260% 约 0.3 秒出招（范围 60 ~ 600）'; Aliases=@() }
                    @{ Key='EntryStartFrame';       Type='int';   Default=20;   Min=0;   Max=45;   Step=1;   Unit='帧'; Label='收刀切入起始帧'; Hint='原版为第 8 帧，默认第 20 帧跳过冗余起手（范围 0 ~ 45）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'DragonFlash'
        Title       = '龙闪'
        Badge       = '独立新武技'
        BadgeColor  = '#F59E0B'
        EquipSlot   = '自定义武技 → 太刀 → 速攻击 -> 组合操作武技 1（槽位 0x23）'
        InputMethod = '速攻击后接组合操作武技 1 (经典 LB+X / 方案 A 和键鼠见游戏内提示)'
        Description = '独立新武技（0xD701）：极速向前突进破突，命中后瞬移至敌人背后并面向后背释放超大范围斩钉截铁五连斩；未命中则原地释放。原版斩钉截铁完全不受影响。'
        Groups      = @(
            [ordered]@{
                Title  = '开关、架势与自动解锁'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用独立武技「龙闪」'; Hint='在速攻击派生槽位注册独立新武技「龙闪」'; Aliases=@('dragonflashenabled'); IsMaster=$true }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true; Label='允许上段装备'; Hint='允许在上段架势装备「龙闪」'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$true; Label='允许中段装备'; Hint='允许在中段架势装备「龙闪」'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$true; Label='允许下段装备'; Hint='允许在下段架势装备「龙闪」'; Aliases=@() }
                    @{ Key='AutoUnlock';      Type='bool'; Default=$true; Label='内存中自动解锁'; Hint='无需刷技能书且绝不写入存档，进游戏即可直接装备'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '突进破突阶段参数'
                Fields = @(
                    @{ Key='DashStartFrame';  Type='int'; Default=24;  Min=0;  Max=38;  Step=1; Unit='帧'; Label='突进切入起始帧'; Hint='第 40 帧触发突刺判定，默认 24 约 0.15 秒起手（范围 0 ~ 38）'; Aliases=@() }
                    @{ Key='DashSpeedPct';    Type='int'; Default=180; Min=80; Max=400; Step=5; Unit='%';  Label='突进动画速度'; Hint='加快突进贴近速度（范围 80 ~ 400，默认 180）'; Aliases=@() }
                    @{ Key='DashHitRadiusCm'; Type='int'; Default=55;  Min=25; Max=150; Step=5; Unit='cm'; Label='突进命中判定半径'; Hint='提升命中确认稳定性，原版 30cm，默认 55cm（范围 25 ~ 150）'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '瞬移背击与五连斩参数'
                Fields = @(
                    @{ Key='TeleportOnHit';        Type='bool';  Default=$true; Label='命中后瞬移至敌人背后'; Hint='开启后突刺命中立刻绕背并面向敌人后背释放五连斩'; Aliases=@() }
                    @{ Key='BehindDistanceMeters'; Type='float'; Default=1.6;   Min=0.8; Max=3.5;  Step=0.1; Unit='米'; Label='绕背瞬移距离'; Hint='瞬移后距离敌人后背的距离（范围 0.8 ~ 3.5，默认 1.6）'; Aliases=@() }
                    @{ Key='SlashStartFrame';      Type='int';   Default=56;    Min=0;   Max=100;  Step=1;   Unit='帧'; Label='五连斩切入起始帧'; Hint='第 118~138 帧为五连斩判定段（范围 0 ~ 100，默认 56）'; Aliases=@() }
                    @{ Key='SlashRadiusMeters';    Type='float'; Default=5.0;   Min=2.0; Max=12.0; Step=0.5; Unit='米'; Label='五连斩判定半径'; Hint='原版斩钉截铁为 2.0 米，默认 5.0 米（范围 2.0 ~ 12.0）'; Aliases=@() }
                    @{ Key='SyncVfxScale';         Type='bool';  Default=$true; Label='剑气特效同步缩放'; Hint='按五连斩判定半径等比放大剑气特效（最高 3.0 倍）'; Aliases=@('syncvisualvfxscale') }
                    @{ Key='ExtraSlashVfxPerWave'; Type='int';   Default=4;     Min=0;   Max=8;    Step=1;   Unit='道'; Label='每波额外分层剑气数'; Hint='共 6 波剑气，额外铺满攻击范围的剑气刀光数（范围 0 ~ 8）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'AshinaIchimonji'
        Title       = '苇名流·一字斩'
        Badge       = '独立新武技'
        BadgeColor  = '#F59E0B'
        EquipSlot   = '自定义武技 → 太刀 → 上段（可选中/下段）→ 长按重攻击（槽位 0x03）'
        InputMethod = '默认在上段长按重攻击 (长按 Y)，方案 A 和键鼠以游戏内槽位提示为准'
        Description = '独立新武技（0xD703）：直放上挑接重劈二连斩（0x6407），伤害与琢技加成比肩满蓄无想剑；中段原版暗影剑→暗影朗月派生完全不受影响。'
        Groups      = @(
            [ordered]@{
                Title  = '开关、架势与自动解锁'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用独立武技「苇名流·一字斩」'; Hint='注册独立新武技「苇名流 - 一字斩」'; Aliases=@('ashinaichimonjienabled'); IsMaster=$true }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true;  Label='允许上段装备'; Hint='默认在上段「长按重攻击」槽位装备'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$false; Label='允许中段装备'; Hint='中段「长按重攻击」默认留给原版武技，需要时可勾选开启'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$false; Label='允许下段装备'; Hint='下段「长按重攻击」默认关闭，需要时可勾选开启'; Aliases=@() }
                    @{ Key='AutoUnlock';      Type='bool'; Default=$true;  Label='内存中自动解锁'; Hint='无需刷技能书且不污染存档，进入游戏立即可用'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '二连斩动作倍率 (Motion Value)'
                Fields = @(
                    @{ Key='Hit1HpMv'; Type='int'; Default=70;  Min=1; Max=500; Step=1; Unit='MV'; Label='第一斩（上挑）生命伤害倍率'; Hint='默认 70（与第二斩合计 234，对标满蓄无想剑；范围 1 ~ 500）'; Aliases=@() }
                    @{ Key='Hit1KiMv'; Type='int'; Default=32;  Min=0; Max=500; Step=1; Unit='MV'; Label='第一斩（上挑）精力伤害倍率'; Hint='默认 32（与第二斩合计 108；范围 0 ~ 500）'; Aliases=@() }
                    @{ Key='Hit2HpMv'; Type='int'; Default=164; Min=1; Max=500; Step=1; Unit='MV'; Label='第二斩（重劈）生命伤害倍率'; Hint='核心重劈输出段，默认 164（范围 1 ~ 500）'; Aliases=@() }
                    @{ Key='Hit2KiMv'; Type='int'; Default=76;  Min=0; Max=500; Step=1; Unit='MV'; Label='第二斩（重劈）精力伤害倍率'; Hint='高削精重劈段，默认 76（范围 0 ~ 500）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'GodaiRinten'
        Title       = '五大轮转'
        Badge       = '独立新武技'
        BadgeColor  = '#F59E0B'
        EquipSlot   = '自定义武技 → 太刀 → 组合操作武技 1 / 2 或长按重攻击'
        InputMethod = '默认使用组合操作武技 1 (经典 LB+X / 键鼠见游戏内提示)'
        Description = '独立新武技（0xD702）：从双刀完整移植至太刀，复用原版动作时间轴并将左手判定重映射到太刀，旋转连斩并触发五行属性攻势。'
        Groups      = @(
            [ordered]@{
                Title  = '开关、指令槽位与架势'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用独立武技「五大轮转」'; Hint='在太刀武技列表中注册跨武器移植的「五大轮转」'; Aliases=@('godairintenenabled'); IsMaster=$true }
                    @{ Key='CommandSlot'; Type='enumHex'; Width=2; Default=0x28; Label='指令槽位'; Hint='方案 A 和键鼠请按「自定义武技」中对应槽位旁显示的按键'; Aliases=@('godairintencommandslot'); Options=@(
                        @{ Value=0x28; Label='0x28 — 组合操作武技 1 (经典 LB+X / 键鼠见游戏内提示)（默认）' }
                        @{ Value=0x31; Label='0x31 — 组合操作武技 2 (经典 LB+Y / 键鼠见游戏内提示)' }
                        @{ Value=0x03; Label='0x03 — 长按重攻击 (长按 Y)' }
                    ) }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true; Label='允许上段装备'; Hint='允许在上段架势装备「五大轮转」'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$true; Label='允许中段装备'; Hint='允许在中段架势装备「五大轮转」'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$true; Label='允许下段装备'; Hint='允许在下段架势装备「五大轮转」'; Aliases=@() }
                    @{ Key='AutoUnlock';      Type='bool'; Default=$true; Label='内存中自动解锁'; Hint='无需刷取双刀/太刀技能解锁，且不修改存档'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '起手节奏调优'
                Fields = @(
                    @{ Key='EntryStartFrame'; Type='int'; Default=14;  Min=0;   Max=34;  Step=1; Unit='帧'; Label='起手切入起始帧'; Hint='首击在第 49 帧，默认 14 跳过冗长准备帧（范围 0 ~ 34）'; Aliases=@() }
                    @{ Key='StartupSpeedPct'; Type='int'; Default=240; Min=100; Max=400; Step=5; Unit='%';  Label='前摇动画加速百分比'; Hint='100% 为双刀原速 (~0.86s)，默认 240% 约 0.27 秒（范围 100 ~ 400）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'PurpleThunder'
        Title       = '紫雷总卷'
        Badge       = 'Boss 绝技'
        BadgeColor  = '#C084FC'
        EquipSlot   = '自定义武技 → 太刀 → 上/中/下段 组合操作武技 2（槽位 0x31）'
        InputMethod = '组合操作武技 2 (经典 LB+Y / 键鼠见游戏内提示)，方案 A 以槽位旁按键为准'
        Description = '独立新武技（0xD704）：实时动态加载德川国松 Boss 原版动作与特效，向四周三连挥砍唤起紫雷裂纹，怒吼召唤紫色落雷风暴轰击全场。不影响原版总卷。'
        Groups      = @(
            [ordered]@{
                Title  = '开关、架势与自动解锁'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用独立武技「紫雷总卷」'; Hint='在组合操作武技 2 槽位注册德川国松绝技「紫雷总卷」'; Aliases=@('purplethunderenabled'); IsMaster=$true }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true; Label='允许上段装备'; Hint='允许在上段架势装备「紫雷总卷」'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$true; Label='允许中段装备'; Hint='允许在中段架势装备「紫雷总卷」'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$true; Label='允许下段装备'; Hint='允许在下段架势装备「紫雷总卷」'; Aliases=@() }
                    @{ Key='AutoUnlock';      Type='bool'; Default=$true; Label='内存中自动解锁'; Hint='全关卡与道场通用，不修改存档'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '动作加速与落雷风暴参数'
                Fields = @(
                    @{ Key='SpinStartFrame';          Type='int';   Default=0;   Min=0;   Max=55;   Step=1;   Unit='帧'; Label='Boss 动画切入起始帧'; Hint='三连斩在 f=60/73/93，落雷在 f=211；0 为完整动作（范围 0 ~ 55）'; Aliases=@() }
                    @{ Key='SpinSpeedPct';            Type='int';   Default=320; Min=100; Max=500;  Step=10;  Unit='%';  Label='三连斩前摇加速百分比'; Hint='覆盖起手至第 58 帧，320% 约 0.30 秒出刀（范围 100 ~ 500）'; Aliases=@() }
                    @{ Key='LightningWindupSpeedPct'; Type='int';   Default=360; Min=100; Max=500;  Step=10;  Unit='%';  Label='落雷蓄势加速百分比'; Hint='覆盖第 98~205 帧，360% 约 0.50 秒引爆落雷（范围 100 ~ 500）'; Aliases=@() }
                    @{ Key='LightningRadiusMeters';   Type='float'; Default=5.6; Min=3.0; Max=12.0; Step=0.2; Unit='米'; Label='外圈紫雷风暴判定半径'; Hint='德川国松原版为 5.6 米（范围 3.0 ~ 12.0）'; Aliases=@() }
                    @{ Key='BoltHpMv';                Type='int';   Default=55;  Min=10;  Max=150;  Step=1;   Unit='MV'; Label='外圈落雷生命伤害倍率'; Hint='每道外圈落雷引爆的生命伤害倍率（范围 10 ~ 150，默认 55）'; Aliases=@() }
                    @{ Key='BoltKiMv';                Type='int';   Default=28;  Min=0;   Max=100;  Step=1;   Unit='MV'; Label='外圈落雷精力伤害倍率'; Hint='每道外圈落雷引爆的精力伤害倍率（范围 0 ~ 100，默认 28）'; Aliases=@() }
                )
            }
        )
    }

    [ordered]@{
        Section     = 'SawagiriDash'
        Title       = '瞬步·泽雾'
        Badge       = '独立新武技'
        BadgeColor  = '#F59E0B'
        EquipSlot   = '自定义武技 → 太刀 → 上/中/下段 组合操作武技 2（槽位 0x31）'
        InputMethod = '组合操作武技 2 (经典 LB+Y / 键鼠见游戏内提示)，方案 A 以槽位旁按键为准'
        Description = '独立新武技（0xD705）：直放秘剑·泽雾疾步突进段。空挥不收刀可高速赶路；命中人形触发原版泽雾控制，命中妖怪/霸体 Boss 触发大范围延迟空间二连斩。原版泽雾不受影响。'
        Groups      = @(
            [ordered]@{
                Title  = '开关、架势与自动解锁'
                Fields = @(
                    @{ Key='Enabled'; Type='bool'; Default=$true; Label='启用独立武技「瞬步·泽雾」'; Hint='在组合操作武技 2 槽位注册独立疾步突进武技「瞬步·泽雾」'; Aliases=@('sawagiridashenabled'); IsMaster=$true }
                    @{ Key='AllowHighStance'; Type='bool'; Default=$true; Label='允许上段装备'; Hint='允许在上段架势装备「瞬步·泽雾」'; Aliases=@() }
                    @{ Key='AllowMidStance';  Type='bool'; Default=$true; Label='允许中段装备'; Hint='允许在中段架势装备「瞬步·泽雾」'; Aliases=@() }
                    @{ Key='AllowLowStance';  Type='bool'; Default=$true; Label='允许下段装备'; Hint='允许在下段架势装备「瞬步·泽雾」'; Aliases=@() }
                    @{ Key='AutoUnlock';      Type='bool'; Default=$true; Label='内存中自动解锁'; Hint='无需刷技能书且不污染存档，进入游戏即可装备'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '疾步速度与判定范围'
                Fields = @(
                    @{ Key='DashSpeedPct';   Type='int'; Default=120; Min=80;  Max=300;  Step=5;  Unit='%';  Label='疾步位移速度百分比'; Hint='覆盖第 0~34 帧突进速度（范围 80 ~ 300，默认 120）'; Aliases=@() }
                    @{ Key='HitRadiusCm';    Type='int'; Default=95;  Min=50;  Max=200;  Step=5;  Unit='cm'; Label='疾步穿身命中胶囊半径'; Hint='影响穿身命中与人形控制抓取宽容度（范围 50 ~ 200，默认 95）'; Aliases=@() }
                    @{ Key='FinishRadiusCm'; Type='int'; Default=650; Min=250; Max=1200; Step=25; Unit='cm'; Label='非受控延迟空间斩半径'; Hint='命中妖怪/Boss 后的广域延迟二连斩半径（范围 250 ~ 1200，默认 650 = 6.5m）'; Aliases=@() }
                )
            }
            [ordered]@{
                Title  = '疾步斩与延迟二连斩倍率 (非受控目标)'
                Fields = @(
                    @{ Key='DashHpMv';    Type='int'; Default=24; Min=0; Max=150; Step=1; Unit='MV'; Label='初段疾步斩生命倍率'; Hint='穿身命中非受控目标时的初段伤害（范围 0 ~ 150，默认 24）'; Aliases=@() }
                    @{ Key='DashKiMv';    Type='int'; Default=14; Min=0; Max=100; Step=1; Unit='MV'; Label='初段疾步斩精力倍率'; Hint='穿身命中非受控目标时的初段削精（范围 0 ~ 100，默认 14）'; Aliases=@() }
                    @{ Key='Finish1HpMv'; Type='int'; Default=39; Min=1; Max=200; Step=1; Unit='MV'; Label='延迟空间斩第 1 段生命倍率'; Hint='原版泽雾默认 39（范围 1 ~ 200）'; Aliases=@() }
                    @{ Key='Finish1KiMv'; Type='int'; Default=24; Min=0; Max=150; Step=1; Unit='MV'; Label='延迟空间斩第 1 段精力倍率'; Hint='原版泽雾默认 24（范围 0 ~ 150）'; Aliases=@() }
                    @{ Key='Finish2HpMv'; Type='int'; Default=42; Min=1; Max=200; Step=1; Unit='MV'; Label='延迟空间斩第 2 段生命倍率'; Hint='原版泽雾默认 42（范围 1 ~ 200）'; Aliases=@() }
                    @{ Key='Finish2KiMv'; Type='int'; Default=30; Min=0; Max=150; Step=1; Unit='MV'; Label='延迟空间斩第 2 段精力倍率'; Hint='原版泽雾默认 30（范围 0 ~ 150）'; Aliases=@() }
                )
            }
        )
    }
)

# Build fast lookup maps for sections/keys/aliases
$Script:FieldIndex = @{}  # lower(section) -> @{ lower(keyOrAlias) -> fieldDescriptorWithSection }
$Script:AllFields  = New-Object 'System.Collections.Generic.List[hashtable]'
foreach ($skill in $Script:SkillSchemas) {
    $secLower = $skill.Section.ToLowerInvariant()
    $Script:FieldIndex[$secLower] = @{}
    foreach ($grp in $skill.Groups) {
        foreach ($f in $grp.Fields) {
            $desc = @{
                Section = $skill.Section
                Field   = $f
            }
            $Script:AllFields.Add($desc)
            $Script:FieldIndex[$secLower][$f.Key.ToLowerInvariant()] = $desc
            foreach ($al in $f.Aliases) {
                $Script:FieldIndex[$secLower][$al.ToLowerInvariant()] = $desc
            }
        }
    }
}

# ==============================================================================
# Config Model, Presets, INI Parser & Bilingual INI Serializer
# ==============================================================================
function New-DefaultConfig {
    $cfg = [ordered]@{}
    foreach ($skill in $Script:SkillSchemas) {
        $sec = [ordered]@{}
        foreach ($grp in $skill.Groups) {
            foreach ($f in $grp.Fields) {
                $sec[$f.Key] = $f.Default
            }
        }
        $cfg[$skill.Section] = $sec
    }
    return $cfg
}

function New-PresetConfig {
    param([ValidateSet('Default', 'Balanced', 'StandaloneOnly')][string]$Preset)
    $cfg = New-DefaultConfig
    if ($Preset -eq 'Balanced') {
        $cfg['TenpuFast']['FinalWaveRadiusMeters']   = 9.0
        $cfg['TenpuFast']['StartupSpeedPct']         = 180
        $cfg['DragonFlash']['SlashRadiusMeters']     = 3.5
        $cfg['DragonFlash']['ExtraSlashVfxPerWave']  = 2
        $cfg['AshinaIchimonji']['Hit1HpMv']          = 55
        $cfg['AshinaIchimonji']['Hit1KiMv']          = 26
        $cfg['AshinaIchimonji']['Hit2HpMv']          = 120
        $cfg['AshinaIchimonji']['Hit2KiMv']          = 56
        $cfg['PurpleThunder']['BoltHpMv']            = 45
        $cfg['SawagiriDash']['FinishRadiusCm']       = 450
    } elseif ($Preset -eq 'StandaloneOnly') {
        $cfg['Shihogiri']['Enabled']       = $false
        $cfg['GiantThrust']['Enabled']     = $false
        $cfg['TenpuFast']['Enabled']       = $false
        $cfg['DragonFlash']['Enabled']     = $true
        $cfg['AshinaIchimonji']['Enabled'] = $true
        $cfg['GodaiRinten']['Enabled']     = $true
        $cfg['PurpleThunder']['Enabled']   = $true
        $cfg['SawagiriDash']['Enabled']    = $true
    }
    return $cfg
}

function Try-ParseUIntToken {
    param([string]$Raw, [ref]$OutValue, [ref]$IsNegative)
    $IsNegative.Value = $false
    $OutValue.Value = [uint64]0
    if ([string]::IsNullOrWhiteSpace($Raw)) { return $false }
    $s = $Raw.Trim()
    if ($s.StartsWith('-')) {
        $IsNegative.Value = $true
        $rest = $s.Substring(1)
        if ($rest.StartsWith('0x', [System.StringComparison]::OrdinalIgnoreCase)) {
            $tmp = [uint64]0
            if ([uint64]::TryParse($rest.Substring(2), [System.Globalization.NumberStyles]::HexNumber, $Script:Inv, [ref]$tmp)) {
                $OutValue.Value = $tmp
                return $true
            }
            return $false
        }
        $tmp2 = [uint64]0
        if ([uint64]::TryParse($rest, [System.Globalization.NumberStyles]::Integer, $Script:Inv, [ref]$tmp2)) {
            $OutValue.Value = $tmp2
            return $true
        }
        return $false
    }
    if ($s.StartsWith('+')) { $s = $s.Substring(1) }
    if ($s.StartsWith('0x', [System.StringComparison]::OrdinalIgnoreCase)) {
        $tmpHex = [uint64]0
        if ([uint64]::TryParse($s.Substring(2), [System.Globalization.NumberStyles]::HexNumber, $Script:Inv, [ref]$tmpHex)) {
            $OutValue.Value = $tmpHex
            return $true
        }
        return $false
    }
    $tmpDec = [uint64]0
    if ([uint64]::TryParse($s, [System.Globalization.NumberStyles]::Integer, $Script:Inv, [ref]$tmpDec)) {
        $OutValue.Value = $tmpDec
        return $true
    }
    return $false
}

function Convert-ClampedConfig {
    param([System.Collections.IDictionary]$Cfg)

    foreach ($item in $Script:AllFields) {
        $sec = $item.Section
        $f   = $item.Field
        $k   = $f.Key
        $val = $Cfg[$sec][$k]
        switch ($f.Type) {
            'bool' {
                $Cfg[$sec][$k] = [bool]$val
            }
            'int' {
                $v = [int][Math]::Round([double]$val)
                if ($v -lt $f.Min) { $v = [int]$f.Min }
                if ($v -gt $f.Max) { $v = [int]$f.Max }
                $Cfg[$sec][$k] = $v
            }
            'float' {
                $v = [double]$val
                if ([double]::IsNaN($v) -or [double]::IsInfinity($v)) { $v = [double]$f.Default }
                if ($v -lt [double]$f.Min) { $v = [double]$f.Min }
                if ($v -gt [double]$f.Max) { $v = [double]$f.Max }
                $Cfg[$sec][$k] = [Math]::Round($v, 2)
            }
            'hex16' {
                $v = [int]$val
                if ($v -lt 0) { $v = 0 }
                if ($v -gt 65535) { $v = 65535 }
                $Cfg[$sec][$k] = $v
            }
            'enumHex' {
                $v = [int]$val
                $allowCustom = ($f.ContainsKey('AllowCustomHex') -and $f.AllowCustomHex)
                if ($allowCustom) {
                    if ($v -lt 0 -or $v -gt 65535) { $v = [int]$f.Default }
                } else {
                    $allowed = @($f.Options | ForEach-Object { [int]$_.Value })
                    if ($allowed -notcontains $v) { $v = [int]$f.Default }
                }
                $Cfg[$sec][$k] = $v
            }
        }
    }

    # Resolve dependent GiantThrust bounds identically to C++ ParseIniConfig:
    # buffer = clamp(buffer, 1, 120); cancel = clamp(cancel, buffer + 1, 180)
    $buf = [int]$Cfg['GiantThrust']['BufferStartFrame']
    if ($buf -lt 1) { $buf = 1 }
    if ($buf -gt 120) { $buf = 120 }
    $Cfg['GiantThrust']['BufferStartFrame'] = $buf

    $can = [int]$Cfg['GiantThrust']['CancelStartFrame']
    if ($can -lt ($buf + 1)) { $can = $buf + 1 }
    if ($can -gt 180) { $can = 180 }
    $Cfg['GiantThrust']['CancelStartFrame'] = $can

    return $Cfg
}

function Parse-KatanaIni {
    param(
        [string]$Text,
        [ref]$UnknownKeys
    )
    $cfg = New-DefaultConfig
    $unknown = New-Object 'System.Collections.Generic.List[string]'
    if ([string]::IsNullOrEmpty($Text)) {
        if ($null -ne $UnknownKeys) { $UnknownKeys.Value = $unknown.ToArray() }
        return (Convert-ClampedConfig -Cfg $cfg)
    }

    $cleanText = $Text
    if ($cleanText.Length -gt 0 -and [int]$cleanText[0] -eq 0xFEFF) {
        $cleanText = $cleanText.Substring(1)
    }

    $rawBuffer = [long]$cfg['GiantThrust']['BufferStartFrame']
    $rawCancel = [long]$cfg['GiantThrust']['CancelStartFrame']
    $section = ''
    $lines = $cleanText -split "\r?\n"

    foreach ($rawLine in $lines) {
        $line = $rawLine
        $commentIdx = $line.IndexOfAny(@([char]';', [char]'#'))
        if ($commentIdx -ge 0) { $line = $line.Substring(0, $commentIdx) }
        $line = $line.Trim()
        if ([string]::IsNullOrEmpty($line)) { continue }

        if ($line.StartsWith('[')) {
            if ($line.EndsWith(']') -and $line.Length -ge 2) {
                $section = $line.Substring(1, $line.Length - 2).Trim().ToLowerInvariant()
            } else {
                $section = ''
            }
            continue
        }

        $eq = $line.IndexOf('=')
        if ($eq -lt 0) { continue }
        $keyLower = $line.Substring(0, $eq).Trim().ToLowerInvariant()
        $valStr   = $line.Substring($eq + 1).Trim()
        if ([string]::IsNullOrEmpty($valStr)) { continue }

        if (-not $Script:FieldIndex.ContainsKey($section) -or -not $Script:FieldIndex[$section].ContainsKey($keyLower)) {
            $unknown.Add("[$section].$keyLower")
            continue
        }

        $desc = $Script:FieldIndex[$section][$keyLower]
        $secName = $desc.Section
        $f = $desc.Field
        $valLower = $valStr.ToLowerInvariant()

        $uNum = [uint64]0
        $isNeg = $false
        $isNum = Try-ParseUIntToken -Raw $valStr -OutValue ([ref]$uNum) -IsNegative ([ref]$isNeg)

        switch ($f.Type) {
            'bool' {
                if ($isNum) {
                    $cfg[$secName][$f.Key] = ($uNum -ne 0)
                } elseif ($valLower -in @('true', 'yes', 'on')) {
                    $cfg[$secName][$f.Key] = $true
                } elseif ($valLower -in @('false', 'no', 'off')) {
                    $cfg[$secName][$f.Key] = $false
                }
            }
            'int' {
                if ($isNum) {
                    if ($secName -eq 'GiantThrust' -and $f.Key -eq 'BufferStartFrame') {
                        $rawBuffer = if ($isNeg) { 0 } else { [long][Math]::Min($uNum, [uint64]1000000) }
                    } elseif ($secName -eq 'GiantThrust' -and $f.Key -eq 'CancelStartFrame') {
                        $rawCancel = if ($isNeg) { 0 } else { [long][Math]::Min($uNum, [uint64]1000000) }
                    } else {
                        if ($isNeg) {
                            $cfg[$secName][$f.Key] = [int]$f.Min
                        } else {
                            $clamped = [int][Math]::Max([double]$f.Min, [Math]::Min([double]$f.Max, [double]$uNum))
                            $cfg[$secName][$f.Key] = $clamped
                        }
                    }
                }
            }
            'float' {
                $fVal = [double]0.0
                if ([double]::TryParse($valStr, [System.Globalization.NumberStyles]::Float, $Script:Inv, [ref]$fVal) -and
                    -not [double]::IsNaN($fVal) -and -not [double]::IsInfinity($fVal)) {
                    $clamped = [Math]::Max([double]$f.Min, [Math]::Min([double]$f.Max, $fVal))
                    $cfg[$secName][$f.Key] = [Math]::Round($clamped, 2)
                }
            }
            'hex16' {
                if ($isNum -and -not $isNeg -and $uNum -le 65535) {
                    $cfg[$secName][$f.Key] = [int]$uNum
                }
            }
            'enumHex' {
                if ($isNum -and -not $isNeg -and $uNum -le 65535) {
                    $allowCustom = ($f.ContainsKey('AllowCustomHex') -and $f.AllowCustomHex)
                    if ($allowCustom) {
                        $cfg[$secName][$f.Key] = [int]$uNum
                    } else {
                        $allowed = @($f.Options | ForEach-Object { [int]$_.Value })
                        if ($allowed -contains [int]$uNum) {
                            $cfg[$secName][$f.Key] = [int]$uNum
                        }
                    }
                }
            }
        }
    }

    $cfg['GiantThrust']['BufferStartFrame'] = [int][Math]::Max(1, [Math]::Min(120, $rawBuffer))
    $cfg['GiantThrust']['CancelStartFrame'] = [int][Math]::Max($cfg['GiantThrust']['BufferStartFrame'] + 1, [Math]::Min(180, $rawCancel))

    if ($null -ne $UnknownKeys) { $UnknownKeys.Value = $unknown.ToArray() }
    return (Convert-ClampedConfig -Cfg $cfg)
}

function Format-KatanaIni {
    param([System.Collections.IDictionary]$Cfg)
    $c = Convert-ClampedConfig -Cfg $Cfg
    $sb = New-Object System.Text.StringBuilder
    [void]$sb.AppendLine('; Nioh 3 Katana Custom Skills Plugin Configuration / 《仁王3》太刀自定义武技插件配置')
    [void]$sb.AppendLine('; Generated by Mod Manager & Configurator (修改保存后重启《仁王3》即可生效)')
    [void]$sb.AppendLine('; 1 = Enabled / 开启, 0 = Disabled / 关闭')
    [void]$sb.AppendLine('')

    foreach ($skill in $Script:SkillSchemas) {
        $sec = $skill.Section
        [void]$sb.AppendLine("; === $($skill.Title) ($sec) ===")
        [void]$sb.AppendLine("; $($skill.EquipSlot)")
        [void]$sb.AppendLine("[$sec]")
        foreach ($grp in $skill.Groups) {
            foreach ($f in $grp.Fields) {
                $val = $c[$sec][$f.Key]
                $formatted = ''
                switch ($f.Type) {
                    'bool'    { $formatted = if ($val) { '1' } else { '0' } }
                    'int'     { $formatted = ([int]$val).ToString($Script:Inv) }
                    'float'   { $formatted = [string]::Format($Script:Inv, '{0:0.0}', [double]$val) }
                    'hex16'   { $formatted = ('0x{0:X4}' -f [int]$val) }
                    'enumHex' {
                        $w = if ($f.ContainsKey('Width')) { [int]$f.Width } else { 4 }
                        $formatted = ('0x{0:X' + $w + '}') -f [int]$val
                    }
                }
                [void]$sb.AppendLine("; $($f.Label) — $($f.Hint)")
                [void]$sb.AppendLine("$($f.Key)=$formatted")
            }
        }
        [void]$sb.AppendLine('')
    }
    return $sb.ToString().TrimEnd() + "`r`n"
}

# ==============================================================================
# Game Directory Detection, Status & External Action Helpers
# ==============================================================================
function Invoke-AutoFindNioh3 {
    if (-not [System.IO.File]::Exists($Script:FinderScript)) { return '' }
    try {
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = 'powershell.exe'
        $psi.Arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$($Script:FinderScript)`""
        $psi.UseShellExecute = $false
        $psi.RedirectStandardOutput = $true
        $psi.RedirectStandardError = $true
        $psi.CreateNoWindow = $true
        $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8

        $proc = [System.Diagnostics.Process]::Start($psi)
        $out = $proc.StandardOutput.ReadToEnd()
        $proc.WaitForExit()
        if ($proc.ExitCode -eq 0 -and -not [string]::IsNullOrWhiteSpace($out)) {
            $firstLine = ($out -split "\r?\n" | Where-Object { -not [string]::IsNullOrWhiteSpace($_) } | Select-Object -First 1)
            if ($firstLine -and [System.IO.File]::Exists((Join-Path $firstLine.Trim() 'Nioh3.exe'))) {
                return $firstLine.Trim()
            }
        }
    } catch { }
    return ''
}

function Get-LocalTemplateIniPath {
    $modFilesIni = Join-Path $Script:AppRoot 'mod_files\plugins\KatanaCustomSkills.ini'
    if ([System.IO.Directory]::Exists((Join-Path $Script:AppRoot 'mod_files'))) {
        return $modFilesIni
    }
    $repoIni = Join-Path $Script:AppRoot 'plugin\KatanaCustomSkills.ini'
    if ([System.IO.File]::Exists($repoIni)) {
        return $repoIni
    }
    return $modFilesIni
}

function Test-ModInstalled {
    param([string]$Dir)
    if ([string]::IsNullOrWhiteSpace($Dir)) { return $false }
    if (-not [System.IO.File]::Exists((Join-Path $Dir 'Nioh3.exe'))) { return $false }
    $dll = Join-Path $Dir 'plugins\KatanaCustomSkills.dll'
    $proxy = Join-Path $Dir 'dinput8.dll'
    return ([System.IO.File]::Exists($dll) -and [System.IO.File]::Exists($proxy))
}

function Test-Nioh3Running {
    $procs = Get-Process -Name 'Nioh3' -ErrorAction SilentlyContinue
    return ($null -ne $procs -and @($procs).Count -gt 0)
}

function Invoke-BatchScriptCaptured {
    param(
        [string]$BatchPath,
        [string]$Arguments
    )
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = 'cmd.exe'
    $psi.Arguments = "/d /c `"`"$BatchPath`" $Arguments`""
    $psi.WorkingDirectory = $Script:AppRoot
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8
    $psi.StandardErrorEncoding = [System.Text.Encoding]::UTF8

    $proc = [System.Diagnostics.Process]::Start($psi)
    $stdout = $proc.StandardOutput.ReadToEnd()
    $stderr = $proc.StandardError.ReadToEnd()
    $proc.WaitForExit()
    return @{
        ExitCode = $proc.ExitCode
        StdOut   = $stdout.Trim()
        StdErr   = $stderr.Trim()
    }
}

function Invoke-BackupCaptured {
    $escaped = $Script:BackupScript.Replace("'", "''")
    $psCode = @"
`$ProgressPreference = 'SilentlyContinue'
try {
    `$utf8 = New-Object System.Text.UTF8Encoding(`$false)
    [Console]::OutputEncoding = `$utf8
    `$OutputEncoding = `$utf8
} catch { }
& '$escaped' -Action Backup
if (`$null -ne `$LASTEXITCODE) { exit `$LASTEXITCODE }
"@
    $encoded = [Convert]::ToBase64String([System.Text.Encoding]::Unicode.GetBytes($psCode))

    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = 'powershell.exe'
    $psi.Arguments = "-NoProfile -ExecutionPolicy Bypass -InputFormat None -OutputFormat Text -EncodedCommand $encoded"
    $psi.WorkingDirectory = $Script:AppRoot
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8
    $psi.StandardErrorEncoding = [System.Text.Encoding]::UTF8

    $proc = [System.Diagnostics.Process]::Start($psi)
    $errTask = $proc.StandardError.ReadToEndAsync()
    $stdout = $proc.StandardOutput.ReadToEnd()
    $stderr = $errTask.GetAwaiter().GetResult()
    $proc.WaitForExit()
    return @{
        ExitCode = $proc.ExitCode
        StdOut   = $stdout.Trim()
        StdErr   = $stderr.Trim()
    }
}

# ==============================================================================
# WPF XAML Shell (Dark Slate + Warm Samurai Gold High-Contrast Theme)
# ==============================================================================
[xml]$Script:MainXaml = @'
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="《仁王3》太刀自定义武技 — Mod 管理器与配置工具"
        Width="1160" Height="846"
        MinWidth="1000" MinHeight="680"
        WindowStartupLocation="CenterScreen"
        Background="#0B1120"
        Foreground="#F1F5F9"
        FontFamily="Microsoft YaHei UI, Segoe UI, Segoe UI Emoji, Segoe UI Symbol"
        FontSize="13"
        SnapsToDevicePixels="True"
        UseLayoutRounding="True"
        TextOptions.TextFormattingMode="Display"
        TextOptions.TextRenderingMode="ClearType">

    <Window.Resources>
        <SolidColorBrush x:Key="BgDeep"      Color="#0B1120"/>
        <SolidColorBrush x:Key="BgPanel"     Color="#111A2E"/>
        <SolidColorBrush x:Key="BgCard"      Color="#16223A"/>
        <SolidColorBrush x:Key="BgInput"     Color="#0F172A"/>
        <SolidColorBrush x:Key="BorderSub"   Color="#243352"/>
        <SolidColorBrush x:Key="BorderHi"    Color="#3B4F7A"/>
        <SolidColorBrush x:Key="TextMain"    Color="#F8FAFC"/>
        <SolidColorBrush x:Key="TextMuted"   Color="#94A3B8"/>
        <SolidColorBrush x:Key="GoldAccent"  Color="#F59E0B"/>
        <SolidColorBrush x:Key="BlueAccent"  Color="#2563EB"/>
        <SolidColorBrush x:Key="GreenAccent" Color="#059669"/>

        <!-- Base Button Style -->
        <Style x:Key="ActionBtn" TargetType="Button">
            <Setter Property="Foreground" Value="#F8FAFC"/>
            <Setter Property="Background" Value="#1E293B"/>
            <Setter Property="BorderBrush" Value="#334155"/>
            <Setter Property="BorderThickness" Value="1"/>
            <Setter Property="Padding" Value="12,6"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="FontWeight" Value="SemiBold"/>
            <Setter Property="FontSize" Value="12.5"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="Button">
                        <Border x:Name="bd"
                                Background="{TemplateBinding Background}"
                                BorderBrush="{TemplateBinding BorderBrush}"
                                BorderThickness="{TemplateBinding BorderThickness}"
                                CornerRadius="6"
                                Padding="{TemplateBinding Padding}">
                            <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
                        </Border>
                        <ControlTemplate.Triggers>
                            <Trigger Property="IsMouseOver" Value="True">
                                <Setter TargetName="bd" Property="Opacity" Value="0.90"/>
                                <Setter TargetName="bd" Property="BorderBrush" Value="#64748B"/>
                            </Trigger>
                            <Trigger Property="IsPressed" Value="True">
                                <Setter TargetName="bd" Property="Opacity" Value="0.78"/>
                            </Trigger>
                            <Trigger Property="IsEnabled" Value="False">
                                <Setter TargetName="bd" Property="Opacity" Value="0.45"/>
                            </Trigger>
                        </ControlTemplate.Triggers>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <Style x:Key="PrimaryBtn" TargetType="Button" BasedOn="{StaticResource ActionBtn}">
            <Setter Property="Background" Value="#1D4ED8"/>
            <Setter Property="BorderBrush" Value="#3B82F6"/>
        </Style>

        <Style x:Key="SaveBtn" TargetType="Button" BasedOn="{StaticResource ActionBtn}">
            <Setter Property="Background" Value="#047857"/>
            <Setter Property="BorderBrush" Value="#10B981"/>
            <Setter Property="Padding" Value="18,8"/>
            <Setter Property="FontSize" Value="13.5"/>
        </Style>

        <Style x:Key="WarnBtn" TargetType="Button" BasedOn="{StaticResource ActionBtn}">
            <Setter Property="Background" Value="#92400E"/>
            <Setter Property="BorderBrush" Value="#D97706"/>
        </Style>

        <Style x:Key="DangerBtn" TargetType="Button" BasedOn="{StaticResource ActionBtn}">
            <Setter Property="Background" Value="#7F1D1D"/>
            <Setter Property="BorderBrush" Value="#DC2626"/>
        </Style>

        <Style x:Key="PresetBtn" TargetType="Button" BasedOn="{StaticResource ActionBtn}">
            <Setter Property="Background" Value="#16223A"/>
            <Setter Property="BorderBrush" Value="#2E4168"/>
            <Setter Property="Padding" Value="11,5"/>
            <Setter Property="FontSize" Value="12"/>
        </Style>

        <!-- Dark TextBox -->
        <Style TargetType="TextBox">
            <Setter Property="Background" Value="#0F172A"/>
            <Setter Property="Foreground" Value="#F8FAFC"/>
            <Setter Property="BorderBrush" Value="#334155"/>
            <Setter Property="BorderThickness" Value="1"/>
            <Setter Property="CaretBrush" Value="#F8FAFC"/>
            <Setter Property="SelectionBrush" Value="#2563EB"/>
            <Setter Property="Padding" Value="8,5"/>
            <Setter Property="VerticalContentAlignment" Value="Center"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="TextBox">
                        <Border x:Name="bd"
                                Background="{TemplateBinding Background}"
                                BorderBrush="{TemplateBinding BorderBrush}"
                                BorderThickness="{TemplateBinding BorderThickness}"
                                CornerRadius="5">
                            <ScrollViewer x:Name="PART_ContentHost" Margin="2,0"/>
                        </Border>
                        <ControlTemplate.Triggers>
                            <Trigger Property="IsFocused" Value="True">
                                <Setter TargetName="bd" Property="BorderBrush" Value="#F59E0B"/>
                            </Trigger>
                        </ControlTemplate.Triggers>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <!-- Dark CheckBox (crisp custom checkmark) -->
        <Style TargetType="CheckBox">
            <Setter Property="Foreground" Value="#F1F5F9"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="VerticalContentAlignment" Value="Center"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="CheckBox">
                        <StackPanel Orientation="Horizontal" VerticalAlignment="Center">
                            <Border x:Name="box" Width="18" Height="18" CornerRadius="4"
                                    Background="#0F172A" BorderBrush="#475569" BorderThickness="1.5"
                                    VerticalAlignment="Center">
                                <Path x:Name="mark" Visibility="Collapsed"
                                      Data="M 3,8.5 L 7,12.5 L 14,4.5"
                                      Stroke="#0B1120" StrokeThickness="2.2"
                                      StrokeStartLineCap="Round" StrokeEndLineCap="Round"/>
                            </Border>
                            <ContentPresenter Margin="8,0,0,0" VerticalAlignment="Center"/>
                        </StackPanel>
                        <ControlTemplate.Triggers>
                            <Trigger Property="IsChecked" Value="True">
                                <Setter TargetName="box" Property="Background" Value="#10B981"/>
                                <Setter TargetName="box" Property="BorderBrush" Value="#34D399"/>
                                <Setter TargetName="mark" Property="Visibility" Value="Visible"/>
                            </Trigger>
                            <Trigger Property="IsMouseOver" Value="True">
                                <Setter TargetName="box" Property="BorderBrush" Value="#F59E0B"/>
                            </Trigger>
                        </ControlTemplate.Triggers>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <!-- Dark ComboBox & ComboBoxItem -->
        <Style TargetType="ComboBoxItem">
            <Setter Property="Background" Value="#0F172A"/>
            <Setter Property="Foreground" Value="#F1F5F9"/>
            <Setter Property="Padding" Value="10,7"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="ComboBoxItem">
                        <Border x:Name="bd" Background="{TemplateBinding Background}" Padding="{TemplateBinding Padding}">
                            <ContentPresenter/>
                        </Border>
                        <ControlTemplate.Triggers>
                            <Trigger Property="IsHighlighted" Value="True">
                                <Setter TargetName="bd" Property="Background" Value="#1E3A5F"/>
                                <Setter Property="Foreground" Value="#FFFFFF"/>
                            </Trigger>
                            <Trigger Property="IsSelected" Value="True">
                                <Setter TargetName="bd" Property="Background" Value="#2563EB"/>
                                <Setter Property="Foreground" Value="#FFFFFF"/>
                            </Trigger>
                        </ControlTemplate.Triggers>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <Style TargetType="ComboBox">
            <Setter Property="Foreground" Value="#F8FAFC"/>
            <Setter Property="Background" Value="#0F172A"/>
            <Setter Property="BorderBrush" Value="#334155"/>
            <Setter Property="BorderThickness" Value="1"/>
            <Setter Property="Padding" Value="10,6"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="ComboBox">
                        <Grid>
                            <ToggleButton x:Name="ToggleButton"
                                          Focusable="False"
                                          IsChecked="{Binding IsDropDownOpen, Mode=TwoWay, RelativeSource={RelativeSource TemplatedParent}}"
                                          ClickMode="Press">
                                <ToggleButton.Template>
                                    <ControlTemplate TargetType="ToggleButton">
                                        <Border x:Name="bd" Background="#0F172A" BorderBrush="#334155" BorderThickness="1" CornerRadius="5">
                                            <Grid>
                                                <Grid.ColumnDefinitions>
                                                    <ColumnDefinition Width="*"/>
                                                    <ColumnDefinition Width="28"/>
                                                </Grid.ColumnDefinitions>
                                                <Path Grid.Column="1" Data="M 0,0 L 4.5,5 L 9,0 Z"
                                                      Fill="#94A3B8" HorizontalAlignment="Center" VerticalAlignment="Center"/>
                                            </Grid>
                                        </Border>
                                        <ControlTemplate.Triggers>
                                            <Trigger Property="IsMouseOver" Value="True">
                                                <Setter TargetName="bd" Property="BorderBrush" Value="#F59E0B"/>
                                            </Trigger>
                                        </ControlTemplate.Triggers>
                                    </ControlTemplate>
                                </ToggleButton.Template>
                            </ToggleButton>
                            <ContentPresenter x:Name="ContentSite"
                                              IsHitTestVisible="False"
                                              Content="{TemplateBinding SelectionBoxItem}"
                                              ContentTemplate="{TemplateBinding SelectionBoxItemTemplate}"
                                              Margin="10,6,30,6"
                                              VerticalAlignment="Center"
                                              HorizontalAlignment="Left"/>
                            <Popup x:Name="Popup"
                                   Placement="Bottom"
                                   IsOpen="{TemplateBinding IsDropDownOpen}"
                                   AllowsTransparency="True"
                                   Focusable="False"
                                   PopupAnimation="Slide">
                                <Border Background="#0F172A"
                                        BorderBrush="#475569"
                                        BorderThickness="1"
                                        CornerRadius="5"
                                        MinWidth="{TemplateBinding ActualWidth}"
                                        MaxHeight="260"
                                        Margin="0,2,0,0">
                                    <ScrollViewer VerticalScrollBarVisibility="Auto">
                                        <StackPanel IsItemsHost="True"/>
                                    </ScrollViewer>
                                </Border>
                            </Popup>
                        </Grid>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <!-- Clean Dark Slider -->
        <Style TargetType="Slider">
            <Setter Property="VerticalAlignment" Value="Center"/>
            <Setter Property="IsSnapToTickEnabled" Value="True"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="Slider">
                        <Grid VerticalAlignment="Center" Height="22">
                            <Border Height="5" CornerRadius="2.5" Background="#1E293B" BorderBrush="#334155" BorderThickness="1"/>
                            <Track x:Name="PART_Track">
                                <Track.DecreaseRepeatButton>
                                    <RepeatButton Command="Slider.DecreaseLarge">
                                        <RepeatButton.Template>
                                            <ControlTemplate TargetType="RepeatButton">
                                                <Border Height="5" CornerRadius="2.5" Background="#F59E0B"/>
                                            </ControlTemplate>
                                        </RepeatButton.Template>
                                    </RepeatButton>
                                </Track.DecreaseRepeatButton>
                                <Track.IncreaseRepeatButton>
                                    <RepeatButton Command="Slider.IncreaseLarge">
                                        <RepeatButton.Template>
                                            <ControlTemplate TargetType="RepeatButton">
                                                <Border Height="5" Background="Transparent"/>
                                            </ControlTemplate>
                                        </RepeatButton.Template>
                                    </RepeatButton>
                                </Track.IncreaseRepeatButton>
                                <Track.Thumb>
                                    <Thumb>
                                        <Thumb.Template>
                                            <ControlTemplate TargetType="Thumb">
                                                <Ellipse Width="15" Height="15" Fill="#F8FAFC" Stroke="#F59E0B" StrokeThickness="2"/>
                                            </ControlTemplate>
                                        </Thumb.Template>
                                    </Thumb>
                                </Track.Thumb>
                            </Track>
                        </Grid>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>

        <!-- Slim Dark ScrollBar -->
        <Style TargetType="ScrollBar">
            <Setter Property="Width" Value="8"/>
            <Setter Property="MinWidth" Value="8"/>
            <Setter Property="Background" Value="Transparent"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="ScrollBar">
                        <Grid Background="Transparent" Margin="2,2,0,2">
                            <Track x:Name="PART_Track" IsDirectionReversed="True">
                                <Track.Thumb>
                                    <Thumb>
                                        <Thumb.Template>
                                            <ControlTemplate TargetType="Thumb">
                                                <Border x:Name="thumbBd" Background="#334155" CornerRadius="4" Margin="0,2"/>
                                                <ControlTemplate.Triggers>
                                                    <Trigger Property="IsMouseOver" Value="True">
                                                        <Setter TargetName="thumbBd" Property="Background" Value="#64748B"/>
                                                    </Trigger>
                                                </ControlTemplate.Triggers>
                                            </ControlTemplate>
                                        </Thumb.Template>
                                    </Thumb>
                                </Track.Thumb>
                            </Track>
                        </Grid>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>
    </Window.Resources>

    <Border x:Name="RootSurface" Background="#0B1120" Padding="14">
        <Grid>
            <Grid.RowDefinitions>
                <RowDefinition Height="Auto"/>
                <RowDefinition Height="Auto"/>
                <RowDefinition Height="*"/>
                <RowDefinition Height="Auto"/>
            </Grid.RowDefinitions>

            <!-- ROW 0: TOP BAR (Header + Game Directory + Install Management) -->
            <Border Grid.Row="0" Background="#111A2E" BorderBrush="#243352" BorderThickness="1" CornerRadius="8" Padding="14,12" Margin="0,0,0,10">
                <Grid>
                    <Grid.RowDefinitions>
                        <RowDefinition Height="Auto"/>
                        <RowDefinition Height="Auto"/>
                        <RowDefinition Height="Auto"/>
                    </Grid.RowDefinitions>

                    <!-- Title Strip + Status Pill -->
                    <Grid Grid.Row="0" Margin="0,0,0,10">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="Auto"/>
                        </Grid.ColumnDefinitions>
                        <StackPanel Grid.Column="0" Orientation="Horizontal" VerticalAlignment="Center">
                            <Border Width="4" Height="22" Background="#F59E0B" CornerRadius="2" Margin="0,0,10,0"/>
                            <TextBlock Text="仁王3 太刀自定义武技" FontSize="17" FontWeight="Bold" Foreground="#F8FAFC" VerticalAlignment="Center"/>
                            <TextBlock Text="· Mod 管理器与可视化配置工具" FontSize="13.5" Foreground="#94A3B8" Margin="8,2,0,0" VerticalAlignment="Center"/>
                        </StackPanel>
                        <Border x:Name="BadgeInstallStatus" Grid.Column="1" CornerRadius="12" Padding="12,4"
                                Background="#451A03" BorderBrush="#F59E0B" BorderThickness="1" VerticalAlignment="Center">
                            <TextBlock x:Name="TxtInstallStatus" Text="⚠ 未检测到游戏目录" Foreground="#FCD34D" FontWeight="SemiBold" FontSize="12"/>
                        </Border>
                    </Grid>

                    <!-- Game Directory Row -->
                    <Grid Grid.Row="1" Margin="0,0,0,10">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="Auto"/>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="Auto"/>
                            <ColumnDefinition Width="Auto"/>
                        </Grid.ColumnDefinitions>
                        <TextBlock Grid.Column="0" Text="游戏目录" Foreground="#CBD5E1" FontWeight="SemiBold" VerticalAlignment="Center" Margin="0,0,10,0"/>
                        <TextBox x:Name="TxtGameDir" Grid.Column="1" Height="32" Margin="0,0,8,0"/>
                        <Button x:Name="BtnAutoFind" Grid.Column="2" Content="自动查找" Style="{StaticResource ActionBtn}" Height="32" Margin="0,0,6,0"/>
                        <Button x:Name="BtnBrowseDir" Grid.Column="3" Content="浏览目录" Style="{StaticResource ActionBtn}" Height="32"/>
                    </Grid>

                    <!-- Action Toolbar Row -->
                    <Grid Grid.Row="2">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="Auto"/>
                        </Grid.ColumnDefinitions>
                        <WrapPanel Grid.Column="0" Orientation="Horizontal" VerticalAlignment="Center">
                            <Button x:Name="BtnBackup"    Content="🛡️ 备份存档"       Style="{StaticResource WarnBtn}"    Margin="0,0,8,0"/>
                            <Button x:Name="BtnInstall"   Content="⚡ 一键安装 / 更新" Style="{StaticResource PrimaryBtn}" Margin="0,0,8,0"/>
                            <Button x:Name="BtnUninstall" Content="🗑️ 一键卸载还原"   Style="{StaticResource DangerBtn}"  Margin="0,0,8,0"/>
                            <Button x:Name="BtnOpenDir"   Content="📂 打开插件目录"   Style="{StaticResource ActionBtn}"  Margin="0,0,8,0"/>
                        </WrapPanel>
                        <TextBlock x:Name="TxtGameRunningHint" Grid.Column="1" Text="零 Cheat Engine · 纯内存热修补 · 不污染存档"
                                   Foreground="#64748B" FontSize="11.5" VerticalAlignment="Center"/>
                    </Grid>
                </Grid>
            </Border>

            <!-- ROW 1: QUICK PRESETS BAR -->
            <Border Grid.Row="1" Background="#111A2E" BorderBrush="#243352" BorderThickness="1" CornerRadius="8" Padding="12,8" Margin="0,0,0,10">
                <Grid>
                    <Grid.ColumnDefinitions>
                        <ColumnDefinition Width="Auto"/>
                        <ColumnDefinition Width="*"/>
                        <ColumnDefinition Width="Auto"/>
                    </Grid.ColumnDefinitions>
                    <TextBlock Grid.Column="0" Text="一键预设：" Foreground="#CBD5E1" FontWeight="SemiBold" VerticalAlignment="Center" Margin="0,0,8,0"/>
                    <WrapPanel Grid.Column="1" Orientation="Horizontal" VerticalAlignment="Center">
                        <Button x:Name="BtnPresetDefault"    Content="作者推荐 (默认全开)"  Style="{StaticResource PresetBtn}" Margin="0,0,8,0"/>
                        <Button x:Name="BtnPresetBalanced"   Content="原版平衡向"           Style="{StaticResource PresetBtn}" Margin="0,0,8,0"/>
                        <Button x:Name="BtnPresetStandalone" Content="仅开 5 个独立新武技"  Style="{StaticResource PresetBtn}" Margin="0,0,8,0"/>
                        <Button x:Name="BtnReloadGame"       Content="从游戏重新加载"       Style="{StaticResource PresetBtn}"/>
                    </WrapPanel>
                    <Border Grid.Column="2" Background="#0F172A" BorderBrush="#243352" BorderThickness="1" CornerRadius="6" Padding="10,4" VerticalAlignment="Center">
                        <TextBlock x:Name="TxtEnabledCount" Text="已启用：8 / 8 个武技" Foreground="#34D399" FontSize="12" FontWeight="SemiBold"/>
                    </Border>
                </Grid>
            </Border>

            <!-- ROW 2: MAIN CONTENT (LEFT SIDEBAR + RIGHT SCROLLABLE CONFIG) -->
            <Grid Grid.Row="2" Margin="0,0,0,10">
                <Grid.ColumnDefinitions>
                    <ColumnDefinition Width="244"/>
                    <ColumnDefinition Width="10"/>
                    <ColumnDefinition Width="*"/>
                </Grid.ColumnDefinitions>

                <!-- Left Navigation Sidebar -->
                <Border Grid.Column="0" Background="#111A2E" BorderBrush="#243352" BorderThickness="1" CornerRadius="8" Padding="8">
                    <Grid>
                        <Grid.RowDefinitions>
                            <RowDefinition Height="Auto"/>
                            <RowDefinition Height="*"/>
                        </Grid.RowDefinitions>
                        <TextBlock Grid.Row="0" Text="8 大太刀武技配置" Foreground="#94A3B8" FontSize="12" FontWeight="SemiBold" Margin="6,4,6,8"/>
                        <ScrollViewer Grid.Row="1" VerticalScrollBarVisibility="Auto" HorizontalScrollBarVisibility="Disabled">
                            <StackPanel x:Name="SidebarStack"/>
                        </ScrollViewer>
                    </Grid>
                </Border>

                <!-- Right Skill Settings Panel -->
                <Border Grid.Column="2" Background="#111A2E" BorderBrush="#243352" BorderThickness="1" CornerRadius="8" Padding="4">
                    <Grid x:Name="SkillContentHost"/>
                </Border>
            </Grid>

            <!-- ROW 3: BOTTOM BAR (Target Path + Status + Save Button) -->
            <Border Grid.Row="3" Background="#111A2E" BorderBrush="#243352" BorderThickness="1" CornerRadius="8" Padding="14,10">
                <Grid>
                    <Grid.ColumnDefinitions>
                        <ColumnDefinition Width="*"/>
                        <ColumnDefinition Width="Auto"/>
                    </Grid.ColumnDefinitions>
                    <StackPanel Grid.Column="0" VerticalAlignment="Center" Margin="0,0,12,0">
                        <TextBlock x:Name="TxtStatusMsg" Text="就绪：可点击左侧切换 8 个太刀武技，微调参数后点击右侧保存。" Foreground="#E2E8F0" FontSize="12.5" TextTrimming="CharacterEllipsis"/>
                        <TextBlock x:Name="TxtConfigTarget" Text="配置目标：待检测" Foreground="#64748B" FontSize="11.5" Margin="0,2,0,0" TextTrimming="CharacterEllipsis"/>
                    </StackPanel>
                    <Button x:Name="BtnSaveConfig" Grid.Column="1" Content="💾 保存配置" Style="{StaticResource SaveBtn}" VerticalAlignment="Center"/>
                </Grid>
            </Border>
        </Grid>
    </Border>
</Window>
'@

# ==============================================================================
# Build Window & Dynamic Skill Tabs
# ==============================================================================
function New-Brush {
    param([string]$Hex)
    $conv = New-Object System.Windows.Media.BrushConverter
    return $conv.ConvertFromString($Hex)
}

function Set-StatusBar {
    param([string]$Message, [ValidateSet('Info', 'Ok', 'Warn', 'Error')][string]$Level = 'Info')
    $Script:Ui.TxtStatusMsg.Text = $Message
    switch ($Level) {
        'Ok'    { $Script:Ui.TxtStatusMsg.Foreground = New-Brush '#34D399' }
        'Warn'  { $Script:Ui.TxtStatusMsg.Foreground = New-Brush '#FCD34D' }
        'Error' { $Script:Ui.TxtStatusMsg.Foreground = New-Brush '#F87171' }
        default { $Script:Ui.TxtStatusMsg.Foreground = New-Brush '#E2E8F0' }
    }
}

function Update-EnabledSummary {
    $enabled = 0
    for ($i = 0; $i -lt $Script:SkillSchemas.Count; $i++) {
        $sec = $Script:SkillSchemas[$i].Section
        $meta = $Script:ControlMap["$sec.Enabled"]
        $isOn = [bool]$meta.Control.IsChecked
        if ($isOn) { $enabled++ }
        $sbItem = $Script:SidebarButtons[$i]
        $sbItem.Dot.Fill = if ($isOn) { New-Brush '#10B981' } else { New-Brush '#475569' }
        $sbItem.StatusText.Text = if ($isOn) { '开' } else { '关' }
        $sbItem.StatusText.Foreground = if ($isOn) { New-Brush '#34D399' } else { New-Brush '#64748B' }
    }
    $Script:Ui.TxtEnabledCount.Text = "已启用：$enabled / $($Script:SkillSchemas.Count) 个武技"
}

function Select-SkillTab {
    param([int]$Index)
    $Script:ActiveTabIndex = $Index
    for ($i = 0; $i -lt $Script:TabPanels.Count; $i++) {
        $isActive = ($i -eq $Index)
        $Script:TabPanels[$i].Visibility = if ($isActive) { [System.Windows.Visibility]::Visible } else { [System.Windows.Visibility]::Collapsed }
        $item = $Script:SidebarButtons[$i]
        if ($isActive) {
            $item.Border.Background = New-Brush '#1B2A4A'
            $item.Border.BorderBrush = New-Brush '#3B5998'
            $item.Accent.Visibility = [System.Windows.Visibility]::Visible
            $item.Title.Foreground = New-Brush '#FFFFFF'
        } else {
            $item.Border.Background = New-Brush '#0F172A'
            $item.Border.BorderBrush = New-Brush '#1E293B'
            $item.Accent.Visibility = [System.Windows.Visibility]::Hidden
            $item.Title.Foreground = New-Brush '#CBD5E1'
        }
    }
}

function Update-InstallStatusUi {
    $dir = $Script:Ui.TxtGameDir.Text.Trim()
    $hasExe = (-not [string]::IsNullOrWhiteSpace($dir)) -and [System.IO.File]::Exists((Join-Path $dir 'Nioh3.exe'))
    $installed = $hasExe -and (Test-ModInstalled -Dir $dir)

    if ($installed) {
        $Script:Ui.BadgeInstallStatus.Background = New-Brush '#064E3B'
        $Script:Ui.BadgeInstallStatus.BorderBrush = New-Brush '#10B981'
        $Script:Ui.TxtInstallStatus.Foreground = New-Brush '#6EE7B7'
        $Script:Ui.TxtInstallStatus.Text = '✅ 已安装插件'
        $Script:Ui.TxtConfigTarget.Text = "配置目标：$(Join-Path $dir 'plugins\KatanaCustomSkills.ini')"
    } elseif ($hasExe) {
        $Script:Ui.BadgeInstallStatus.Background = New-Brush '#1E293B'
        $Script:Ui.BadgeInstallStatus.BorderBrush = New-Brush '#64748B'
        $Script:Ui.TxtInstallStatus.Foreground = New-Brush '#CBD5E1'
        $Script:Ui.TxtInstallStatus.Text = '⚪ 未安装'
        $localIni = Get-LocalTemplateIniPath
        $Script:Ui.TxtConfigTarget.Text = "配置目标：未安装（可先保存至本地模板 $localIni，安装时自动应用）"
    } else {
        $Script:Ui.BadgeInstallStatus.Background = New-Brush '#451A03'
        $Script:Ui.BadgeInstallStatus.BorderBrush = New-Brush '#F59E0B'
        $Script:Ui.TxtInstallStatus.Foreground = New-Brush '#FCD34D'
        $Script:Ui.TxtInstallStatus.Text = '⚠️ 未检测到游戏目录'
        $localIni = Get-LocalTemplateIniPath
        $Script:Ui.TxtConfigTarget.Text = "配置目标：本地模板 $localIni"
    }

    if (Test-Nioh3Running) {
        $Script:Ui.TxtGameRunningHint.Text = '⚠ 检测到 Nioh3.exe 正在运行（修改配置后需重启游戏生效）'
        $Script:Ui.TxtGameRunningHint.Foreground = New-Brush '#FCD34D'
    } else {
        $Script:Ui.TxtGameRunningHint.Text = '零 Cheat Engine · 纯内存热修补 · 不污染存档'
        $Script:Ui.TxtGameRunningHint.Foreground = New-Brush '#64748B'
    }
}

function Set-ConfigToUi {
    param([System.Collections.IDictionary]$Cfg)
    $c = Convert-ClampedConfig -Cfg $Cfg
    $Script:SyncingUi = $true
    try {
        foreach ($item in $Script:AllFields) {
            $sec = $item.Section
            $f   = $item.Field
            $id  = "$sec.$($f.Key)"
            $meta = $Script:ControlMap[$id]
            $val = $c[$sec][$f.Key]

            switch ($f.Type) {
                'bool' {
                    $meta.Control.IsChecked = [bool]$val
                }
                'int' {
                    $meta.Slider.Value = [double]$val
                    $meta.TextBox.Text = ([int]$val).ToString($Script:Inv)
                }
                'float' {
                    $meta.Slider.Value = [double]$val
                    $meta.TextBox.Text = [string]::Format($Script:Inv, '{0:0.0}', [double]$val)
                }
                'hex16' {
                    $meta.Control.Text = ('0x{0:X4}' -f [int]$val)
                }
                'enumHex' {
                    $cb = $meta.Control
                    $foundIdx = -1
                    for ($idx = 0; $idx -lt $cb.Items.Count; $idx++) {
                        if ([int]$cb.Items[$idx].Tag -eq [int]$val) {
                            $foundIdx = $idx
                            break
                        }
                    }
                    if ($foundIdx -lt 0 -and $f.ContainsKey('AllowCustomHex') -and $f.AllowCustomHex) {
                        $w = if ($f.ContainsKey('Width')) { [int]$f.Width } else { 4 }
                        $hexStr = ('0x{0:X' + $w + '}') -f [int]$val
                        $customItem = New-Object System.Windows.Controls.ComboBoxItem
                        $customItem.Content = "$hexStr — 自定义动作 ID"
                        $customItem.Tag = [int]$val
                        [void]$cb.Items.Add($customItem)
                        $foundIdx = $cb.Items.Count - 1
                    }
                    if ($foundIdx -ge 0) { $cb.SelectedIndex = $foundIdx }
                }
            }
        }
        Update-EnabledSummary
    } finally {
        $Script:SyncingUi = $false
    }
}

function Get-ConfigFromUi {
    $cfg = New-DefaultConfig
    foreach ($item in $Script:AllFields) {
        $sec  = $item.Section
        $f    = $item.Field
        $id   = "$sec.$($f.Key)"
        $meta = $Script:ControlMap[$id]

        switch ($f.Type) {
            'bool' {
                $cfg[$sec][$f.Key] = [bool]$meta.Control.IsChecked
            }
            'int' {
                $txt = $meta.TextBox.Text.Trim()
                $parsed = 0
                if ([int]::TryParse($txt, [System.Globalization.NumberStyles]::Integer, $Script:Inv, [ref]$parsed)) {
                    $cfg[$sec][$f.Key] = $parsed
                } else {
                    $cfg[$sec][$f.Key] = [int][Math]::Round($meta.Slider.Value)
                }
            }
            'float' {
                $txt = $meta.TextBox.Text.Trim()
                $parsed = 0.0
                if ([double]::TryParse($txt, [System.Globalization.NumberStyles]::Float, $Script:Inv, [ref]$parsed)) {
                    $cfg[$sec][$f.Key] = $parsed
                } else {
                    $cfg[$sec][$f.Key] = [double]$meta.Slider.Value
                }
            }
            'hex16' {
                $uNum = [uint64]0
                $isNeg = $false
                if ((Try-ParseUIntToken -Raw $meta.Control.Text -OutValue ([ref]$uNum) -IsNegative ([ref]$isNeg)) -and
                    -not $isNeg -and $uNum -le 65535) {
                    $cfg[$sec][$f.Key] = [int]$uNum
                } else {
                    $cfg[$sec][$f.Key] = [int]$f.Default
                }
            }
            'enumHex' {
                $sel = $meta.Control.SelectedItem
                if ($null -ne $sel) {
                    $cfg[$sec][$f.Key] = [int]$sel.Tag
                } else {
                    $cfg[$sec][$f.Key] = [int]$f.Default
                }
            }
        }
    }
    return (Convert-ClampedConfig -Cfg $cfg)
}

function Build-SkillUiPanels {
    param($SidebarStack, $ContentHost)

    for ($i = 0; $i -lt $Script:SkillSchemas.Count; $i++) {
        $skill = $Script:SkillSchemas[$i]
        $idxCopy = $i

        # --- Left Sidebar Item ---
        $itemBorder = New-Object System.Windows.Controls.Border
        $itemBorder.CornerRadius = New-Object System.Windows.CornerRadius(6)
        $itemBorder.BorderThickness = New-Object System.Windows.Thickness(1)
        $itemBorder.Margin = New-Object System.Windows.Thickness(2, 0, 2, 4)
        $itemBorder.Padding = New-Object System.Windows.Thickness(0)
        $itemBorder.Cursor = [System.Windows.Input.Cursors]::Hand

        $itemGrid = New-Object System.Windows.Controls.Grid
        $c0 = New-Object System.Windows.Controls.ColumnDefinition; $c0.Width = New-Object System.Windows.GridLength(4)
        $c1 = New-Object System.Windows.Controls.ColumnDefinition; $c1.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
        $c2 = New-Object System.Windows.Controls.ColumnDefinition; $c2.Width = [System.Windows.GridLength]::Auto
        $itemGrid.ColumnDefinitions.Add($c0)
        $itemGrid.ColumnDefinitions.Add($c1)
        $itemGrid.ColumnDefinitions.Add($c2)

        $accentBar = New-Object System.Windows.Controls.Border
        $accentBar.Background = New-Brush '#F59E0B'
        $accentBar.CornerRadius = New-Object System.Windows.CornerRadius(6, 0, 0, 6)
        [System.Windows.Controls.Grid]::SetColumn($accentBar, 0)
        [void]$itemGrid.Children.Add($accentBar)

        $textStack = New-Object System.Windows.Controls.StackPanel
        $textStack.Margin = New-Object System.Windows.Thickness(10, 6, 6, 6)
        [System.Windows.Controls.Grid]::SetColumn($textStack, 1)

        $tbTitle = New-Object System.Windows.Controls.TextBlock
        $tbTitle.Text = "$($i + 1). $($skill.Title)"
        $tbTitle.FontSize = 12.5
        $tbTitle.FontWeight = [System.Windows.FontWeights]::SemiBold
        [void]$textStack.Children.Add($tbTitle)

        $tbSub = New-Object System.Windows.Controls.TextBlock
        $tbSub.Text = "$($skill.Badge) · [$($skill.Section)]"
        $tbSub.FontSize = 10.5
        $tbSub.Foreground = New-Brush '#64748B'
        $tbSub.Margin = New-Object System.Windows.Thickness(0, 1, 0, 0)
        [void]$textStack.Children.Add($tbSub)
        [void]$itemGrid.Children.Add($textStack)

        $statusWrap = New-Object System.Windows.Controls.StackPanel
        $statusWrap.Orientation = [System.Windows.Controls.Orientation]::Horizontal
        $statusWrap.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        $statusWrap.Margin = New-Object System.Windows.Thickness(0, 0, 10, 0)
        [System.Windows.Controls.Grid]::SetColumn($statusWrap, 2)

        $dot = New-Object System.Windows.Shapes.Ellipse
        $dot.Width = 8
        $dot.Height = 8
        $dot.Fill = New-Brush '#10B981'
        $dot.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        $dot.Margin = New-Object System.Windows.Thickness(0, 0, 4, 0)
        [void]$statusWrap.Children.Add($dot)

        $tbStatus = New-Object System.Windows.Controls.TextBlock
        $tbStatus.Text = '开'
        $tbStatus.FontSize = 11
        $tbStatus.FontWeight = [System.Windows.FontWeights]::SemiBold
        $tbStatus.Foreground = New-Brush '#34D399'
        $tbStatus.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        [void]$statusWrap.Children.Add($tbStatus)
        [void]$itemGrid.Children.Add($statusWrap)

        $itemBorder.Child = $itemGrid
        $itemBorder.Tag = $idxCopy
        $itemBorder.Add_MouseLeftButtonUp({
            param($s, $e)
            Select-SkillTab -Index ([int]$s.Tag)
        })
        [void]$SidebarStack.Children.Add($itemBorder)

        $Script:SidebarButtons += @{
            Border     = $itemBorder
            Accent     = $accentBar
            Dot        = $dot
            StatusText = $tbStatus
            Title      = $tbTitle
            Section    = $skill.Section
            Index      = $idxCopy
        }

        # --- Right Scrollable Config Panel ---
        $sv = New-Object System.Windows.Controls.ScrollViewer
        $sv.VerticalScrollBarVisibility = [System.Windows.Controls.ScrollBarVisibility]::Auto
        $sv.HorizontalScrollBarVisibility = [System.Windows.Controls.ScrollBarVisibility]::Disabled
        $sv.Padding = New-Object System.Windows.Thickness(12, 10, 14, 12)

        $panel = New-Object System.Windows.Controls.StackPanel
        $sv.Content = $panel

        # Info Header Card
        $headerCard = New-Object System.Windows.Controls.Border
        $headerCard.Background = New-Brush '#16223A'
        $headerCard.BorderBrush = New-Brush '#2B3E63'
        $headerCard.BorderThickness = New-Object System.Windows.Thickness(1)
        $headerCard.CornerRadius = New-Object System.Windows.CornerRadius(8)
        $headerCard.Padding = New-Object System.Windows.Thickness(14, 10, 14, 10)
        $headerCard.Margin = New-Object System.Windows.Thickness(0, 0, 0, 9)

        $hStack = New-Object System.Windows.Controls.StackPanel
        $headerCard.Child = $hStack

        # Header Row 0: Title + Badge + Master Enable Toggle
        $hTop = New-Object System.Windows.Controls.Grid
        $hc0 = New-Object System.Windows.Controls.ColumnDefinition; $hc0.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
        $hc1 = New-Object System.Windows.Controls.ColumnDefinition; $hc1.Width = [System.Windows.GridLength]::Auto
        $hTop.ColumnDefinitions.Add($hc0)
        $hTop.ColumnDefinitions.Add($hc1)
        $hTop.Margin = New-Object System.Windows.Thickness(0, 0, 0, 8)

        $titleWrap = New-Object System.Windows.Controls.StackPanel
        $titleWrap.Orientation = [System.Windows.Controls.Orientation]::Horizontal
        $titleWrap.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        [System.Windows.Controls.Grid]::SetColumn($titleWrap, 0)

        $hTitle = New-Object System.Windows.Controls.TextBlock
        $hTitle.Text = $skill.Title
        $hTitle.FontSize = 17
        $hTitle.FontWeight = [System.Windows.FontWeights]::Bold
        $hTitle.Foreground = New-Brush '#F8FAFC'
        $hTitle.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        [void]$titleWrap.Children.Add($hTitle)

        $badgeBorder = New-Object System.Windows.Controls.Border
        $badgeBorder.CornerRadius = New-Object System.Windows.CornerRadius(4)
        $badgeBorder.Background = New-Brush '#0F172A'
        $badgeBorder.BorderBrush = New-Brush $skill.BadgeColor
        $badgeBorder.BorderThickness = New-Object System.Windows.Thickness(1)
        $badgeBorder.Padding = New-Object System.Windows.Thickness(7, 2, 7, 2)
        $badgeBorder.Margin = New-Object System.Windows.Thickness(10, 0, 0, 0)
        $badgeBorder.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        $badgeText = New-Object System.Windows.Controls.TextBlock
        $badgeText.Text = "$($skill.Badge) · [$($skill.Section)]"
        $badgeText.Foreground = New-Brush $skill.BadgeColor
        $badgeText.FontSize = 11.5
        $badgeText.FontWeight = [System.Windows.FontWeights]::SemiBold
        $badgeBorder.Child = $badgeText
        [void]$titleWrap.Children.Add($badgeBorder)
        [void]$hTop.Children.Add($titleWrap)

        # Master Enabled CheckBox sits right in the header for effortless toggling
        $masterChk = New-Object System.Windows.Controls.CheckBox
        $masterChk.Content = '启用此武技 (Enabled)'
        $masterChk.FontWeight = [System.Windows.FontWeights]::SemiBold
        $masterChk.Foreground = New-Brush '#F8FAFC'
        $masterChk.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
        $masterChk.Add_Checked({
            if (-not $Script:SyncingUi) { $Script:IsDirty = $true; Update-EnabledSummary }
        })
        $masterChk.Add_Unchecked({
            if (-not $Script:SyncingUi) { $Script:IsDirty = $true; Update-EnabledSummary }
        })
        [System.Windows.Controls.Grid]::SetColumn($masterChk, 1)
        [void]$hTop.Children.Add($masterChk)
        [void]$hStack.Children.Add($hTop)

        # Register master Enabled control in ControlMap
        $enabledField = $skill.Groups[0].Fields[0]
        $Script:ControlMap["$($skill.Section).Enabled"] = @{
            Kind    = 'bool'
            Control = $masterChk
            Field   = $enabledField
        }

        # Meta info grid (装备位置 / 出招方式 / 效果说明)
        $metaRows = @(
            @{ K='装备位置'; V=$skill.EquipSlot;   C='#38BDF8' }
            @{ K='出招方式'; V=$skill.InputMethod; C='#FBBF24' }
            @{ K='效果说明'; V=$skill.Description; C='#CBD5E1' }
        )
        foreach ($mr in $metaRows) {
            $mg = New-Object System.Windows.Controls.Grid
            $mg.Margin = New-Object System.Windows.Thickness(0, 2, 0, 2)
            $mc0 = New-Object System.Windows.Controls.ColumnDefinition; $mc0.Width = New-Object System.Windows.GridLength(68)
            $mc1 = New-Object System.Windows.Controls.ColumnDefinition; $mc1.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
            $mg.ColumnDefinitions.Add($mc0)
            $mg.ColumnDefinitions.Add($mc1)

            $mk = New-Object System.Windows.Controls.TextBlock
            $mk.Text = "$($mr.K)："
            $mk.Foreground = New-Brush '#94A3B8'
            $mk.FontSize = 12
            $mk.FontWeight = [System.Windows.FontWeights]::SemiBold
            [System.Windows.Controls.Grid]::SetColumn($mk, 0)
            [void]$mg.Children.Add($mk)

            $mv = New-Object System.Windows.Controls.TextBlock
            $mv.Text = $mr.V
            $mv.Foreground = New-Brush $mr.C
            $mv.FontSize = 12
            $mv.TextWrapping = [System.Windows.TextWrapping]::Wrap
            [System.Windows.Controls.Grid]::SetColumn($mv, 1)
            [void]$mg.Children.Add($mv)

            [void]$hStack.Children.Add($mg)
        }
        [void]$panel.Children.Add($headerCard)

        # Parameter Groups
        foreach ($grp in $skill.Groups) {
            $nonMasterFields = @($grp.Fields | Where-Object { -not ($_.ContainsKey('IsMaster') -and $_.IsMaster) })
            if ($nonMasterFields.Count -eq 0) { continue }

            $grpCard = New-Object System.Windows.Controls.Border
            $grpCard.Background = New-Brush '#0F172A'
            $grpCard.BorderBrush = New-Brush '#243352'
            $grpCard.BorderThickness = New-Object System.Windows.Thickness(1)
            $grpCard.CornerRadius = New-Object System.Windows.CornerRadius(8)
            $grpCard.Padding = New-Object System.Windows.Thickness(14, 9, 14, 9)
            $grpCard.Margin = New-Object System.Windows.Thickness(0, 0, 0, 8)

            $gStack = New-Object System.Windows.Controls.StackPanel
            $grpCard.Child = $gStack

            $gHeader = New-Object System.Windows.Controls.TextBlock
            $gHeader.Text = $grp.Title
            $gHeader.FontSize = 13
            $gHeader.FontWeight = [System.Windows.FontWeights]::Bold
            $gHeader.Foreground = New-Brush '#F59E0B'
            $gHeader.Margin = New-Object System.Windows.Thickness(0, 0, 0, 8)
            [void]$gStack.Children.Add($gHeader)

            $renderedRows = 0
            $fi = 0
            while ($fi -lt $nonMasterFields.Count) {
                $f = $nonMasterFields[$fi]
                $secName = $skill.Section
                $keyName = $f.Key
                $id = "$secName.$keyName"

                if ($renderedRows -gt 0) {
                    $sep = New-Object System.Windows.Controls.Border
                    $sep.Height = 1
                    $sep.Background = New-Brush '#1E293B'
                    $sep.Margin = New-Object System.Windows.Thickness(0, 5, 0, 5)
                    [void]$gStack.Children.Add($sep)
                }

                # Render consecutive High/Mid/Low stance booleans as one crisp horizontal row
                if ($keyName -eq 'AllowHighStance' -and ($fi + 2) -lt $nonMasterFields.Count -and
                    $nonMasterFields[$fi + 1].Key -eq 'AllowMidStance' -and
                    $nonMasterFields[$fi + 2].Key -eq 'AllowLowStance') {

                    $fHigh = $nonMasterFields[$fi]
                    $fMid  = $nonMasterFields[$fi + 1]
                    $fLow  = $nonMasterFields[$fi + 2]

                    $sRow = New-Object System.Windows.Controls.Grid
                    $src0 = New-Object System.Windows.Controls.ColumnDefinition; $src0.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
                    $src1 = New-Object System.Windows.Controls.ColumnDefinition; $src1.Width = New-Object System.Windows.GridLength(330)
                    $sRow.ColumnDefinitions.Add($src0)
                    $sRow.ColumnDefinitions.Add($src1)

                    $sLblStack = New-Object System.Windows.Controls.StackPanel
                    $sLblStack.Margin = New-Object System.Windows.Thickness(0, 0, 14, 0)
                    $sLblStack.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                    [System.Windows.Controls.Grid]::SetColumn($sLblStack, 0)

                    $sTop = New-Object System.Windows.Controls.StackPanel
                    $sTop.Orientation = [System.Windows.Controls.Orientation]::Horizontal
                    $sTitle = New-Object System.Windows.Controls.TextBlock
                    $sTitle.Text = '允许装备架势'
                    $sTitle.Foreground = New-Brush '#F1F5F9'
                    $sTitle.FontWeight = [System.Windows.FontWeights]::SemiBold
                    $sTitle.FontSize = 12.5
                    [void]$sTop.Children.Add($sTitle)
                    $sKey = New-Object System.Windows.Controls.TextBlock
                    $sKey.Text = '  [AllowHigh / Mid / LowStance]'
                    $sKey.Foreground = New-Brush '#64748B'
                    $sKey.FontFamily = New-Object System.Windows.Media.FontFamily('Consolas, Microsoft YaHei UI')
                    $sKey.FontSize = 11.5
                    $sKey.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                    [void]$sTop.Children.Add($sKey)
                    [void]$sLblStack.Children.Add($sTop)

                    $sHint = New-Object System.Windows.Controls.TextBlock
                    $sHint.Text = '勾选允许在「武技自定义」中装备此武技的架势（上段 / 中段 / 下段）'
                    $sHint.Foreground = New-Brush '#94A3B8'
                    $sHint.FontSize = 11.5
                    $sHint.TextWrapping = [System.Windows.TextWrapping]::Wrap
                    $sHint.Margin = New-Object System.Windows.Thickness(0, 2, 0, 0)
                    [void]$sLblStack.Children.Add($sHint)
                    [void]$sRow.Children.Add($sLblStack)

                    $sCheckWrap = New-Object System.Windows.Controls.StackPanel
                    $sCheckWrap.Orientation = [System.Windows.Controls.Orientation]::Horizontal
                    $sCheckWrap.HorizontalAlignment = [System.Windows.HorizontalAlignment]::Right
                    $sCheckWrap.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                    [System.Windows.Controls.Grid]::SetColumn($sCheckWrap, 1)

                    $stanceDefs = @(
                        @{ Field=$fHigh; Text='上段'; Key='AllowHighStance'; Margin='0,0,18,0' }
                        @{ Field=$fMid;  Text='中段'; Key='AllowMidStance';  Margin='0,0,18,0' }
                        @{ Field=$fLow;  Text='下段'; Key='AllowLowStance';  Margin='0,0,0,0' }
                    )
                    foreach ($sd in $stanceDefs) {
                        $chkS = New-Object System.Windows.Controls.CheckBox
                        $chkS.Content = $sd.Text
                        $chkS.FontWeight = [System.Windows.FontWeights]::SemiBold
                        $mParts = $sd.Margin.Split(',')
                        $chkS.Margin = New-Object System.Windows.Thickness([double]$mParts[0], [double]$mParts[1], [double]$mParts[2], [double]$mParts[3])
                        $chkS.Add_Checked({ if (-not $Script:SyncingUi) { $Script:IsDirty = $true } })
                        $chkS.Add_Unchecked({ if (-not $Script:SyncingUi) { $Script:IsDirty = $true } })
                        [void]$sCheckWrap.Children.Add($chkS)
                        $Script:ControlMap["$secName.$($sd.Key)"] = @{ Kind='bool'; Control=$chkS; Field=$sd.Field }
                    }
                    [void]$sRow.Children.Add($sCheckWrap)
                    [void]$gStack.Children.Add($sRow)

                    $renderedRows++
                    $fi += 3
                    continue
                }

                $row = New-Object System.Windows.Controls.Grid
                $rc0 = New-Object System.Windows.Controls.ColumnDefinition; $rc0.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
                $rc1 = New-Object System.Windows.Controls.ColumnDefinition; $rc1.Width = New-Object System.Windows.GridLength(330)
                $row.ColumnDefinitions.Add($rc0)
                $row.ColumnDefinitions.Add($rc1)

                # Left label + INI key + hint
                $lblStack = New-Object System.Windows.Controls.StackPanel
                $lblStack.Margin = New-Object System.Windows.Thickness(0, 0, 14, 0)
                $lblStack.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                [System.Windows.Controls.Grid]::SetColumn($lblStack, 0)

                $lblTop = New-Object System.Windows.Controls.StackPanel
                $lblTop.Orientation = [System.Windows.Controls.Orientation]::Horizontal
                $lblTitle = New-Object System.Windows.Controls.TextBlock
                $lblTitle.Text = $f.Label
                $lblTitle.Foreground = New-Brush '#F1F5F9'
                $lblTitle.FontWeight = [System.Windows.FontWeights]::SemiBold
                $lblTitle.FontSize = 12.5
                [void]$lblTop.Children.Add($lblTitle)

                $lblKey = New-Object System.Windows.Controls.TextBlock
                $lblKey.Text = "  [$keyName]"
                $lblKey.Foreground = New-Brush '#64748B'
                $lblKey.FontFamily = New-Object System.Windows.Media.FontFamily('Consolas, Microsoft YaHei UI')
                $lblKey.FontSize = 11.5
                $lblKey.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                [void]$lblTop.Children.Add($lblKey)
                [void]$lblStack.Children.Add($lblTop)

                $lblHint = New-Object System.Windows.Controls.TextBlock
                $lblHint.Text = $f.Hint
                $lblHint.Foreground = New-Brush '#94A3B8'
                $lblHint.FontSize = 11.5
                $lblHint.TextWrapping = [System.Windows.TextWrapping]::Wrap
                $lblHint.Margin = New-Object System.Windows.Thickness(0, 2, 0, 0)
                [void]$lblStack.Children.Add($lblHint)
                [void]$row.Children.Add($lblStack)

                # Right interactive control
                $ctrlHost = New-Object System.Windows.Controls.Grid
                $ctrlHost.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                [System.Windows.Controls.Grid]::SetColumn($ctrlHost, 1)

                switch ($f.Type) {
                    'bool' {
                        $chk = New-Object System.Windows.Controls.CheckBox
                        $chk.Content = '已开启'
                        $chk.HorizontalAlignment = [System.Windows.HorizontalAlignment]::Right
                        $chk.Add_Checked({
                            param($s, $e)
                            $s.Content = '已开启'
                            if (-not $Script:SyncingUi) { $Script:IsDirty = $true }
                        })
                        $chk.Add_Unchecked({
                            param($s, $e)
                            $s.Content = '已关闭'
                            if (-not $Script:SyncingUi) { $Script:IsDirty = $true }
                        })
                        [void]$ctrlHost.Children.Add($chk)
                        $Script:ControlMap[$id] = @{ Kind='bool'; Control=$chk; Field=$f }
                    }

                    'enumHex' {
                        $cb = New-Object System.Windows.Controls.ComboBox
                        $cb.HorizontalAlignment = [System.Windows.HorizontalAlignment]::Stretch
                        foreach ($opt in $f.Options) {
                            $cbi = New-Object System.Windows.Controls.ComboBoxItem
                            $cbi.Content = $opt.Label
                            $cbi.Tag = [int]$opt.Value
                            [void]$cb.Items.Add($cbi)
                        }
                        $cb.Add_SelectionChanged({
                            if (-not $Script:SyncingUi) { $Script:IsDirty = $true }
                        })
                        [void]$ctrlHost.Children.Add($cb)
                        $Script:ControlMap[$id] = @{ Kind='enumHex'; Control=$cb; Field=$f }
                    }

                    'hex16' {
                        $tb = New-Object System.Windows.Controls.TextBox
                        $tb.Width = 130
                        $tb.Height = 30
                        $tb.HorizontalAlignment = [System.Windows.HorizontalAlignment]::Right
                        $tb.FontFamily = New-Object System.Windows.Media.FontFamily('Consolas, Microsoft YaHei UI')
                        $tb.Add_TextChanged({
                            if (-not $Script:SyncingUi) { $Script:IsDirty = $true }
                        })
                        [void]$ctrlHost.Children.Add($tb)
                        $Script:ControlMap[$id] = @{ Kind='hex16'; Control=$tb; Field=$f }
                    }

                    { $_ -in @('int', 'float') } {
                        $sg = New-Object System.Windows.Controls.Grid
                        $sc0 = New-Object System.Windows.Controls.ColumnDefinition; $sc0.Width = New-Object System.Windows.GridLength(1, [System.Windows.GridUnitType]::Star)
                        $sc1 = New-Object System.Windows.Controls.ColumnDefinition; $sc1.Width = New-Object System.Windows.GridLength(72)
                        $sc2 = New-Object System.Windows.Controls.ColumnDefinition; $sc2.Width = New-Object System.Windows.GridLength(34)
                        $sg.ColumnDefinitions.Add($sc0)
                        $sg.ColumnDefinitions.Add($sc1)
                        $sg.ColumnDefinitions.Add($sc2)

                        $sl = New-Object System.Windows.Controls.Slider
                        $sl.Minimum = [double]$f.Min
                        $sl.Maximum = [double]$f.Max
                        $sl.TickFrequency = [double]$f.Step
                        $sl.SmallChange = [double]$f.Step
                        $sl.LargeChange = [double]($f.Step * 5)
                        $sl.Margin = New-Object System.Windows.Thickness(0, 0, 10, 0)
                        [System.Windows.Controls.Grid]::SetColumn($sl, 0)

                        $tb = New-Object System.Windows.Controls.TextBox
                        $tb.Height = 28
                        $tb.HorizontalContentAlignment = [System.Windows.HorizontalAlignment]::Right
                        $tb.FontFamily = New-Object System.Windows.Media.FontFamily('Consolas, Microsoft YaHei UI')
                        [System.Windows.Controls.Grid]::SetColumn($tb, 1)

                        $unit = New-Object System.Windows.Controls.TextBlock
                        $unit.Text = $f.Unit
                        $unit.Foreground = New-Brush '#94A3B8'
                        $unit.FontSize = 12
                        $unit.Margin = New-Object System.Windows.Thickness(6, 0, 0, 0)
                        $unit.VerticalAlignment = [System.Windows.VerticalAlignment]::Center
                        [System.Windows.Controls.Grid]::SetColumn($unit, 2)

                        $pairTag = @{
                            Slider  = $sl
                            TextBox = $tb
                            Field   = $f
                            Id      = $id
                        }
                        $sl.Tag = $pairTag
                        $tb.Tag = $pairTag

                        $sl.Add_ValueChanged({
                            param($s, $e)
                            if ($Script:SyncingUi) { return }
                            $tag = $s.Tag
                            $Script:SyncingUi = $true
                            try {
                                if ($tag.Field.Type -eq 'int') {
                                    $v = [int][Math]::Round($s.Value)
                                    $tag.TextBox.Text = $v.ToString($Script:Inv)
                                } else {
                                    $v = [Math]::Round($s.Value, 2)
                                    $tag.TextBox.Text = [string]::Format($Script:Inv, '{0:0.0}', $v)
                                }
                                # Keep GiantThrust CancelStartFrame > BufferStartFrame live
                                if ($tag.Id -eq 'GiantThrust.BufferStartFrame') {
                                    $canMeta = $Script:ControlMap['GiantThrust.CancelStartFrame']
                                    $bVal = [int][Math]::Round($s.Value)
                                    if ([int][Math]::Round($canMeta.Slider.Value) -le $bVal) {
                                        $newCan = [Math]::Min(180, $bVal + 1)
                                        $canMeta.Slider.Value = $newCan
                                        $canMeta.TextBox.Text = $newCan.ToString($Script:Inv)
                                    }
                                } elseif ($tag.Id -eq 'GiantThrust.CancelStartFrame') {
                                    $bufMeta = $Script:ControlMap['GiantThrust.BufferStartFrame']
                                    $bVal = [int][Math]::Round($bufMeta.Slider.Value)
                                    if ([int][Math]::Round($s.Value) -le $bVal) {
                                        $newCan = [Math]::Min(180, $bVal + 1)
                                        $s.Value = $newCan
                                        $tag.TextBox.Text = $newCan.ToString($Script:Inv)
                                    }
                                }
                                $Script:IsDirty = $true
                            } finally {
                                $Script:SyncingUi = $false
                            }
                        })

                        $tb.Add_LostFocus({
                            param($s, $e)
                            if ($Script:SyncingUi) { return }
                            $tag = $s.Tag
                            $Script:SyncingUi = $true
                            try {
                                $parsed = 0.0
                                if ([double]::TryParse($s.Text.Trim(), [System.Globalization.NumberStyles]::Float, $Script:Inv, [ref]$parsed)) {
                                    $clamped = [Math]::Max([double]$tag.Field.Min, [Math]::Min([double]$tag.Field.Max, $parsed))
                                    if ($tag.Field.Type -eq 'int') {
                                        $iv = [int][Math]::Round($clamped)
                                        $tag.Slider.Value = $iv
                                        $s.Text = $iv.ToString($Script:Inv)
                                    } else {
                                        $fv = [Math]::Round($clamped, 2)
                                        $tag.Slider.Value = $fv
                                        $s.Text = [string]::Format($Script:Inv, '{0:0.0}', $fv)
                                    }
                                    $Script:IsDirty = $true
                                } else {
                                    if ($tag.Field.Type -eq 'int') {
                                        $s.Text = ([int][Math]::Round($tag.Slider.Value)).ToString($Script:Inv)
                                    } else {
                                        $s.Text = [string]::Format($Script:Inv, '{0:0.0}', $tag.Slider.Value)
                                    }
                                }
                            } finally {
                                $Script:SyncingUi = $false
                            }
                        })

                        [void]$sg.Children.Add($sl)
                        [void]$sg.Children.Add($tb)
                        [void]$sg.Children.Add($unit)
                        [void]$ctrlHost.Children.Add($sg)

                        $Script:ControlMap[$id] = @{
                            Kind    = $f.Type
                            Control = $sl
                            Slider  = $sl
                            TextBox = $tb
                            Field   = $f
                        }
                    }
                }

                [void]$row.Children.Add($ctrlHost)
                [void]$gStack.Children.Add($row)
                $renderedRows++
                $fi++
            }

            [void]$panel.Children.Add($grpCard)
        }

        [void]$ContentHost.Children.Add($sv)
        $Script:TabPanels += $sv
    }
}

function Load-BestAvailableConfig {
    param([switch]$PreferGameOnly)
    $dir = $Script:Ui.TxtGameDir.Text.Trim()
    $gameIni = if (-not [string]::IsNullOrWhiteSpace($dir)) { Join-Path $dir 'plugins\KatanaCustomSkills.ini' } else { '' }

    if ($gameIni -and [System.IO.File]::Exists($gameIni)) {
        $txt = [System.IO.File]::ReadAllText($gameIni, [System.Text.Encoding]::UTF8)
        $unk = @()
        $cfg = Parse-KatanaIni -Text $txt -UnknownKeys ([ref]$unk)
        Set-ConfigToUi -Cfg $cfg
        $Script:IsDirty = $false
        Set-StatusBar -Message "已从游戏目录加载配置：$gameIni" -Level 'Ok'
        return $true
    }

    if ($PreferGameOnly) {
        Set-StatusBar -Message '游戏目录中尚未找到 plugins\KatanaCustomSkills.ini，请先执行「一键安装」或使用预设。' -Level 'Warn'
        return $false
    }

    $localIni = Get-LocalTemplateIniPath
    if ([System.IO.File]::Exists($localIni)) {
        $txt = [System.IO.File]::ReadAllText($localIni, [System.Text.Encoding]::UTF8)
        $unk = @()
        $cfg = Parse-KatanaIni -Text $txt -UnknownKeys ([ref]$unk)
        Set-ConfigToUi -Cfg $cfg
        $Script:IsDirty = $false
        Set-StatusBar -Message "已加载本地默认配置模板：$localIni" -Level 'Info'
        return $true
    }

    Set-ConfigToUi -Cfg (New-DefaultConfig)
    $Script:IsDirty = $false
    Set-StatusBar -Message '已加载内置作者推荐默认配置。' -Level 'Info'
    return $true
}

function Initialize-MainWindow {
    $reader = New-Object System.Xml.XmlNodeReader($Script:MainXaml)
    $win = [System.Windows.Markup.XamlReader]::Load($reader)

    $Script:Ui = @{
        Window             = $win
        RootSurface        = $win.FindName('RootSurface')
        BadgeInstallStatus = $win.FindName('BadgeInstallStatus')
        TxtInstallStatus   = $win.FindName('TxtInstallStatus')
        TxtGameDir         = $win.FindName('TxtGameDir')
        BtnAutoFind        = $win.FindName('BtnAutoFind')
        BtnBrowseDir       = $win.FindName('BtnBrowseDir')
        BtnBackup          = $win.FindName('BtnBackup')
        BtnInstall         = $win.FindName('BtnInstall')
        BtnUninstall       = $win.FindName('BtnUninstall')
        BtnOpenDir         = $win.FindName('BtnOpenDir')
        TxtGameRunningHint = $win.FindName('TxtGameRunningHint')
        BtnPresetDefault   = $win.FindName('BtnPresetDefault')
        BtnPresetBalanced  = $win.FindName('BtnPresetBalanced')
        BtnPresetStandalone= $win.FindName('BtnPresetStandalone')
        BtnReloadGame      = $win.FindName('BtnReloadGame')
        TxtEnabledCount    = $win.FindName('TxtEnabledCount')
        SidebarStack       = $win.FindName('SidebarStack')
        SkillContentHost   = $win.FindName('SkillContentHost')
        TxtStatusMsg       = $win.FindName('TxtStatusMsg')
        TxtConfigTarget    = $win.FindName('TxtConfigTarget')
        BtnSaveConfig      = $win.FindName('BtnSaveConfig')
    }

    Build-SkillUiPanels -SidebarStack $Script:Ui.SidebarStack -ContentHost $Script:Ui.SkillContentHost
    Select-SkillTab -Index 0

    # Wire Top Bar Events
    $Script:Ui.TxtGameDir.Add_TextChanged({ Update-InstallStatusUi })

    $Script:Ui.BtnAutoFind.Add_Click({
        $found = Invoke-AutoFindNioh3
        if ($found) {
            $Script:Ui.TxtGameDir.Text = $found
            Update-InstallStatusUi
            [void](Load-BestAvailableConfig)
            Set-StatusBar -Message "自动检测到《仁王3》目录：$found" -Level 'Ok'
        } else {
            Set-StatusBar -Message '未能自动检测到《仁王3》，请点击「浏览目录」手动选择 Nioh3.exe 所在文件夹。' -Level 'Warn'
        }
    })

    $Script:Ui.BtnBrowseDir.Add_Click({
        $dlg = New-Object System.Windows.Forms.OpenFileDialog
        $dlg.Title = '请选择《仁王3》游戏目录中的 Nioh3.exe'
        $dlg.Filter = 'Nioh 3 主程序 (Nioh3.exe)|Nioh3.exe|可执行文件 (*.exe)|*.exe'
        $dlg.FileName = 'Nioh3.exe'
        $dlg.CheckFileExists = $true
        $dlg.RestoreDirectory = $true
        if ($dlg.ShowDialog() -eq [System.Windows.Forms.DialogResult]::OK) {
            $picked = [System.IO.Path]::GetDirectoryName($dlg.FileName)
            if ([System.IO.File]::Exists((Join-Path $picked 'Nioh3.exe'))) {
                $Script:Ui.TxtGameDir.Text = $picked
                Update-InstallStatusUi
                [void](Load-BestAvailableConfig)
                Set-StatusBar -Message "已选择游戏目录：$picked" -Level 'Ok'
            } else {
                Set-StatusBar -Message "所选目录未包含 Nioh3.exe：$picked" -Level 'Error'
            }
        }
    })

    $Script:Ui.BtnBackup.Add_Click({
        if (-not [System.IO.File]::Exists($Script:BackupScript)) {
            [System.Windows.MessageBox]::Show("未找到存档备份脚本：$($Script:BackupScript)", '备份存档失败', 'OK', 'Error') | Out-Null
            return
        }
        Set-StatusBar -Message '正在备份《仁王3》本地存档，请稍候...' -Level 'Info'
        $Script:Ui.Window.Cursor = [System.Windows.Input.Cursors]::Wait
        try {
            $res = Invoke-BackupCaptured
        } finally {
            $Script:Ui.Window.Cursor = $null
        }
        if ($res.ExitCode -eq 0) {
            $msg = if ($res.StdOut) { $res.StdOut } else { '存档备份已完成。' }
            Set-StatusBar -Message "存档备份成功：$msg" -Level 'Ok'
            [System.Windows.MessageBox]::Show("存档备份成功！`r`n`r`n$msg", '备份存档完成', 'OK', 'Information') | Out-Null
        } else {
            $err = if ($res.StdErr) { $res.StdErr } elseif ($res.StdOut) { $res.StdOut } else { '未检测到存档目录或备份失败。' }
            Set-StatusBar -Message "存档备份失败：$err" -Level 'Error'
            [System.Windows.MessageBox]::Show("存档备份失败：`r`n$err", '备份存档失败', 'OK', 'Warning') | Out-Null
        }
    })

    $Script:Ui.BtnInstall.Add_Click({
        $dir = $Script:Ui.TxtGameDir.Text.Trim()
        if ([string]::IsNullOrWhiteSpace($dir) -or -not [System.IO.File]::Exists((Join-Path $dir 'Nioh3.exe'))) {
            Set-StatusBar -Message '请先选择有效的《仁王3》游戏目录（包含 Nioh3.exe）。' -Level 'Warn'
            [System.Windows.MessageBox]::Show('请先通过「自动查找」或「浏览目录」定位包含 Nioh3.exe 的游戏目录。', '未定位游戏目录', 'OK', 'Warning') | Out-Null
            return
        }
        $batRelease = Join-Path $Script:AppRoot '一键安装.bat'
        $batDev     = Join-Path $Script:AppRoot 'install_mod.bat'
        $batPath = if ([System.IO.File]::Exists($batRelease)) { $batRelease } elseif ([System.IO.File]::Exists($batDev)) { $batDev } else { '' }
        if (-not $batPath) {
            Set-StatusBar -Message '未找到安装脚本（一键安装.bat / install_mod.bat）。' -Level 'Error'
            return
        }

        Set-StatusBar -Message '正在安装 / 更新插件文件...' -Level 'Info'
        $Script:Ui.Window.Cursor = [System.Windows.Input.Cursors]::Wait
        try {
            $res = Invoke-BatchScriptCaptured -BatchPath $batPath -Arguments "--no-pause `"$dir`""
        } finally {
            $Script:Ui.Window.Cursor = $null
        }
        Update-InstallStatusUi
        if ($res.ExitCode -eq 0) {
            if (-not $Script:IsDirty) { [void](Load-BestAvailableConfig) }
            $extra = if (Test-Nioh3Running) { '（检测到游戏正在运行，请重启《仁王3》生效）' } else { '' }
            $dirtyTip = if ($Script:IsDirty) { ' 如需应用当前界面中的未保存改动，请点击右下角「保存配置」。' } else { '' }
            Set-StatusBar -Message "安装 / 更新成功！$extra$dirtyTip" -Level 'Ok'
            [System.Windows.MessageBox]::Show("插件安装 / 更新成功！$extra`r`n`r`n$($res.StdOut)", '安装完成', 'OK', 'Information') | Out-Null
        } else {
            $err = if ($res.StdOut) { $res.StdOut } else { $res.StdErr }
            Set-StatusBar -Message '安装失败，请查看弹窗日志详情。' -Level 'Error'
            [System.Windows.MessageBox]::Show("安装失败（退出码 $($res.ExitCode)）：`r`n`r`n$err", '安装失败', 'OK', 'Error') | Out-Null
        }
    })

    $Script:Ui.BtnUninstall.Add_Click({
        $dir = $Script:Ui.TxtGameDir.Text.Trim()
        if ([string]::IsNullOrWhiteSpace($dir) -or -not [System.IO.File]::Exists((Join-Path $dir 'Nioh3.exe'))) {
            Set-StatusBar -Message '请先选择有效的《仁王3》游戏目录（包含 Nioh3.exe）。' -Level 'Warn'
            return
        }
        $confirm = [System.Windows.MessageBox]::Show(
            "确定要从以下目录卸载太刀自定义武技插件并还原第三方 dinput8.dll 备份吗？`r`n`r`n$dir",
            '确认卸载还原',
            'YesNo',
            'Question'
        )
        if ($confirm -ne [System.Windows.MessageBoxResult]::Yes) { return }

        $batRelease = Join-Path $Script:AppRoot '一键卸载还原.bat'
        $batDev     = Join-Path $Script:AppRoot 'uninstall_mod.bat'
        $batPath = if ([System.IO.File]::Exists($batRelease)) { $batRelease } elseif ([System.IO.File]::Exists($batDev)) { $batDev } else { '' }
        if (-not $batPath) {
            Set-StatusBar -Message '未找到卸载脚本（一键卸载还原.bat / uninstall_mod.bat）。' -Level 'Error'
            return
        }

        Set-StatusBar -Message '正在卸载并还原游戏目录...' -Level 'Info'
        $Script:Ui.Window.Cursor = [System.Windows.Input.Cursors]::Wait
        try {
            $res = Invoke-BatchScriptCaptured -BatchPath $batPath -Arguments "--no-pause `"$dir`""
        } finally {
            $Script:Ui.Window.Cursor = $null
        }
        Update-InstallStatusUi
        if ($res.ExitCode -eq 0) {
            Set-StatusBar -Message '已彻底卸载本 Mod 并完成还原。' -Level 'Ok'
            [System.Windows.MessageBox]::Show("卸载还原成功！`r`n`r`n$($res.StdOut)", '卸载完成', 'OK', 'Information') | Out-Null
        } else {
            $err = if ($res.StdOut) { $res.StdOut } else { $res.StdErr }
            Set-StatusBar -Message '卸载失败，请先关闭《仁王3》后重试。' -Level 'Error'
            [System.Windows.MessageBox]::Show("卸载失败（退出码 $($res.ExitCode)）：`r`n`r`n$err", '卸载失败', 'OK', 'Error') | Out-Null
        }
    })

    $Script:Ui.BtnOpenDir.Add_Click({
        $dir = $Script:Ui.TxtGameDir.Text.Trim()
        $pluginsDir = if (-not [string]::IsNullOrWhiteSpace($dir)) { Join-Path $dir 'plugins' } else { '' }
        if ($pluginsDir -and [System.IO.Directory]::Exists($pluginsDir)) {
            Start-Process explorer.exe -ArgumentList "`"$pluginsDir`""
        } elseif ($dir -and [System.IO.Directory]::Exists($dir)) {
            Start-Process explorer.exe -ArgumentList "`"$dir`""
        } else {
            Set-StatusBar -Message '当前尚未定位有效的游戏目录，无法打开文件夹。' -Level 'Warn'
        }
    })

    # Wire Preset Events
    $Script:Ui.BtnPresetDefault.Add_Click({
        Set-ConfigToUi -Cfg (New-PresetConfig -Preset 'Default')
        $Script:IsDirty = $true
        Set-StatusBar -Message '已切换预设：【作者推荐 (默认全开)】— 点击右下角「保存配置」写入生效。' -Level 'Info'
    })
    $Script:Ui.BtnPresetBalanced.Add_Click({
        Set-ConfigToUi -Cfg (New-PresetConfig -Preset 'Balanced')
        $Script:IsDirty = $true
        Set-StatusBar -Message '已切换预设：【原版平衡向】— 已调低天风/龙闪/一字斩/紫雷/泽雾倍率与范围，请点击保存。' -Level 'Info'
    })
    $Script:Ui.BtnPresetStandalone.Add_Click({
        Set-ConfigToUi -Cfg (New-PresetConfig -Preset 'StandaloneOnly')
        $Script:IsDirty = $true
        Set-StatusBar -Message '已切换预设：【仅开 5 个独立新武技】— 已关闭三项原版武技改版，请点击保存。' -Level 'Info'
    })
    $Script:Ui.BtnReloadGame.Add_Click({
        [void](Load-BestAvailableConfig -PreferGameOnly)
    })

    # Wire Save Config Button
    $Script:Ui.BtnSaveConfig.Add_Click({
        $cfg = Get-ConfigFromUi
        # Reflect any clamped values cleanly back into the UI
        Set-ConfigToUi -Cfg $cfg
        $iniText = Format-KatanaIni -Cfg $cfg

        $dir = $Script:Ui.TxtGameDir.Text.Trim()
        $hasExe = (-not [string]::IsNullOrWhiteSpace($dir)) -and [System.IO.File]::Exists((Join-Path $dir 'Nioh3.exe'))
        $gameIniPath = if ($hasExe) { Join-Path $dir 'plugins\KatanaCustomSkills.ini' } else { '' }
        $isInstalledOrHasIni = $hasExe -and ((Test-ModInstalled -Dir $dir) -or [System.IO.File]::Exists($gameIniPath))

        $targetPath = ''
        if ($isInstalledOrHasIni) {
            $targetPath = $gameIniPath
        } else {
            $localIni = Get-LocalTemplateIniPath
            $ans = [System.Windows.MessageBox]::Show(
                "检测到插件尚未安装到游戏目录。`r`n是否将当前配置保存到本地模板文件，以便稍后点击「一键安装 / 更新」时自动带入？`r`n`r`n目标路径：$localIni",
                '保存到本地模板',
                'YesNo',
                'Question'
            )
            if ($ans -ne [System.Windows.MessageBoxResult]::Yes) {
                Set-StatusBar -Message '已取消保存。可先点击上方「一键安装 / 更新」后再保存配置。' -Level 'Warn'
                return
            }
            $targetPath = $localIni
        }

        try {
            $parentDir = [System.IO.Path]::GetDirectoryName($targetPath)
            if (-not [System.IO.Directory]::Exists($parentDir)) {
                [void][System.IO.Directory]::CreateDirectory($parentDir)
            }
            [System.IO.File]::WriteAllText($targetPath, $iniText, $Script:Utf8NoBom)
            $Script:IsDirty = $false
            Update-InstallStatusUi

            if (Test-Nioh3Running) {
                Set-StatusBar -Message "配置已保存至 $targetPath — 检测到《仁王3》正在运行，请重启游戏使新配置生效！" -Level 'Warn'
                [System.Windows.MessageBox]::Show(
                    "配置已成功保存至：`r`n$targetPath`r`n`r`n⚠️ 检测到《仁王3》当前正在运行，请重启游戏以加载最新配置。",
                    '配置已保存（需重启游戏）',
                    'OK',
                    'Information'
                ) | Out-Null
            } else {
                Set-StatusBar -Message "配置已保存至 $targetPath（下次启动《仁王3》时生效）。" -Level 'Ok'
            }
        } catch {
            Set-StatusBar -Message "保存配置失败：$($_.Exception.Message)" -Level 'Error'
            [System.Windows.MessageBox]::Show("保存配置失败：`r`n$($_.Exception.Message)", '保存失败', 'OK', 'Error') | Out-Null
        }
    })

    # Initial Game Directory & Config Load
    $initialDir = ''
    if (-not [string]::IsNullOrWhiteSpace($GameDir) -and [System.IO.File]::Exists((Join-Path $GameDir 'Nioh3.exe'))) {
        $initialDir = [System.IO.Path]::GetFullPath($GameDir).TrimEnd('\')
    } elseif (-not $SelfTest -and [string]::IsNullOrWhiteSpace($ScreenshotPath)) {
        $initialDir = Invoke-AutoFindNioh3
    } else {
        $initialDir = Invoke-AutoFindNioh3
    }

    if ($initialDir) {
        $Script:Ui.TxtGameDir.Text = $initialDir
    }
    Update-InstallStatusUi
    [void](Load-BestAvailableConfig)
    return $win
}

# ==============================================================================
# Automated Self-Test (-SelfTest)
# ==============================================================================
function Invoke-SelfTest {
    $errors = New-Object 'System.Collections.Generic.List[string]'
    $win = Initialize-MainWindow

    # 1. Verify all 8 skill tabs & all 77 controls were created
    if ($Script:TabPanels.Count -ne 8) {
        $errors.Add("Expected 8 skill tabs, got $($Script:TabPanels.Count)")
    }
    if ($Script:ControlMap.Count -ne 77) {
        $errors.Add("Expected 77 bound controls, got $($Script:ControlMap.Count)")
    }

    # 2. Verify preset switching & exact values
    Set-ConfigToUi -Cfg (New-PresetConfig -Preset 'Balanced')
    $bal = Get-ConfigFromUi
    $balChecks = @(
        @{ Path='TenpuFast.FinalWaveRadiusMeters';  Val=$bal['TenpuFast']['FinalWaveRadiusMeters'];  Exp=9.0 }
        @{ Path='TenpuFast.StartupSpeedPct';        Val=$bal['TenpuFast']['StartupSpeedPct'];        Exp=180 }
        @{ Path='DragonFlash.SlashRadiusMeters';    Val=$bal['DragonFlash']['SlashRadiusMeters'];    Exp=3.5 }
        @{ Path='DragonFlash.ExtraSlashVfxPerWave'; Val=$bal['DragonFlash']['ExtraSlashVfxPerWave']; Exp=2 }
        @{ Path='AshinaIchimonji.Hit1HpMv';         Val=$bal['AshinaIchimonji']['Hit1HpMv'];         Exp=55 }
        @{ Path='AshinaIchimonji.Hit1KiMv';         Val=$bal['AshinaIchimonji']['Hit1KiMv'];         Exp=26 }
        @{ Path='AshinaIchimonji.Hit2HpMv';         Val=$bal['AshinaIchimonji']['Hit2HpMv'];         Exp=120 }
        @{ Path='AshinaIchimonji.Hit2KiMv';         Val=$bal['AshinaIchimonji']['Hit2KiMv'];         Exp=56 }
        @{ Path='PurpleThunder.BoltHpMv';           Val=$bal['PurpleThunder']['BoltHpMv'];           Exp=45 }
        @{ Path='SawagiriDash.FinishRadiusCm';      Val=$bal['SawagiriDash']['FinishRadiusCm'];      Exp=450 }
    )
    foreach ($chk in $balChecks) {
        if ($chk.Val -ne $chk.Exp) {
            $errors.Add("Balanced preset mismatch at $($chk.Path): got $($chk.Val), expected $($chk.Exp)")
        }
    }

    Set-ConfigToUi -Cfg (New-PresetConfig -Preset 'StandaloneOnly')
    $st = Get-ConfigFromUi
    if ($st['Shihogiri']['Enabled'] -or $st['GiantThrust']['Enabled'] -or $st['TenpuFast']['Enabled']) {
        $errors.Add('StandaloneOnly preset failed to disable Shihogiri/GiantThrust/TenpuFast')
    }
    foreach ($s in @('DragonFlash', 'AshinaIchimonji', 'GodaiRinten', 'PurpleThunder', 'SawagiriDash')) {
        if (-not $st[$s]['Enabled']) {
            $errors.Add("StandaloneOnly preset failed to enable $s")
        }
    }

    # 3. Verify clamping & dependent CancelStartFrame > BufferStartFrame rule
    $edgeIni = @"
[GiantThrust]
CancelStartFrame=15
BufferStartFrame=30
[TenpuFast]
FinalWaveRadiusMeters=99.9
StartupSpeedPct=-5
[DragonFlash]
BehindDistanceMeters=0.1
"@
    $edgeUnk = @()
    $edgeCfg = Parse-KatanaIni -Text $edgeIni -UnknownKeys ([ref]$edgeUnk)
    if ($edgeCfg['GiantThrust']['BufferStartFrame'] -ne 30 -or $edgeCfg['GiantThrust']['CancelStartFrame'] -ne 31) {
        $errors.Add("Dependent clamp failed: Buffer=$($edgeCfg['GiantThrust']['BufferStartFrame']), Cancel=$($edgeCfg['GiantThrust']['CancelStartFrame'])")
    }
    if ($edgeCfg['TenpuFast']['FinalWaveRadiusMeters'] -ne 24.0 -or $edgeCfg['TenpuFast']['StartupSpeedPct'] -ne 60) {
        $errors.Add("TenpuFast clamp failed: Radius=$($edgeCfg['TenpuFast']['FinalWaveRadiusMeters']), Speed=$($edgeCfg['TenpuFast']['StartupSpeedPct'])")
    }
    if ($edgeCfg['DragonFlash']['BehindDistanceMeters'] -ne 0.8) {
        $errors.Add("DragonFlash clamp failed: Behind=$($edgeCfg['DragonFlash']['BehindDistanceMeters'])")
    }

    # 4. Verify full round-trip against plugin/KatanaCustomSkills.ini (or mod_files fallback)
    $iniPath = Join-Path $Script:AppRoot 'plugin\KatanaCustomSkills.ini'
    if (-not [System.IO.File]::Exists($iniPath)) {
        $iniPath = Join-Path $Script:AppRoot 'mod_files\plugins\KatanaCustomSkills.ini'
    }
    if (-not [System.IO.File]::Exists($iniPath)) {
        $errors.Add("Reference KatanaCustomSkills.ini not found at $iniPath")
    } else {
        $rawText = [System.IO.File]::ReadAllText($iniPath, [System.Text.Encoding]::UTF8)
        $unk1 = @()
        $parsed1 = Parse-KatanaIni -Text $rawText -UnknownKeys ([ref]$unk1)
        if ($unk1.Count -gt 0) {
            $errors.Add("Unknown keys in reference INI: $($unk1 -join ', ')")
        }

        # Verify every key in the reference INI matches Default config, round-trips via UI & Format-KatanaIni
        $defaults = New-DefaultConfig
        Set-ConfigToUi -Cfg $parsed1
        $fromUi = Get-ConfigFromUi
        $serialized = Format-KatanaIni -Cfg $fromUi
        $unk2 = @()
        $parsed2 = Parse-KatanaIni -Text $serialized -UnknownKeys ([ref]$unk2)
        if ($unk2.Count -gt 0) {
            $errors.Add("Unknown keys after serialization: $($unk2 -join ', ')")
        }

        $checkedCount = 0
        foreach ($item in $Script:AllFields) {
            $sec = $item.Section
            $k = $item.Field.Key
            $vDef = $defaults[$sec][$k]
            $v1   = $parsed1[$sec][$k]
            $vUi  = $fromUi[$sec][$k]
            $v2   = $parsed2[$sec][$k]
            if ($v1 -ne $vDef) {
                $errors.Add("Reference INI default mismatch at $sec.$k : INI=$v1 vs Schema=$vDef")
            }
            if ($vUi -ne $v1 -or $v2 -ne $v1) {
                $errors.Add("Round-trip mismatch at $sec.$k : orig=$v1 ui=$vUi reparse=$v2")
            }
            $checkedCount++
        }

        # Also count actual non-comment key=value lines in reference INI to prove 100% coverage
        $refKeyCount = 0
        foreach ($ln in ($rawText -split "\r?\n")) {
            $clean = ($ln -split '[;#]', 2)[0].Trim()
            if ($clean -match '^[^\[\]]+=.+$') { $refKeyCount++ }
        }
        if ($refKeyCount -ne $checkedCount) {
            $errors.Add("Key count mismatch: reference INI has $refKeyCount keys, GUI schema checked $checkedCount keys")
        }
    }

    $win.Close()

    if ($errors.Count -gt 0) {
        foreach ($err in $errors) {
            [Console]::Error.WriteLine("[FAIL] $err")
        }
        exit 1
    }

    [Console]::Out.WriteLine("[OK] KatanaConfigGUI SelfTest passed: 8 skill tabs, 77/77 INI keys verified, 3 presets & clamping & round-trip OK.")
    exit 0
}

# ==============================================================================
# Automated Screenshot Capture (-ScreenshotPath)
# ==============================================================================
function Invoke-ScreenshotCapture {
    param([string]$OutPath)
    $win = Initialize-MainWindow
    # Select tab 3 ("龙闪") or keep tab 0? Tab 3 showcases stances, checkboxes, int sliders, float sliders & rich header!
    # Wait: let's show Tab 3 ("龙闪") or Tab 5 ("五大轮转") which has dropdown + stances + checkboxes + sliders!
    # Let's show Tab 5 ("五大轮转") or Tab 0 ("四方斩·三段直放"): Tab 5 literally showcases EVERY widget type at once (ComboBox, CheckBox, Slider, TextBox, Badge, Sidebar)!
    # Actually let's check: users also love seeing Tab 0 or Tab 5. Let's pick Tab 5 ("五大轮转") — or Tab 3 ("龙闪")?
    # Tab 5 ("五大轮转") fits comfortably without needing scrolling AND shows dropdown, stance checkboxes, auto-unlock checkbox, sliders, and all 8 sidebar items!
    Select-SkillTab -Index 5

    $win.WindowStartupLocation = [System.Windows.WindowStartupLocation]::Manual
    $win.Left = -20000
    $win.Top = 0
    $win.ShowInTaskbar = $false
    $win.Show()

    # Pump WPF layout & render pipeline so all styles, text, and sliders render cleanly
    $frame = New-Object System.Windows.Threading.DispatcherFrame
    [void]$win.Dispatcher.BeginInvoke(
        [System.Windows.Threading.DispatcherPriority]::ApplicationIdle,
        [System.Action]{ param() $frame.Continue = $false }
    )
    [System.Windows.Threading.Dispatcher]::PushFrame($frame)
    $win.UpdateLayout()

    $target = $Script:Ui.RootSurface
    $w = [int][Math]::Ceiling($target.ActualWidth)
    $h = [int][Math]::Ceiling($target.ActualHeight)
    if ($w -le 0 -or $h -le 0) {
        $w = 1140
        $h = 780
        $target.Measure((New-Object System.Windows.Size($w, $h)))
        $target.Arrange((New-Object System.Windows.Rect(0, 0, $w, $h)))
        $target.UpdateLayout()
    }

    $rtb = New-Object System.Windows.Media.Imaging.RenderTargetBitmap(
        $w, $h, 96, 96, [System.Windows.Media.PixelFormats]::Pbgra32
    )
    $rtb.Render($target)

    $fullOut = [System.IO.Path]::GetFullPath($OutPath)
    $parent = [System.IO.Path]::GetDirectoryName($fullOut)
    if ($parent -and -not [System.IO.Directory]::Exists($parent)) {
        [void][System.IO.Directory]::CreateDirectory($parent)
    }

    $encoder = New-Object System.Windows.Media.Imaging.PngBitmapEncoder
    $encoder.Frames.Add([System.Windows.Media.Imaging.BitmapFrame]::Create($rtb))
    $fs = [System.IO.File]::Open($fullOut, [System.IO.FileMode]::Create, [System.IO.FileAccess]::Write)
    try {
        $encoder.Save($fs)
    } finally {
        $fs.Dispose()
    }

    $win.Close()
    [Console]::Out.WriteLine("[OK] Saved GUI screenshot ($($w)x$($h)) to: $fullOut")
    exit 0
}

# ==============================================================================
# Entry Point
# ==============================================================================
try {
    if ($SelfTest) {
        Invoke-SelfTest
    } elseif (-not [string]::IsNullOrWhiteSpace($ScreenshotPath)) {
        Invoke-ScreenshotCapture -OutPath $ScreenshotPath
    } else {
        $window = Initialize-MainWindow
        [void]$window.ShowDialog()
        exit 0
    }
} catch {
    [Console]::Error.WriteLine("[FAIL] KatanaConfigGUI error: $($_.Exception.Message)")
    [Console]::Error.WriteLine($_.ScriptStackTrace)
    exit 1
}
