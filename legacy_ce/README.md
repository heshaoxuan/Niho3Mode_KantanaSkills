# 早期 Phase 1 Cheat Engine 原型归档 / Legacy Phase 1 Cheat Engine Archive

> **⚠️ 致普通玩家 / Notice for Players**
>
> 本目录仅保留本项目最早期的 **Phase 1 Cheat Engine (CE) 调试原型**，供历史归档与逆向技术参考，**不再维护**。
>
> **普通玩家请勿使用本目录中的文件！** 请直接返回仓库根目录查看 [README.md](../README.md)，或前往 GitHub Releases 下载**零 Cheat Engine 依赖的原生 DLL 插件版**（支持图形化一键安装与可视化配置）。
>
> This directory archives the early **Phase 1 Cheat Engine (CE) prototype** for historical and technical reference only. It is **no longer actively maintained**.
>
> **Regular players should NOT use these files.** Please return to the repository root [README.md](../README.md) or download the **zero-CE native DLL plugin release** from GitHub Releases (with one-click installation and visual GUI configuration).

---

## 归档内容 / Archived Contents

| 路径 / Path | 说明 / Description |
| --- | --- |
| `Nioh3_Katana_Skills.CT` | 早期 Cheat Engine 表格入口（含监控条目与 Lua 启动引导） / Legacy CE table entry with watches and Lua bootstrap |
| `ce/` | Phase 1 Lua 原型脚本（XInput 轮询、内存探查、动作重定向钩子与 CE 窗体） / Phase 1 Lua prototype scripts (XInput polling, memory probe, action redirect hook, CE form) |
| `config/` | 早期 JSON 默认配置模板（`katana_skills.default.json`） / Legacy JSON default configuration template |
| `DOJO_GUIDE.md` | 早期修炼场 CE 手动扫描与测试指南 / Legacy dojo scanning and testing guide for CE |

## 逻辑自检 / Offline Logic Validation

仓库根目录的 `tests/validate_all.py` 与 `tests/test_katana_logic.lua` 仍保留对本归档脚本的离线结构与逻辑回归校验，可在仓库根目录执行：

```bash
python tests/validate_all.py
```
