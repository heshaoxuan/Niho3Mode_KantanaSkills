if _G.Nioh3KatanaWorkbench then
  pcall(function() _G.Nioh3KatanaWorkbench:shutdown() end)
  _G.Nioh3KatanaWorkbench = nil
end

local root = assert(_G.NIOH3_KATANA_ROOT, "请从 Nioh3_Katana_Skills.CT 启动")
local function module(name) return dofile(root .. "ce\\" .. name .. ".lua") end
local json = module("json_minimal")
local XInputPoller = module("input_xinput")
local Hook = module("aa_action_hook")
local Probe = module("katana_probe")
local Engine = module("katana_skills_mod")
local UI = module("katana_ui")

local configPath = root .. "config\\katana_skills.json"
local function writeConfig(text)
  local file = assert(io.open(configPath, "wb"))
  local ok, msg = file:write(text)
  assert(file:close())
  assert(ok, msg)
end
local function loadConfig()
  local f, msg, code = io.open(configPath, "rb")
  if not f then
    assert(code == 2, msg)
    f = assert(io.open(root .. "config\\katana_skills.default.json", "rb"))
    local data = f:read("*a")
    f:close()
    writeConfig(data)
    return json.decode(data)
  end
  local data = f:read("*a")
  f:close()
  return json.decode(data)
end

local cfg = loadConfig()
local p = cfg.pointers
local app = {config = cfg, root = root, hook = Hook.new(), slots = {}, messages = {},
             keys = {LB = 0x10, X = 0x01, Y = 0x02}}
local hook = app.hook

function app:log(text)
  local line = os.date("%H:%M:%S  ") .. tostring(text)
  if self.ui then self.ui:log(line) else self.messages[#self.messages+1] = line end
end

function app:save()
  writeConfig(json.encode(cfg, true) .. "\n")
  self:log("已保存 config\\katana_skills.json")
end

function app:attached()
  return self.pid ~= nil and self.pid == getOpenedProcessID() and hook.ctrl ~= nil
end

local function address(expression)
  if not expression or expression == "" then return nil end
  local n = type(expression) == "number" and expression or getAddressSafe(expression)
  if n and n >= 0x10000 and n < 0x800000000000 then return n end
end

local function field(offset)
  if app:attached() and app.component and offset >= 0 then return app.component + offset end
end

local function readField(offset, read)
  local a = field(offset)
  if a then return read(a) end
end

local function writeField(offset, value, write)
  local a = assert(field(offset), "玩家字段未绑定")
  assert(write(a, value), ("写入失败 %X"):format(a))
  return true
end

local env = {
  now = getTickCount,
  log = function(s) app:log(s) end,
  attached = function() return app:attached() end,
  idleId = function() return cfg.action_ids.idle end,
  readAction = function() return readField(p.action_id_offset, readInteger) end,
  readTime = function() return readField(p.action_time_offset, readFloat) end,
  readStance = function() return readField(p.stance_offset, readInteger) end,
  writeAction = function(id) return writeField(p.action_id_offset, id, writeInteger) end,
  writeRequested = function(id) return writeField(p.requested_action_id_offset, id, writeInteger) end,
  writeTime = function(t) return writeField(p.action_time_offset, t, writeFloat) end,
  hasHook = function() return hook.site ~= nil end,
  writeCtrl = function(k,v) if app:attached() then return hook:write(k,v) end end,
  readCtrl = function(k) if app:attached() then return hook:read(k) end end,
  onTrigger = function(n) if not hook.site then hook:write(0x28, n) end end,
  readSlot = function(expr)
    if not app:attached() then return nil end
    local a = app.slots[expr] or address(expr)
    if a then app.slots[expr] = a return readInteger(a) end
  end,
  writeSlot = function(expr,id)
    local a = app.slots[expr]
    return app:attached() and a and writeInteger(a,id) and readInteger(a) == id
  end
}

app.env = env
app.engine = Engine.new(cfg, env)
app.probe = Probe.new(env)
app.input = XInputPoller.new(nil, function()
  if not app.keyboard then return nil end
  return {LB = isKeyPressed(app.keys.LB), X = isKeyPressed(app.keys.X), Y = isKeyPressed(app.keys.Y)}
end)

function app:bind(expr)
  assert(not self.engine.masterEnabled, "请先按 F9 关闭总开关")
  local a = address(expr)
  if expr ~= "" then
    assert(a and self:attached() and readInteger(a) ~= nil, "当前动作地址不可读")
    assert(p.action_id_offset >= 0 and a - p.action_id_offset >= 0x10000, "请检查组件偏移")
  end
  p.manual_action_id_addr = expr
  self.component = a and a - p.action_id_offset or nil
  if self:attached() then hook:configure(cfg, self.component, self.engine:target()) end
end

function app:attach()
  if self:attached() then return end
  assert(not self.pid, "进程已更换，请重新打开表格")
  local pid
  for _, name in ipairs(cfg.process_candidates) do
    if name:lower() == "nioh3.exe" then pid = getProcessIDFromProcessName(name) end
    if pid and pid > 0 then break end
  end
  if not pid or pid == 0 then self:log("未找到游戏，启动后点「连接游戏」。") return end
  openProcess(pid)
  assert(getOpenedProcessID() == pid, "连接游戏失败")
  self.base = assert(getAddressSafe("nioh3.exe"), "找不到 nioh3.exe 模块")
  self.pid = pid
  local ok, err = pcall(function()
    hook:allocate(self.base)
    hook:configure(cfg, 0, self.engine:target())
  end)
  if not ok then
    if hook.ctrl then hook:release(true) end
    self.pid = nil
    error(err)
  end
  self:log("已连接 nioh3.exe，F9 总开关默认关闭。")
  if p.manual_action_id_addr ~= "" then
    self:bind(p.manual_action_id_addr)
    self:log("已读取保存的地址，开启前请核对玩家动作与本次进程一致。")
  end
end

function app:disable()
  local restored = self.engine:setMaster(false)
  if self:attached() then hook:uninstall() end
  assert(restored, "部分槽位未恢复，请检查日志")
  self.slots = {}
end

function app:toggle()
  if self.engine.masterEnabled then
    self:disable()
    self:log("总开关 OFF，已清除预输入并恢复槽位与指令。")
    return
  end
  assert(self:attached(), "请先连接游戏")
  assert(not self.probe.busy and not self.probe.recording, "请先完成扫描并停止录制")
  self.ui:commit()
  local s, g = cfg.skills.shihogiri_direct, cfg.skills.giant_thrust
  local redirect = s.enabled and s.mode ~= "slot_write" and cfg.action_ids.shihogiri_slash > 0
  local thrust = g.enabled and cfg.action_ids.swallow_wing_2 > 0 and self.engine:target() > 0
  local wantHook = p.action_writer_addr ~= "" or p.action_writer_aob ~= ""
  if redirect or thrust then
    assert(env.readAction() ~= nil, "请先绑定玩家 CurrentActionID")
    if wantHook then hook:install(p, self.base) end
  end
  assert(self.engine:setMaster(true), "未能恢复旧槽位")
  local slots = next(self.engine.savedSlots) ~= nil
  assert(redirect or thrust or slots, "尚无可用武技，请绑定动作 ID 或槽位与武技 ID")
  local modes = {}
  if slots then modes[#modes+1] = "槽位" end
  if redirect or thrust then
    modes[#modes+1] = hook.site and "玩家写入点钩子" or "直接写入（无钩子）"
  end
  self:log("总开关 ON  ·  " .. table.concat(modes, " + "))
end

function app:testAction(id)
  assert(self.engine.masterEnabled and self.component, "请确认玩家地址并开启 F9")
  assert(id and id >= 0 and id <= 0x7fffffff, "请选择有效的录制动作")
  self.engine:clearPending()
  self.engine:resetChain()
  if p.requested_action_id_offset >= 0 then env.writeRequested(id) end
  env.writeAction(id)
  if p.action_time_offset >= 0 then env.writeTime(0) end
  self:log("测试写入 ActionID " .. id)
end

function app:guard(fn)
  local ok, err = pcall(fn)
  if not ok then
    pcall(self.log, self, err)
    if self.engine.masterEnabled or hook.site or hook.cave or next(self.engine.savedSlots) then
      local stopped, msg = pcall(self.disable, self)
      if not stopped then pcall(self.log, self, msg) end
    end
  end
end

local nextStatus, lastID, changedAt = 0, nil, 0
function app:tick()
  local now = getTickCount()
  self.input:update(now)
  if self.pid and not self:attached() then
    self.engine.masterEnabled = false
    self.timer.Enabled = false
    self:log("CE 已切换进程。请切回原游戏进程并关闭工作台以恢复写入。")
    return
  end
  if self.engine.masterEnabled then
    if getForegroundProcess() == self.pid then
      self.engine:tick(now, self.input)
    else
      if self.engine.pendingUntil then self.engine:clearPending() end
      self.engine:resetChain()
    end
  end
  if now < nextStatus then return end
  nextStatus = now + 50
  if self:attached() then
    local one, two = hook:read(0x04), hook:read(0x14)
    if not one or not two then
      self.timer.Enabled = false
      self.engine.masterEnabled = false
      self:log("控制块不可读，游戏可能已退出，请重新打开表格。")
      return
    end
    self.ui:syncChecks(one == 1, two == 1)
  end
  local id, sec = env.readAction(), env.readTime()
  if id ~= lastID then lastID, changedAt = id, now end
  if id and not hook.site then hook:write(0x20, id) end
  local ms = sec and sec >= 0 and sec < 86400 and math.floor(sec*1000) or now - changedAt
  self.ui:refresh(id, ms)
end

function app:shutdown(fromForm)
  if self.closed then return end
  if self.timer then self.timer.Enabled = false end
  self.probe:shutdown()
  local live = self:attached() and hook:read(0x00) ~= nil
  if live then
    self:disable()
  elseif self.pid and (hook.site or next(self.engine.savedSlots)) then
    if getProcessIDFromProcessName("nioh3.exe") == self.pid then
      error("原进程仍在运行，请切回原进程以恢复指令和槽位。")
    end
  end
  hook:release(live)
  if self.timer then self.timer.destroy() self.timer = nil end
  if self.ui then self.ui:destroy(fromForm) end
  self.closed = true
  _G.Nioh3KatanaWorkbench = nil
end

_G.Nioh3KatanaWorkbench = app
app.ui = UI.new(app)
for _, line in ipairs(app.messages) do app.ui:log(line) end
app:guard(function() app:attach() end)
app.timer = createTimer(nil, false)
app.timer.Interval = 5
app.timer.OnTimer = function() app:guard(function() app:tick() end) end
app.timer.Enabled = true
return app
