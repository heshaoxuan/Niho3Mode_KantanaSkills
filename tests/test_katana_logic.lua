-- Run from the repo root with Lua 5.3+, or via the workbench's self-test.
-- All input and memory accesses use fixtures, even when CE has a game attached.
local root = _G.NIOH3_KATANA_ROOT or "legacy_ce/"
local json = dofile(root .. "ce/json_minimal.lua")
local XInputPoller = dofile(root .. "ce/input_xinput.lua")
local KatanaModEngine = dofile(root .. "ce/katana_skills_mod.lua")
local file = assert(io.open(root .. "config/katana_skills.default.json", "rb"))
local defaults = file:read("*a")
file:close()

local cases, failures = 0, {}
local function test(name, fn)
  cases = cases + 1
  local ok, err = pcall(fn)
  if not ok then failures[#failures + 1] = name .. " - " .. tostring(err) end
end

local function eq(actual, expected, label)
  if actual ~= expected then
    error(("%s expected %s, got %s"):format(label or "value", tostring(expected), tostring(actual)), 2)
  end
end

test("JSON UTF-8 and escapes", function()
  local data = {
    names = {"四方斩·三段直放", "巨型突刺"},
    text = "\"\\\n\r\t\b\f", flags = {active = true, paused = false}, number = -12.75
  }
  for _, pretty in ipairs({false, true}) do
    local copy = json.decode(json.encode(data, pretty))
    eq(copy.names[1], "四方斩·三段直放")
    eq(copy.names[2], "巨型突刺")
    eq(copy.text, data.text)
    eq(copy.flags.active, true)
    eq(copy.flags.paused, false)
    eq(copy.number, data.number)
  end
  eq(json.decode([["\u5de8\u578b\u7a81\u523a"]]), "巨型突刺")
end)

local y = {GAMEPAD_Y = true}
local lb = {GAMEPAD_LEFT_SHOULDER = true}
local x = {GAMEPAD_X = true}
local chord = {GAMEPAD_LEFT_SHOULDER = true, GAMEPAD_X = true}

local function controller()
  local buttons
  local pad = XInputPoller.new(function(slot)
    if slot == 2 then return buttons end
  end)
  local function sample(ms, state)
    buttons = state
    pad:update(ms)
  end
  sample(0, {})
  return pad, sample
end

test("Y rising edge on slot 2", function()
  local pad, sample = controller()
  sample(10, y)
  eq(pad:justPressed("Y"), true)
  sample(20, y)
  eq(pad:isDown("Y"), true)
  eq(pad:justPressed("Y"), false)
  sample(30, {})
  eq(pad:isDown("Y"), false)
  sample(40, y)
  eq(pad:justPressed("Y"), true)
end)

test("LB held, X tapped twice", function()
  local pad, sample = controller()
  sample(10, lb)
  sample(300, chord)
  eq(pad:comboJustTriggered("LB+X", 300, 60), true)
  eq(pad:comboJustTriggered("LB+X", 300, 60), false, "already consumed")
  sample(305, chord)
  eq(pad:comboJustTriggered("LB+X", 305, 60), false, "held chord")
  sample(400, lb)
  sample(450, chord)
  eq(pad:comboJustTriggered("LB+X", 450, 60), true)
end)

test("simultaneous chord and X before LB", function()
  for _, delay in ipairs({0, 55, 60, 61}) do
    local pad, sample = controller()
    if delay > 0 then
      sample(100, x)
      eq(pad:comboJustTriggered("LB+X", 100, 60), false)
    end
    sample(100 + delay, chord)
    eq(pad:comboJustTriggered("LB+X", 100 + delay, 60), delay <= 60, delay .. "ms")
    sample(105 + delay, chord)
    eq(pad:comboJustTriggered("LB+X", 105 + delay, 60), false)
  end
end)

test("wButtons masks", function()
  local pad, sample = controller()
  local names = {"LB", "RB", "A", "B", "X", "Y"}
  for i, mask in ipairs({0x0100, 0x0200, 0x1000, 0x2000, 0x4000, 0x8000}) do
    sample(i * 10, {wButtons = mask})
    for j, name in ipairs(names) do eq(pad:isDown(name), j == i, name) end
  end
end)

test("disconnect, keyboard fallback and reprobe", function()
  local slot, keys = 3, {}
  local pad = XInputPoller.new(function(i)
    if i == slot then return y end
  end, function() return keys end)
  pad:update(0)
  eq(pad:isDown("Y"), true)
  slot, keys = nil, {LB = true, X = true}
  pad:update(50)
  eq(pad:isDown("Y"), false)
  eq(pad:comboJustTriggered("LB+X", 50, 60), true)
  slot, keys = 1, {}
  pad:update(1100)
  eq(pad:isDown("Y"), true)
  eq(pad:isDown("LB"), false)
end)

local idle, slash, swallow, charge, thrust = 10, 11, 12, 13, 14
local function fixture()
  local cfg = json.decode(defaults)
  local ids = cfg.action_ids
  ids.idle, ids.shihogiri_slash, ids.swallow_wing_2 = idle, slash, swallow
  ids.yasha_charge, ids.yasha_thrust = charge, thrust
  cfg.pointers.manual_action_id_addr = "2000"
  cfg.pointers.requested_action_id_offset = 4
  cfg.pointers.stance_offset = 8
  cfg.skills.shihogiri_direct.mode = "action_redirect"
  local f = {
    cfg = cfg, action = idle, stance = 0, ctrl = {}, logs = {},
    slots = {["1000"] = 51, ["1004"] = 52, ["1008"] = 53}
  }
  f.engine = KatanaModEngine.new(cfg, {
    readAction = function() return f.action end,
    readStance = function() return f.stance end,
    readTime = function() return f.seconds end,
    readCtrl = function(offset) return f.ctrl[offset] or 0 end,
    readSlot = function(addr) return f.slots[addr] end,
    writeCtrl = function(offset, value) f.ctrl[offset] = value return true end,
    writeSlot = function(addr, value) f.slots[addr] = value return true end,
    writeAction = function(value) f.action = value return true end,
    writeRequested = function(value) f.requested = value return true end,
    writeTime = function(value) f.seconds = value return true end,
    log = function(text) f.logs[#f.logs + 1] = text end
  })
  local pad, sample = controller()
  function f.tick(elapsed, buttons)
    local now = 1000 + elapsed
    sample(now, buttons or {})
    f.engine:tick(now, pad)
  end
  function f.start(action)
    f.action = action
    assert(f.engine:setMaster(true))
    f.tick(0)
  end
  return f
end

test("四方斩 all stances and 300ms expiry", function()
  for _, stance in ipairs({0, 1, 2}) do
    local f = fixture()
    f.stance = stance
    f.start(idle)
    f.tick(10, chord)
    eq(f.requested, slash)
    eq(f.ctrl[0x24], slash)
    eq(f.ctrl[0x50], 1)
    f.tick(311, chord)
    eq(f.ctrl[0x24], 0)
    eq(f.ctrl[0x50], 0)
  end
end)

test("四方斩 mapped stance filter and unmapped fallback", function()
  local f = fixture()
  f.stance = 1
  f.cfg.skills.shihogiri_direct.stances.mid = false
  f.start(idle)
  f.tick(10, chord)
  eq(f.requested, nil)
  eq(f.ctrl[0x50], 0)
  f.tick(20)
  f.cfg.pointers.stance_offset = -1
  f.tick(100, chord)
  eq(f.requested, slash)
end)

test("slot_write preserves original IDs on repeated apply", function()
  local f = fixture()
  local slots = f.cfg.skill_slot_table
  slots.slot_high_lb_x_addr, slots.slot_mid_lb_x_addr, slots.slot_low_lb_x_addr = "1000", "1004", "1008"
  slots.shihogiri_skill_id = 99
  f.cfg.skills.shihogiri_direct.mode = "slot_write"
  f.start(idle)
  assert(f.engine:applySkillSlots())
  assert(f.engine:applySkillSlots())
  for _, addr in ipairs({"1000", "1004", "1008"}) do eq(f.slots[addr], 99, addr) end
  f.tick(20, chord)
  eq(f.requested, nil)
  assert(f.engine:restoreSkillSlots())
  eq(f.slots["1000"], 51)
  eq(f.slots["1004"], 52)
  eq(f.slots["1008"], 53)
end)

test("auto uses both slot and redirect, master OFF restores", function()
  local f = fixture()
  f.cfg.skills.shihogiri_direct.mode = "auto"
  f.cfg.skill_slot_table.slot_high_lb_x_addr = "1000"
  f.cfg.skill_slot_table.shihogiri_skill_id = 99
  f.start(idle)
  eq(f.slots["1000"], 99)
  f.tick(10, chord)
  eq(f.requested, slash)
  f.engine:setMaster(false)
  eq(f.slots["1000"], 51)
  eq(f.ctrl[0x50], 0)
  eq(f.ctrl[0x24], 0)
end)

test("master OFF cancels input", function()
  local f = fixture()
  f.start(swallow)
  f.tick(130, y)
  f.engine:setMaster(false)
  f.tick(200, chord)
  eq(f.requested, nil)
  eq(f.engine.triggerCount, 0)
end)

test("巨型突刺 rejects unrelated, too early and too late inputs", function()
  for _, case in ipairs({{idle, 250}, {swallow, 79}, {swallow, 1101}}) do
    local f = fixture()
    f.start(case[1])
    f.tick(case[2], y)
    f.tick(math.max(case[2] + 5, 200))
    eq(f.action, case[1])
    eq(f.requested, nil)
    eq(f.engine.triggerCount, 0)
  end
end)

test("巨型突刺 130ms tap fires once at 200ms", function()
  local f = fixture()
  f.start(swallow)
  f.tick(130, y)
  f.tick(135)
  f.tick(199)
  eq(f.requested, nil)
  f.tick(200)
  eq(f.action, thrust)
  eq(f.requested, thrust)
  eq(f.ctrl[0x24], thrust)
  eq(f.engine.triggerCount, 1)
  assert(table.concat(f.logs, "\n"):find("[巨型突刺] 燕返二 -> 夜叉一文字 已触发!", 1, true))
  f.tick(205)
  f.tick(210, y)
  f.tick(551)
  eq(f.ctrl[0x24], 0)
  eq(f.engine.triggerCount, 1)
end)

test("巨型突刺 250ms instant, charge and fallback", function()
  for _, instant in ipairs({true, false}) do
    for _, missing in ipairs({false, true}) do
      local f = fixture()
      f.cfg.skills.giant_thrust.instant_thrust = instant
      if missing then f.cfg.action_ids[instant and "yasha_thrust" or "yasha_charge"] = -1 end
      f.start(swallow)
      f.tick(250, y)
      eq(f.action, (instant ~= missing) and thrust or charge)
      eq(f.requested, f.action)
      eq(f.engine.triggerCount, 1)
    end
  end
end)

test("巨型突刺 mapped action timer takes precedence and resets", function()
  local f = fixture()
  f.cfg.pointers.action_time_offset = 12
  f.seconds = 0.18
  f.start(swallow)
  f.seconds = 0.25
  f.tick(70, y)
  eq(f.action, thrust)
  eq(f.seconds, 0)
end)

test("巨型突刺 recovery after leaving 燕返二", function()
  for _, delay in ipairs({50, 101}) do
    local f = fixture()
    f.start(swallow)
    f.action = idle
    f.tick(500)
    f.tick(500 + delay, y)
    eq(f.action, delay <= 100 and thrust or idle, delay .. "ms after exit")
  end
end)


test("slot rollback and external edits", function()
  local f = fixture()
  local slots = f.cfg.skill_slot_table
  slots.shihogiri_skill_id, slots.slot_low_lb_x_addr = 80, "1008"
  f.cfg.skills.shihogiri_direct.mode = "auto"
  f.start(idle)
  eq(f.slots["1008"],80)
  f.slots["1008"] = 77
  assert(f.engine:setMaster(false))
  eq(f.slots["1008"],77)
  slots.slot_high_lb_x_addr = "missing"
  f.start(idle)
  eq(f.slots["1008"],77)
end)

-- No fallback to CE globals. Even inside CE the assembler and memory are fixtures.
local function hookFixture()
  local f = {bytes = {0x89,0x91,0x20,0,0,0}, cave = 0x180000, mem = {}, freed = {}}
  local function put(a,v) f.mem[a] = v return true end
  local function get(a) return f.mem[a] end
  local sandbox = {
    ipairs=ipairs, pairs=pairs, assert=assert, error=error, pcall=pcall,
    setmetatable=setmetatable, table=table, math=math, string=string,
    tonumber=tonumber, tostring=tostring,
    targetIs64Bit=function() return true end,
    registerSymbol=function(_,addr) f.symbol = addr end,
    unregisterSymbol=function() f.symbol = nil end,
    allocateMemory=function(len,base)
      if len == 256 and base == 0x100000 then return 0x120000 end
      assert(len == 4096 and base == 0x101000)
      return f.cave
    end,
    deAlloc=function(a) f.freed[a] = true end,
    getModuleSize=function() return 0x10000 end,
    getAddressSafe=function(expr)
      if expr == "katana_hook_ctrl" then return f.symbol end
      return tonumber(expr,16)
    end,
    readBytes=function() return f.bytes end,
    readInteger=get, readQword=get, writeInteger=put, writeQword=put,
    getInstructionSize=function() return 6 end,
    disassemble=function() return "mov [rcx+20],edx" end,
    splitDisassembledString=function(s) return "",f.op or s,"89 91 20 00 00 00","101000" end,
    sleep=function() end,
    pause=function() f.paused = true end,
    unpause=function() f.paused = false end,
    autoAssemble=function(code)
      local patch = code:match("\ndb (.+)")
      if not patch then f.body = code return true end
      assert(f.paused)
      f.bytes = {}
      for b in patch:gmatch("%x%x") do f.bytes[#f.bytes+1] = tonumber(b,16) end
      return true
    end
  }
  local mod = assert(loadfile(root .. "ce/aa_action_hook.lua", "t", sandbox))()
  f.hook = mod.new()
  f.hook:allocate(0x100000)
  local cfg = json.decode(defaults)
  f.hook:configure(cfg,0x200000,14)
  f.p = cfg.pointers
  f.p.action_writer_addr, f.p.orig_insn_bytes = "101000","89 91 20 00 00 00"
  return f
end

test("x64 player guard, eight carriers and uninstall", function()
  local f = hookFixture()
  f.hook:install(f.p,0x100000)
  eq(f.mem[f.symbol+8],0x200000)
  assert(f.body:find("cmp rcx,[katana_hook_ctrl+08]\njne kd_orig",1,true))
  assert(f.body:find("kd_orig:\npopfq\nreassemble(101000)\njmp 101006",1,true))
  for offset=0x30,0x4c,4 do
    assert(f.body:find(("cmp edx,[katana_hook_ctrl+%X]"):format(offset),1,true))
  end
  eq(f.bytes[1],0xE9)
  eq(f.bytes[6],0x90)
  f.hook:release(true)
  eq(table.concat(f.bytes,","),"137,145,32,0,0,0")
  assert(not f.paused and not f.symbol and f.freed[0x120000] and f.freed[f.cave])
end)

test("x64 rejects wrong bytes, control flow, aliased registers and far caves", function()
  for _,bad in ipairs({"bytes","branch","register","distance"}) do
    local f = hookFixture()
    if bad == "bytes" then f.p.orig_insn_bytes = "89 91 28 00 00 00"
    elseif bad == "branch" then f.op = "jne 00102000"
    elseif bad == "register" then f.p.action_reg = "ecx"
    else f.cave = 0x101000 + 0x7FFF0000 end
    assert(not pcall(f.hook.install,f.hook,f.p,0x100000))
    eq(f.bytes[1],0x89)
    assert(not f.hook.site and not f.hook.cave)
    f.hook:release(true)
  end
end)

if #failures > 0 then error(table.concat(failures, "\n"), 0) end
print(("Katana logic PASS (%d cases)"):format(cases))
return true
