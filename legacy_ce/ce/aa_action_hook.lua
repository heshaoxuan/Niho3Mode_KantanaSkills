-- Offline x64 action writer. Only the selected player's component can consume input.
local Hook = {}
Hook.__index = Hook
local symbol = "katana_hook_ctrl"
local regs = {rax="eax", rbx="ebx", rcx="ecx", rdx="edx", rsi="esi", rdi="edi", rbp="ebp"}
for i = 8, 15 do regs["r" .. i] = "r" .. i .. "d" end

function Hook.new()
  return setmetatable({}, Hook)
end

function Hook:allocate(base)
  assert(targetIs64Bit() and base and base > 0, "需要 64 位游戏进程")
  local addr = allocateMemory(256, base)
  assert(addr and addr > 0, "无法分配控制块")
  self.ctrl = addr
  registerSymbol("katana_hook_ctrl", addr, true)
  assert(getAddressSafe(symbol) == addr, "控制块注册失败")
  -- Freshly allocated pages are zero-filled. Empty carriers must be negative.
  for i = 0, 7 do self:write(0x30 + 4*i, -1) end
end

function Hook:write(offset, value)
  if not self.ctrl then return false end
  local put = (offset == 0x08 or offset == 0x28) and writeQword or writeInteger
  assert(put(self.ctrl + offset, value), "控制块写入失败")
  return true
end

function Hook:read(offset)
  if not self.ctrl then return nil end
  local get = (offset == 0x08 or offset == 0x28) and readQword or readInteger
  return get(self.ctrl + offset)
end

function Hook:configure(cfg, player, target)
  local ids, skills = cfg.action_ids, cfg.skills
  self:write(0x04, skills.shihogiri_direct.enabled and 1 or 0)
  self:write(0x08, player or 0)
  self:write(0x10, ids.shihogiri_slash)
  self:write(0x14, skills.giant_thrust.enabled and 1 or 0)
  self:write(0x18, ids.swallow_wing_2)
  self:write(0x1C, target)
  for i, name in ipairs({"high","mid","low"}) do
    self:write(0x30 + 4*(i-1), ids["carrier_" .. name .. "_lb_x"])
  end
end

local function writerAddress(p, base, size)
  if p.action_writer_addr ~= "" then return getAddressSafe(p.action_writer_addr) end
  assert(p.action_writer_aob:find("%x%x") and not p.action_writer_aob:find("[^%x%s?*]"), "请检查 AOB")
  local hits = assert(AOBScan(p.action_writer_aob, "+X"), "动作写入点 AOB 无匹配")
  local addr, count = nil, 0
  for i = 0, hits.Count - 1 do
    local n = tonumber(hits[i], 16)
    if n and n >= base and n < base + size then addr, count = n, count + 1 end
  end
  hits.destroy()
  assert(count == 1, "游戏模块内 AOB 匹配数应为 1，实际 " .. count)
  return addr
end

local function hex(bytes)
  local out = {}
  for i,v in ipairs(bytes) do out[i] = ("%02X"):format(v) end
  return table.concat(out, " ")
end

local function verifySite(addr, expected)
  local compact = expected:gsub("%s", ""):upper()
  assert(compact:match("^%x+$") and #compact % 2 == 0 and #compact >= 10 and #compact <= 64,
         "orig_insn_bytes 需要 5~32 字节完整原指令，不能有通配符")
  local len = #compact // 2
  local original = assert(readBytes(addr, len, true), "读原指令失败")
  assert(hex(original):gsub(" ", "") == compact, "原指令不匹配，已拒绝安装")
  local replay, at = {}, addr
  while at < addr + len do
    local size = getInstructionSize(at)
    assert(size and size > 0 and at + size <= addr + len, "补丁边界截断了指令")
    -- CE pushes special, opcode, bytes and address, in that order.
    local _,op = splitDisassembledString(disassemble(at))
    local mnemonic = op:lower():match("^%s*(%w+)")
    assert(mnemonic and not mnemonic:find("^j") and not mnemonic:find("^loop") and
           not mnemonic:find("call") and not mnemonic:find("ret") and mnemonic ~= "int3",
           "原指令含跳转、调用或返回，请另选直线写入点")
    -- CE reassembles each instruction at its new IP (including RIP-relative data).
    replay[#replay+1] = ("reassemble(%X)"):format(at)
    at = at + size
  end
  return original, table.concat(replay, "\n")
end

local function assembleBody(p, cave, resume, replay)
  local comp, act = p.comp_reg:lower(), p.action_reg:lower()
  local ok = false
  for r64, r32 in pairs(regs) do if act == r32 and r64 ~= comp then ok = true end end
  assert(regs[comp] and ok, "需要互不重叠的 64 位组件寄存器和 32 位动作寄存器")
  local checks = {}
  for i = 0, 7 do
    checks[#checks+1] = ("cmp %s,[katana_hook_ctrl+%X]\nje kd_slash"):format(act, 0x30 + i*4)
  end
  local code = ([[
label(kd_orig)
label(kd_carrier)
label(kd_pending)
label(kd_thrust)
label(kd_slash)
label(kd_count)
%X:
pushfq
cmp @comp,[katana_hook_ctrl+08]
jne kd_orig
test @comp,@comp
jz kd_orig
mov [katana_hook_ctrl+20],@act
cmp dword ptr [katana_hook_ctrl+00],1
jne kd_orig
cmp dword ptr [katana_hook_ctrl+24],0
jle kd_carrier
cmp dword ptr [katana_hook_ctrl+50],1
jne kd_thrust
cmp dword ptr [katana_hook_ctrl+04],1
jne kd_orig
jmp kd_pending
kd_thrust:
cmp dword ptr [katana_hook_ctrl+14],1
jne kd_orig
kd_pending:
mov @act,[katana_hook_ctrl+24]
jmp kd_count
kd_carrier:
cmp dword ptr [katana_hook_ctrl+50],1
jne kd_orig
test @act,@act
js kd_orig
%s
jmp kd_orig
kd_slash:
cmp dword ptr [katana_hook_ctrl+04],1
jne kd_orig
cmp dword ptr [katana_hook_ctrl+10],0
jle kd_orig
mov @act,[katana_hook_ctrl+10]
kd_count:
mov dword ptr [katana_hook_ctrl+24],0
mov dword ptr [katana_hook_ctrl+50],0
lock inc qword ptr [katana_hook_ctrl+28]
kd_orig:
popfq
%s
jmp %X
]]):format(cave, table.concat(checks, "\n"), replay, resume)
  return (code:gsub("@comp", comp):gsub("@act", act))
end

local function patch(addr, expected, bytes)
  local script = ("assert(%X,%s)\n%X:\ndb %s"):format(addr, hex(expected), addr, hex(bytes))
  pause()
  local ran, ok, info = pcall(autoAssemble, script)
  unpause()
  assert(ran and ok, "指令校验或写入失败 " .. tostring(info or ok))
  assert(hex(readBytes(addr, #bytes, true) or {}) == hex(bytes), "补丁回读失败")
end

function Hook:install(p, base)
  assert(self.ctrl and not self.cave and (self:read(0x08) or 0) > 0, "尚未绑定玩家组件或已有钩子")
  local size = assert(getModuleSize("nioh3.exe"), "找不到游戏模块")
  local targetAddr = writerAddress(p, base, size)
  assert(targetAddr and targetAddr >= base and targetAddr + 32 <= base + size, "写入点不在游戏模块中")
  local original, replay = verifySite(targetAddr, p.orig_insn_bytes)
  local caveAddr = allocateMemory(4096, targetAddr)
  assert(caveAddr and caveAddr > 0, "无法分配代码洞")
  self.cave = caveAddr
  local ok, err = pcall(function()
    assert(math.abs(caveAddr - targetAddr) < 0x7FFF0000 and
           math.abs(caveAddr - self.ctrl) < 0x7FFF0000, "超出 x64 rel32 安全距离")
    local body = assembleBody(p, caveAddr, targetAddr + #original, replay)
    local built, detail = autoAssemble(body)
    assert(built, "汇编失败 " .. tostring(detail))
    local bytes = {0xE9}
    local delta = caveAddr - targetAddr - 5
    for i = 0, 3 do bytes[#bytes+1] = (delta >> (8*i)) & 255 end
    while #bytes < #original do bytes[#bytes+1] = 0x90 end
    self.original, self.patchBytes = original, bytes
    self.site = targetAddr
    patch(targetAddr, original, bytes)
  end)
  if not ok then
    if not self.site or hex(readBytes(targetAddr, #original, true) or {}) == hex(original) then
      deAlloc(caveAddr)
      self.cave, self.site = nil, nil
    end
    error(err)
  end
end

function Hook:uninstall()
  if self.ctrl then self:write(0x00, 0) end
  if self.site then
    -- Never replace a patch belonging to another table.
    patch(self.site, self.patchBytes, self.original)
    self.site = nil
    sleep(30)
  end
  if self.cave then deAlloc(self.cave) self.cave = nil end
end

function Hook:release(attached)
  if attached then self:uninstall() end
  if self.ctrl then
    unregisterSymbol(symbol)
    if attached then deAlloc(self.ctrl) end
    self.ctrl = nil
  end
end

return Hook
