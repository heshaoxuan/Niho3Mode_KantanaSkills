local UI = {}
UI.__index = UI

local modes = {"auto", "action_redirect", "slot_write"}
local stances = {{"high","上"}, {"mid","中"}, {"low","下"}}
local bindings = {
  {"shihogiri_slash","四方斩"}, {"swallow_wing_2","燕返二"},
  {"yasha_thrust","夜叉一文字 · 瞬发"}, {"yasha_charge","夜叉一文字 · 蓄力"},
  {"idle","待机"}, {"swallow_wing_1","燕返一"},
  {"engetsuken_start","圆月剑 · 起手"}, {"engetsuken_spin","圆月剑 · 旋转"},
  {"carrier_high_lb_x","LB+X 上段载体"}, {"carrier_mid_lb_x","LB+X 中段载体"},
  {"carrier_low_lb_x","LB+X 下段载体"}
}

local function place(w,x,y,width,height)
  w.Left, w.Top = x, y
  w.Width, w.Height = width, height
  return w
end

local function label(parent, text, x, y)
  local w = createLabel(parent)
  w.Left, w.Top, w.Caption = x, y, text
  return w
end

local function edit(parent, value, x, y, width)
  local e = place(createEdit(parent), x,y,width,24)
  e.Text = tostring(value)
  return e
end

local function integer(e, low, high, desc)
  local v = math.tointeger(tonumber(e.Text) or false)
  assert(v and v >= low and v <= high, desc .. " 取值应为 " .. low .. " ~ " .. high)
  return v
end

function UI:log(line)
  local lines = self.console.Lines
  if lines.Count >= 250 then lines.delete(0) end
  lines.add(line)
  local text = lines.Text
  if type(text) == "string" then
    pcall(function() self.console.SelStart = #text end)
  end
end

function UI:commit()
  local app, cfg = self.app, self.app.config
  local g, p = cfg.skills.giant_thrust, cfg.pointers
  local min = integer(self.minMs, 0, g.cancel_window_max_ms, "取消窗口下限")
  local skill = integer(self.slotID, -1, 0x7fffffff, "四方斩武技 ID")
  local offsets, used = {}, {}
  for key, e in pairs(self.offsets) do
    local v = integer(e, key == "action_id_offset" and 0 or -1, 0x100000, key)
    if v >= 0 then
      for byte = v, v + 3 do
        assert(not used[byte], "多个 4 字节动作字段重叠，请检查偏移")
        used[byte] = true
      end
    end
    offsets[key] = v
  end
  local vk = {}
  for key, e in pairs(self.keyEdits) do vk[key] = integer(e, 1, 254, key .. " 虚拟键码") end
  for key, v in pairs(offsets) do p[key] = v end
  app.keys, g.cancel_window_min_ms, cfg.skill_slot_table.shihogiri_skill_id = vk, min, skill
  app:bind(self.addr.Text:match("^%s*(.-)%s*$"))
end

function UI:syncChecks(one, two)
  local app = self.app
  local s, g = app.config.skills.shihogiri_direct, app.config.skills.giant_thrust
  if s.enabled == one and g.enabled == two then return end
  self.syncing = true
  self.one.Checked, self.two.Checked = one, two
  self.syncing = false
  s.enabled, g.enabled = one, two
  self:changed()
end

function UI:changed()
  local app = self.app
  if app.engine.masterEnabled then
    app:disable()
    app:toggle()
  elseif app:attached() then
    app.hook:configure(app.config, app.component, app.engine:target())
  end
end

function UI.new(app)
  local form = createForm(false)
  local self = setmetatable({app = app, form = form, hotkeys = {}, offsets = {}, keyEdits = {}}, UI)
  local cfg, probe = app.config, app.probe
  local s, g = cfg.skills.shihogiri_direct, cfg.skills.giant_thrust
  form.Caption = "仁王3 太刀武技扩展工作台 v0.1 (四方斩·三段直放 | 巨型突刺)"
  form.Font.Name, form.Font.Height = "Microsoft YaHei UI", -14
  form.ClientWidth, form.ClientHeight = 1000, 630
  form.Position = "poScreenCenter"

  local function guard(fn)
    return function() if not self.syncing then app:guard(fn) end end
  end
  local function button(parent, caption, x,y,w, fn)
    local b = place(createButton(parent),x,y,w,28)
    b.Caption, b.OnClick = caption, guard(fn)
    return b
  end
  local function check(parent, caption, x,y,w, checked, fn)
    local b = place(createCheckBox(parent),x,y,w,23)
    b.Caption, b.Checked = caption, checked
    b.OnChange = guard(function() fn(b.Checked) end)
    return b
  end
  local function panel(x,y,w,h)
    local p = place(createPanel(form),x,y,w,h)
    p.Caption = ""
    return p
  end
  local function off()
    assert(not app.engine.masterEnabled, "请先用 F9 关闭总开关，再探查或更改地址。")
  end
  local function selectedID()
    local row = probe.records[self.records.ItemIndex + 1]
    assert(row, "请先在右侧选择一条录制动作")
    return row.action_id
  end

  self.master = button(form, "F9   总开关 OFF", 12,9,150,function() app:toggle() end)
  button(form,"连接游戏",170,9,95,function() app:attach() end)
  self.status = label(form, "等待连接", 280,14)
  self.pad = label(form, "XInput", 745,14)

  local left, right = panel(12,45,483,75), panel(505,45,482,75)
  self.one = check(left,"[武技1] 四方斩·三段直放 (LB + X)",12,8,265,s.enabled,function(v)
    s.enabled = v self:changed()
  end)
  local mode = place(createComboBox(left),288,7,182,26)
  mode.Style = "csDropDownList"
  for i,k in ipairs(modes) do
    mode.Items.add(k)
    if k == s.mode then mode.ItemIndex = i-1 end
  end
  mode.OnChange = guard(function() s.mode = modes[mode.ItemIndex+1] self:changed() end)
  for i,pair in ipairs(stances) do
    local name = pair[1]
    check(left, pair[2] .. "段",12+(i-1)*74,40,70,s.stances[name],function(v)
      s.stances[name] = v self:changed()
    end)
  end
  label(left,"四方斩武技 ID",245,42)
  self.slotID = edit(left,cfg.skill_slot_table.shihogiri_skill_id,352,38,118)
  self.two = check(right,"[武技2] 巨型突刺 (燕返二 -> Y)",12,8,280,g.enabled,function(v)
    g.enabled = v self:changed()
  end)
  check(right,"瞬发突刺模式 (跳过蓄力)",12,40,212,g.instant_thrust,function(v)
    g.instant_thrust = v self:changed()
  end)
  label(right,"取消起点 (ms)",261,42)
  self.minMs = edit(right,g.cancel_window_min_ms,374,38,95)

  check(form,"键鼠",14,130,66,false,function(v) app.keyboard = v end)
  for i,k in ipairs({"LB","X","Y"}) do
    local x = 81+(i-1)*94
    label(form,k,x,133)
    self.keyEdits[k] = edit(form,app.keys[k],x+26,129,57)
  end
  label(form,"虚拟键码 · 默认 Shift / 左键 / 右键",368,133)
  button(form,"应用参数",636,127,95,function() off() self:commit() app:log("已应用参数。") end)
  button(form,"保存配置",738,127,105,function() off() self:commit() app:save() end)
  button(form,"运行内置自检",850,127,137,function()
    assert(dofile(app.root .. "..\\tests\\test_katana_logic.lua"))
    app:log("内置自检通过。测试使用模拟数据。")
  end)

  local steps = {
    {"F5  1.待机快照", function() self.showSlots = false probe:stepIdleSnapshot() end},
    {"F6  2.动作变化", function() self.showSlots = false probe:stepActionChanged() end},
    {"F7  3.回归待机", function() self.showSlots = false probe:stepReturnToIdle() end},
    {"F8  录制动作", function() if not probe.recording then self:commit() end probe:toggleRecorder() end}
  }
  -- A held emergency hotkey must never re-enable the workbench.
  self.heldKeys = {}
  local function hotkey(key, fn)
    self.hotkeys[#self.hotkeys+1] = createHotkey(guard(function()
      if self.heldKeys[key] and isKeyPressed(key) then return end
      self.heldKeys[key] = true
      fn()
    end), key)
  end
  for i,step in ipairs(steps) do
    local action = step[2]
    local fn = function() off() action() end
    local b = button(form,step[1],12+(i-1)*156,165,150,fn)
    if i == 4 then self.recordButton = b end
    hotkey(0x73+i, fn)
  end
  hotkey(0x78, function() app:toggle() end)
  local function resetFn()
    off()
    probe:reset()
    app:log("已重置探查与录制状态，可按 F5 重新扫描或按 F8 重新录制。")
  end
  button(form,"F10  重置/重录",636,165,124,resetFn)
  hotkey(0x79, resetFn)
  button(form,"探查动作结构体邻域",766,165,221,function()
    off() self:commit()
    assert(app.component,"请先绑定动作地址")
    probe:inspectActionStruct(app.component + cfg.pointers.action_id_offset)
  end)

  label(form,"动作地址",13,208)
  self.addr = edit(form,cfg.pointers.manual_action_id_addr,83,204,245)
  local fields = {{"action_id_offset","当前"},{"requested_action_id_offset","请求"},
                  {"action_time_offset","计时"},{"stance_offset","架势"}}
  for i,pair in ipairs(fields) do
    local x = 342+(i-1)*126
    label(form,pair[2],x,208)
    self.offsets[pair[1]] = edit(form,cfg.pointers[pair[1]],x+39,204,77)
  end
  label(form,"组件偏移 · -1 未绑定",850,208)

  self.title = label(form,"动作候选  /  地址 · 待机值",13,241)
  label(form,"动作序列  /  起点 ms · ActionID · 持续 ms",500,241)
  self.candidates = place(createListBox(form),12,265,356,136)
  self.records = place(createListBox(form),500,265,487,136)
  button(form,"绑定动作地址",374,265,117,function()
    off()
    local row = not self.showSlots and probe.candidates[self.candidates.ItemIndex+1]
    assert(row,"请选择动作候选")
    self.addr.Text = ("%X"):format(row.addr)
    self:commit()
    app:log("已绑定当前动作 " .. self.addr.Text .. "，请观察状态栏核对。")
  end)
  for i,pair in ipairs(stances) do
    local name = "slot_" .. pair[1] .. "_lb_x_addr"
    button(form,"绑定" .. pair[2] .. "段槽位",374,266+36*i,117,function()
      off()
      local row = self.showSlots and probe.slotCandidates[self.candidates.ItemIndex+1]
      assert(row,"请先对比扫描并选择槽位候选")
      cfg.skill_slot_table[name] = ("%X"):format(row.addr)
      app:log(name .. " = " .. cfg.skill_slot_table[name])
    end)
  end
  button(form,"武技槽位对比扫描",12,411,174,function()
    off()
    self.showSlots = true
    local id
    if self.diffID.Text ~= "" then id = integer(self.diffID,0,0x7fffffff,"当前槽位 ID") end
    probe:scanStanceSlots(id)
  end)
  label(form,"当前槽位 ID (可空)",192,416)
  self.diffID = edit(form,"",319,412,77)
  button(form,"切换列表",402,411,89,function() self.showSlots = not self.showSlots end)
  button(form,"测试触发选中 ActionID",12,448,218,function() app:testAction(selectedID()) end)
  label(form,"选中右侧记录后点击武技名绑定 →",242,453)
  self.progress = place(createProgressBar(form), 12, 484, 362, 18)
  probe:setProgressBar(self.progress)
  check(form, "扫0值(慢)", 382, 482, 108, probe.includeZero, function(v)
    off()
    probe.includeZero = v
  end)
  self.progressLabel = label(form, "扫描状态：空闲（按 F5 开始扫描，按 F10 随时重置重来）", 13, 509)
  for i,pair in ipairs(bindings) do
    local name, title = pair[1], pair[2]
    button(form,title,500+((i-1)%3)*164,411+math.floor((i-1)/3)*30,159,function()
      off()
      cfg.action_ids[name] = selectedID()
      app:log(title .. " = " .. cfg.action_ids[name])
    end)
  end
  self.console = place(createMemo(form),12,538,975,81)
  self.console.ReadOnly, self.console.ScrollBars = true, "ssVertical"
  self.console.WordWrap = true
  form.OnClose = function()
    local ok, msg = pcall(app.shutdown, app, true)
    if ok then return caFree or 2 end
    self:log("关闭失败，请检查后重试。" .. tostring(msg))
    return caNone or 0
  end
  form.show()
  return self
end

function UI:refresh(id, ms)
  for key in pairs(self.heldKeys) do
    if not isKeyPressed(key) then self.heldKeys[key] = nil end
  end
  local app, probe = self.app, self.app.probe
  self.master.Caption = app.engine.masterEnabled and "F9   总开关 ON" or "F9   总开关 OFF"
  local process = app:attached() and "nioh3.exe" or "未连接"
  self.status.Caption = ("%s    ID  %s    %s ms    触发 %d    %s"):format(
    process, tostring(id or "—"), id and ms or "—", app.engine.triggerCount,
    probe.busy and "扫描中…" or (app.hook.site and "Hook" or ""))
  self.pad.Caption = app.input:describe()
  self.recordButton.Caption = probe.recording and "F8  停止录制" or "F8  录制动作"
  local pct, progText = probe:progressInfo()
  if self.progressLabel then self.progressLabel.Caption = progText end
  if pct ~= nil and self.progress then
    pcall(function() self.progress.Position = pct end)
  end
  local rows = self.showSlots and probe.slotCandidates or probe.candidates
  if rows ~= self.lastRows then
    self.lastRows = rows
    self.title.Caption = self.showSlots and "槽位候选  /  地址 · 原值 → 现值" or "动作候选  /  地址 · 待机值"
    self.candidates.Items.clear()
    for _,row in ipairs(rows) do
      local value = self.showSlots and (row.original and (row.original .. " → " .. row.value) or tostring(row.value)) or row.value
      self.candidates.Items.add(("%X    %s"):format(row.addr,value))
    end
  end
  local n = #probe.records
  if self.lastRecords ~= probe.records or self.n ~= n or self.recording ~= probe.recording then
    local selected = self.records.ItemIndex
    if self.lastRecords ~= probe.records then selected = -1 end
    self.lastRecords, self.n, self.recording = probe.records, n, probe.recording
    self.records.Items.clear()
    for _,row in ipairs(probe.records) do
      self.records.Items.add(("%8d     ·     %d     ·     %d"):format(
        row.timestamp_ms, row.action_id, row.duration_ms))
    end
    self.records.ItemIndex = selected
  end
end

function UI:destroy(fromForm)
  for _,key in ipairs(self.hotkeys) do key.destroy() end
  self.hotkeys = {}
  if not fromForm then
    self.form.OnClose = nil
    self.form.destroy()
  end
end

return UI
