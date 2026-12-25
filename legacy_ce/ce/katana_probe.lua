-- Read-only Dojo probe. fast_probe owns the snapshot and candidate filters.
local Probe = {}
Probe.__index = Probe

local root = _G.NIOH3_KATANA_ROOT or ""
local exePath = root .. "tools\\fast_probe.exe"
local ipcDir = root .. "backups\\.probe_ipc"
local cmdTmp, cmdPath = ipcDir .. "\\cmd.tmp", ipcDir .. "\\cmd.txt"
local statusPath = ipcDir .. "\\status.txt"
local SCAN_TIMEOUT_MS, DAEMON_IDLE_MS = 25000, 25 * 60 * 1000
local STAGE_LABELS = {
  initial = "F5 待机快照", idle = "F5 待机过滤", changed = "F6 动作变化",
  returned = "F7 回归待机", slotBefore = "槽位快照", slotAfter = "槽位对比"
}

function Probe.new(env)
  return setmetatable({
    env = env, candidates = {}, slotCandidates = {}, records = {},
    recording = false, busy = false, slotPending = false, includeZero = false,
    lastSummary = "扫描状态：空闲（按 F5 开始扫描，按 F10 随时重置重来）"
  }, Probe)
end

function Probe:setProgressBar(pb)
  self.progressBar = pb
  if pb then
    pcall(function()
      pb.Min = 0
      pb.Max = 1000
      pb.Position = 0
    end)
  end
end

local function stop(timer)
  if timer then
    pcall(function() timer.Enabled = false end)
    pcall(function() timer.destroy() end)
  end
end

local function position(self, pct)
  if self.progressBar then
    pcall(function() self.progressBar.Position = pct end)
  end
end

local function elapsedMs(self, start)
  return (self.env.now() - start) % 0x100000000
end

local function previousSeq(path)
  local file = io.open(path, "rb")
  if not file then return 0 end
  local line = file:read("*l")
  file:close()
  return tonumber((line or ""):match("^SEQ (%d+)")) or 0
end

local function ensureDaemon(self, pid)
  if self.daemonPid == pid then return end
  local exe = io.open(exePath, "rb")
  if not exe then error("找不到扫描程序，请先编译 " .. exePath, 0) end
  exe:close()
  pcall(createDirectory, root .. "backups")
  pcall(createDirectory, ipcDir)

  -- The daemon reads cmd.txt on startup. Don't replay a previous session's quit.
  self.seq = math.max(self.seq or 0, previousSeq(cmdPath), previousSeq(statusPath))
  os.remove(cmdPath)
  local launched = shellExecute(exePath, ("--ipc %q --target-pid %d"):format(ipcDir, pid), root, 0)
  if launched == false then error("无法启动 " .. exePath, 0) end
  self.daemonPid, self.lastCommandAt = pid, self.env.now()
end

local function sendCommand(self, op, id)
  self.seq = (self.seq or 0) + 1
  local cmd = ("SEQ %d\nOP %s\nLOW %d\nHIGH %d\nEXACT %d\n"):format(
    self.seq, op, self.includeZero and 0 or 1, 500000, id or -1)
  local file = assert(io.open(cmdTmp, "wb"))
  local ok, err = file:write(cmd)
  assert(file:close())
  assert(ok, err)
  os.remove(cmdPath)
  assert(os.rename(cmdTmp, cmdPath))
  self.lastCommandAt = self.env.now()
end

local function readStatus(self, op)
  local file = io.open(statusPath, "rb")
  if not file then return end
  local text = file:read("*a")
  file:close()
  if not text or tonumber(text:match("^SEQ (%d+)")) ~= self.seq then return end

  local status = {rows = {}}
  for key, value in text:gmatch("([A-Z_]+) ([^\r\n]*)") do
    if key == "CAND" then
      local hex, first, second = value:match("^(%x+) (%d+) (%d+)$")
      if hex then
        local row = {addr = tonumber(hex, 16), value = tonumber(first)}
        if op == "slot_after" then
          row.original, row.value = row.value, tonumber(second)
        end
        status.rows[#status.rows + 1] = row
      end
    else
      status[key] = value
    end
  end
  status.PCT = math.max(0, math.min(1000, tonumber(status.PCT) or 0))
  status.SCANNED = tonumber(status.SCANNED) or 0
  status.TOTAL = tonumber(status.TOTAL) or 0
  status.FOUND = tonumber(status.FOUND) or 0
  status.ELAPSED_MS = tonumber(status.ELAPSED_MS) or elapsedMs(self, self.scanStartedAt)
  return status
end

local function stopScan(self, pct)
  stop(self.scanTimer)
  self.scanTimer, self.scanStartedAt, self.progress = nil, nil, nil
  self.busy = false
  position(self, pct)
end

local function clearSnapshot(self)
  self.phase, self.lastCount = nil, nil
  self.slotPending, self.slotId = false, nil
end

local function clearProbe(self, op)
  stopScan(self, 0)
  stop(self.recTimer)
  self.recTimer, self.recordStart, self.recording = nil, nil, false
  clearSnapshot(self)
  self.candidates, self.slotCandidates, self.records = {}, {}, {}
  self.lastSummary = "扫描状态：已重置（按 F5 重新开始扫描，或按 F8 重新录制）"
  if self.daemonPid then
    local ok, err = pcall(sendCommand, self, op)
    if not ok or op == "quit" then self.daemonPid = nil end
    if not ok then self.env.log("发送扫描命令失败：" .. tostring(err)) end
  end
end

function Probe:reset()
  clearProbe(self, "reset")
end

function Probe:shutdown()
  clearProbe(self, "quit")
end

local function ready(self)
  if self.busy then
    self.env.log("扫描尚未完成，请等提示后再操作。")
  elseif not self.env.attached() then
    self.env.log("请先连接游戏进程。")
  else
    return true
  end
end

local function scanReady(self)
  if not ready(self) then return end
  local pid = getOpenedProcessID()
  if self.daemonPid and (self.daemonPid ~= pid or elapsedMs(self, self.lastCommandAt) >= DAEMON_IDLE_MS) then
    self.daemonPid = nil
    clearSnapshot(self)
    self.candidates, self.slotCandidates = {}, {}
  end
  return pid
end

function Probe:progressInfo()
  if not self.busy then return nil, self.lastSummary end
  local ms = elapsedMs(self, self.scanStartedAt)
  local p = self.progress
  local pulse = 80 + (math.floor(ms * 0.6) % 840)
  if not p then return pulse, ("正在启动扫描…  耗时 %.1fs"):format(ms / 1000) end

  local progress
  if p.UNIT == "bytes" then
    local gb = p.TOTAL >= 1073741824
    local scale = gb and 1073741824 or 1048576
    progress = ("%.2f / %.2f %s"):format(p.SCANNED / scale, p.TOTAL / scale, gb and "GB" or "MB")
  else
    progress = ("已检 %d / %d 项"):format(p.SCANNED, p.TOTAL)
  end
  local label = STAGE_LABELS[p.STAGE] or "扫描中"
  if p.MSG and p.MSG ~= "" then label = p.MSG end
  local pos = (p.PCT == 0 or p.TOTAL == 0) and pulse or p.PCT
  return pos, ("%s %.1f%%  ·  %s  ·  已命中 %d  ·  耗时 %.1fs"):format(
    label, p.PCT / 10, progress, p.FOUND, p.ELAPSED_MS / 1000)
end

local function scanFinished(self, op, id, status)
  local count, rows, elapsed = status.FOUND, status.rows, status.ELAPSED_MS / 1000
  stopScan(self, 1000)
  self.lastCount = count
  self.lastSummary = ("扫描完成 · 命中 %d · 耗时 %.2fs（按 F10 可随时重置重来）"):format(count, elapsed)
  local log = self.env.log
  if op == "slot_before" then
    self.slotPending, self.slotId = true, id
    log(("已记录槽位（候选 %d，耗时 %.2fs）。只更改一个架势的 LB+X 武技，再次点击对比扫描。"):format(count, elapsed))
  elseif op == "slot_after" then
    self.slotPending, self.slotId = false, nil
    self.slotCandidates = rows
    log(("槽位扫描命中 %d，显示 %d（耗时 %.2fs）。请换回原武技核对地址。"):format(count, #rows, elapsed))
  else
    self.phase = status.STAGE
    self.candidates = op == "action_return" and rows or {}
    if op == "action_init" then
      log(("[1/3] F5 待机快照完成（候选 %d，耗时 %.2fs）。下一步请直接按住手柄 LB 防御并按 F6！"):format(count, elapsed))
    elseif op == "action_idle" then
      log(("待机候选 %d（耗时 %.2fs）。按住 LB 防御或出招时按 F6。"):format(count, elapsed))
    elseif op == "action_changed" then
      log(("[2/3] F6 动作变化完成（候选 %d，耗时 %.2fs）。下一步：松开手柄回到站立待机，按 F7！"):format(count, elapsed))
    elseif op == "action_return" then
      log(("[3/3] F7 回归待机+计时器剔除完成（候选 %d，显示 %d，耗时 %.2fs）。可点选左侧绑定，或再做一轮 F6 -> F7 缩小到个位数！"):format(count, #rows, elapsed))
    end
  end
end

local function abortScan(self, reason)
  stopScan(self, 0)
  clearSnapshot(self)
  self.lastSummary = "扫描中止：" .. tostring(reason)
  self.env.log(self.lastSummary)
end

local function poll(self, op, id)
  if not self.env.attached() or getOpenedProcessID() ~= self.daemonPid then
    return abortScan(self, "游戏进程已断开或切换。")
  end
  if elapsedMs(self, self.scanStartedAt) >= SCAN_TIMEOUT_MS then
    pcall(sendCommand, self, "quit")
    self.daemonPid = nil
    return abortScan(self, "扫描超时（25 秒），请检查 fast_probe.exe 后重试。")
  end
  local status = readStatus(self, op)
  if not status then return end
  if status.STATE == "running" then
    self.progress = status
    position(self, status.PCT)
  elseif status.STATE == "done" then
    scanFinished(self, op, id, status)
  elseif status.STATE == "error" then
    abortScan(self, status.MSG or "扫描程序出错。")
  end
end

local function launch(self, pid, op, id)
  local ok, err = pcall(function()
    ensureDaemon(self, pid)
    sendCommand(self, op, id)
    -- Both snapshot operations replace the daemon's single saved scan.
    if op == "action_init" or op == "slot_before" then clearSnapshot(self) end
    if op == "action_init" then self.candidates = {} end
    if op == "slot_before" then self.slotCandidates = {} end

    self.busy, self.scanStartedAt = true, self.lastCommandAt
    position(self, 0)
    local timer = createTimer(nil, false)
    self.scanTimer = timer
    timer.Interval = 30
    timer.OnTimer = function()
      if self.scanTimer ~= timer then return end
      local success, reason = pcall(poll, self, op, id)
      if not success then abortScan(self, reason) end
    end
    timer.Enabled = true
    self.env.log("扫描中，请保持当前状态…")
  end)
  if not ok then abortScan(self, err) end
end

function Probe:stepIdleSnapshot(id)
  local pid = scanReady(self)
  if not pid then return end
  if self.phase == "initial" and self.lastCount and self.lastCount > 1000000 then
    self.env.log(("当前候选较多（%d），无需按第二次 F5！请直接按住手柄 LB 防御并按 F6；若想重拍待机快照请先按 F10。"):format(self.lastCount))
    return
  end
  if self.phase == "returned" or self.phase == "idle" then
    return launch(self, pid, "action_idle")
  end
  if id == nil and self.env.idleId then id = self.env.idleId() end
  if type(id) ~= "number" or id < 0 then id = nil end
  launch(self, pid, "action_init", id)
end

function Probe:stepActionChanged()
  local pid = scanReady(self)
  if not pid then return end
  if not self.phase then return self.env.log("请先站定不动按一次 F5 建立待机快照。") end
  if self.phase == "changed" then return self.env.log("当前已在动作变化阶段，请松开按键回到待机后按 F7。") end
  launch(self, pid, "action_changed")
end

function Probe:stepReturnToIdle()
  local pid = scanReady(self)
  if not pid then return end
  if self.phase ~= "changed" then return self.env.log("请先在动作中按 F6。") end
  launch(self, pid, "action_return")
end

function Probe:scanStanceSlots(id)
  local pid = scanReady(self)
  if not pid then return end
  if type(id) ~= "number" or id < 0 then id = nil end
  if not self.slotPending then
    launch(self, pid, "slot_before", id)
  elseif id and id == self.slotId then
    self.env.log("前后武技 ID 相同，请更换武技后再扫描。")
  else
    launch(self, pid, "slot_after", id)
  end
end

function Probe:inspectActionStruct(actionIdAddr)
  if not ready(self) then return end
  if type(actionIdAddr) ~= "number" or not readInteger(actionIdAddr) then
    return self.env.log("请先选择可读取的动作 ID 地址。")
  end
  local result = {RequestedActionID = {}, ActionElapsedTime = {}, CurrentStance = {}}
  local function suggest(field, offset, value)
    local rows = result[field]
    local label = (offset < 0 and "-" or "+") .. ("0x%X"):format(math.abs(offset))
    rows[#rows + 1] = label .. "=" .. value
  end
  for offset = -0x40, 0x80, 4 do
    if offset ~= 0 then
      local addr = actionIdAddr + offset
      local n, t = readInteger(addr), readFloat(addr)
      if n and n <= 2 then suggest("CurrentStance", offset, n) end
      if n and (n < 0x100000 or n == 0xFFFFFFFF) then suggest("RequestedActionID", offset, n) end
      if t and (t == 0 or (t >= 0.0001 and t < 60)) then
        suggest("ActionElapsedTime", offset, ("%.4f"):format(t))
      end
    end
  end
  self.env.log(("相对动作 ID 地址 %X 的推测偏移。切架势、出招后复查，勿直接写入。"):format(actionIdAddr))
  for _, name in ipairs({"RequestedActionID", "ActionElapsedTime", "CurrentStance"}) do
    local rows = result[name]
    self.env.log(name .. "  " .. (#rows > 0 and table.concat(rows, "  ") or "暂无候选"))
  end
  return result
end

local function sample(self, id)
  local stamp = self.env.now() - self.recordStart
  local rows = self.records
  local previous = rows[#rows]
  if previous then previous.duration_ms = stamp - previous.timestamp_ms end
  if id and (not previous or id ~= previous.action_id) then
    rows[#rows + 1] = {timestamp_ms = stamp, action_id = id, duration_ms = 0}
  end
end

function Probe:toggleRecorder()
  if self.recording then
    stop(self.recTimer)
    self.recTimer, self.recording = nil, false
    sample(self, nil)
    self.env.log(("录制结束，共 %d 段动作。请选择记录绑定 ID。"):format(#self.records))
    return
  end
  if not ready(self) then return end
  local id = self.env.readAction()
  if type(id) ~= "number" then return self.env.log("请先绑定可读取的当前动作地址。") end
  self.records, self.recordStart = {}, self.env.now()
  sample(self, id)
  local timer = createTimer(nil, false)
  self.recTimer, self.recording = timer, true
  timer.Interval = 5
  timer.OnTimer = function()
    local nextId = self.env.attached() and self.env.readAction()
    if type(nextId) ~= "number" then
      self.env.log("动作地址不可读，停止录制。")
      self:toggleRecorder()
      return
    end
    sample(self, nextId)
  end
  timer.Enabled = true
  self.env.log("正在录制。再次按 F8 停止。")
end

return Probe
