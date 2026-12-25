-- Pure combat state machine. All process I/O belongs to env, time is in ms.
local KatanaModEngine = {}
KatanaModEngine.__index = KatanaModEngine
local stances = {"high", "mid", "low"}

local function valid(id)
  return type(id) == "number" and id > 0 and id <= 0x7fffffff and id % 1 == 0
end

function KatanaModEngine.new(config, env)
  return setmetatable({
    config = config, env = env, masterEnabled = false,
    triggerCount = 0, savedSlots = {}
  }, KatanaModEngine)
end

function KatanaModEngine:restoreSkillSlots()
  local ok = true
  for addr, saved in pairs(self.savedSlots) do
    local current = self.env.readSlot(addr)
    -- Do not overwrite a slot subsequently changed by the user or the game.
    if current == saved.original or
       (current == saved.applied and self.env.writeSlot(addr, saved.original)) then
      self.savedSlots[addr] = nil
    elseif current ~= nil and current ~= saved.applied then
      self.savedSlots[addr] = nil
      self.env.log("槽位已由游戏或用户更改，保留新值 " .. tostring(addr))
    else
      ok = false
      self.env.log("槽位不可读写，未恢复 " .. tostring(addr))
    end
  end
  return ok
end

function KatanaModEngine:applySkillSlots()
  local s = self.config.skills.shihogiri_direct
  local slots = self.config.skill_slot_table
  if not self.masterEnabled or not s.enabled or s.mode == "action_redirect" then
    return self:restoreSkillSlots()
  end
  if not valid(slots.shihogiri_skill_id) then return false end
  local plan = {}
  for _, stance in ipairs(stances) do
    local addr = slots["slot_" .. stance .. "_lb_x_addr"]
    if s.stances[stance] and addr and addr ~= "" then
      local current = self.env.readSlot(addr)
      if current == nil or plan[addr] then
        self.env.log("槽位不可读或重复 " .. tostring(addr))
        return false
      end
      plan[addr] = current
    end
  end
  for addr, current in pairs(plan) do
    local saved = self.savedSlots[addr]
    if saved and current ~= saved.applied then return false end
    self.savedSlots[addr] = {original = saved and saved.original or current,
                             applied = slots.shihogiri_skill_id}
    if not self.env.writeSlot(addr, slots.shihogiri_skill_id) then
      self:restoreSkillSlots()
      return false
    end
  end
  return next(plan) ~= nil
end

function KatanaModEngine:clearPending()
  self.env.writeCtrl(0x50, 0)
  self.env.writeCtrl(0x24, 0)
  self.pendingUntil, self.pendingKind = nil, nil
end

function KatanaModEngine:resetChain()
  self.swallow2StartMs, self.swallow2ExitMs, self.lastElapsed = nil, nil, nil
  self.buffered, self.fired = false, false
end

function KatanaModEngine:setMaster(enabled)
  self.masterEnabled = false
  self.env.writeCtrl(0x00, 0)
  self:clearPending()
  self:resetChain()
  if not self:restoreSkillSlots() then return false end
  if enabled then
    self.masterEnabled = true
    local mode = self.config.skills.shihogiri_direct.mode
    if not self:applySkillSlots() and mode == "slot_write" and self.config.skills.shihogiri_direct.enabled then
      self.env.log("槽位写入未生效，请确认武技 ID 和槽位地址。")
    end
    self.env.writeCtrl(0x00, 1)
  end
  return true
end

function KatanaModEngine:stanceAllowed()
  local p, allowed = self.config.pointers, self.config.skills.shihogiri_direct.stances
  if p.stance_offset < 0 then return allowed.high or allowed.mid or allowed.low end
  local value = self.env.readStance()
  if value == nil then return false end
  for _, name in ipairs(stances) do
    if value == p.stance_values[name] then return allowed[name] end
  end
  return false
end

function KatanaModEngine:target()
  local ids = self.config.action_ids
  local first, other = ids.yasha_thrust, ids.yasha_charge
  if not self.config.skills.giant_thrust.instant_thrust then first, other = other, first end
  return valid(first) and first or other
end

function KatanaModEngine:queue(id, now, kind, ttl)
  local env, p = self.env, self.config.pointers
  if self.pendingUntil then self:clearPending() end
  self.pendingUntil, self.pendingKind = now + ttl, kind
  -- Publish both fields together from the hook's point of view.
  local hooked = env.hasHook and env.hasHook()
  if hooked then env.writeCtrl(0x00, 0) end
  env.writeCtrl(0x24, id)
  if kind == "slash" then env.writeCtrl(0x50, 1) end
  if hooked then env.writeCtrl(0x00, 1) end
  if p.requested_action_id_offset >= 0 then env.writeRequested(id) end
  -- Without a dispatcher or request field the slash uses direct state testing.
  if kind ~= "slash" or (p.requested_action_id_offset < 0 and not hooked) then
    env.writeAction(id)
    if p.action_time_offset >= 0 then env.writeTime(0.0) end
  end
  self.triggerCount = self.triggerCount + 1
  if env.onTrigger then env.onTrigger(self.triggerCount) end
end

function KatanaModEngine:updateChain(now, input, action, target)
  local s = self.config.skills.giant_thrust
  local active = action == self.config.action_ids.swallow_wing_2
  local elapsed
  if active then
    local sec = self.config.pointers.action_time_offset >= 0 and self.env.readTime() or nil
    local measured = sec and sec >= 0 and sec * 1000 or nil
    if not self.swallow2StartMs or self.swallow2ExitMs or
       (measured and self.lastElapsed and measured + 30 < self.lastElapsed) then
      self:resetChain()
      self.swallow2StartMs = now - (measured or 0)
    end
    elapsed = measured or now - self.swallow2StartMs
    self.lastElapsed = elapsed
  elseif self.swallow2StartMs then
    self.swallow2ExitMs = self.swallow2ExitMs or now
    if now - self.swallow2ExitMs > s.linger_after_exit_ms then
      self:resetChain()
      return
    end
    elapsed = math.max(self.lastElapsed + now - self.swallow2ExitMs, now - self.swallow2StartMs)
  else
    return
  end
  if self.fired then return end
  local pressed = input:justPressed("Y")
  if elapsed < s.cancel_window_min_ms then
    if pressed and s.cancel_window_min_ms - elapsed <= s.preinput_buffer_ms then
      self.buffered = true
    end
    return
  end
  if active and elapsed > s.cancel_window_max_ms then
    self.buffered = false
    return
  end
  if pressed or self.buffered then
    self:queue(target, now, "thrust", s.override_ttl_ms)
    self.fired, self.buffered = true, false
    self.env.log("[巨型突刺] 燕返二 -> 夜叉一文字 已触发!")
  end
end

function KatanaModEngine:tick(nowMs, inputPoller)
  if not self.masterEnabled then return end
  local cfg, env = self.config, self.env
  local s, g = cfg.skills.shihogiri_direct, cfg.skills.giant_thrust
  local slash, target = cfg.action_ids.shihogiri_slash, self:target()
  local canSlash = s.enabled and s.mode ~= "slot_write" and valid(slash) and self:stanceAllowed()
  local canChain = g.enabled and valid(cfg.action_ids.swallow_wing_2) and valid(target)
  if self.pendingUntil and (nowMs >= self.pendingUntil or
     (self.pendingKind == "slash" and not canSlash) or
     (self.pendingKind == "thrust" and not canChain) or
     (env.readCtrl(0x24) == 0 and env.readCtrl(0x50) == 0)) then
    self:clearPending()
  end
  local action = env.readAction()
  if action == nil then
    self:resetChain()
    if self.pendingUntil then self:clearPending() end
    return
  end
  if canSlash and inputPoller:comboJustTriggered("LB+X", nowMs, 60) then
    self:queue(slash, nowMs, "slash", 300)
    env.log("[四方斩·三段直放] LB + X 已触发!")
  end
  if canChain then self:updateChain(nowMs, inputPoller, action, target)
  else self:resetChain() end
end

return KatanaModEngine
