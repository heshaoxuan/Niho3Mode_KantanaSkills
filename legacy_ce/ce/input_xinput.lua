-- CE controller samples and optional keyboard/mouse bindings share one edge detector.
local XInputPoller = {}
XInputPoller.__index = XInputPoller

local buttons = {
    { "LB", "GAMEPAD_LEFT_SHOULDER",  0x0100 },
    { "RB", "GAMEPAD_RIGHT_SHOULDER", 0x0200 },
    { "X",  "GAMEPAD_X",              0x4000 },
    { "Y",  "GAMEPAD_Y",              0x8000 },
    { "A",  "GAMEPAD_A",              0x1000 },
    { "B",  "GAMEPAD_B",              0x2000 },
}

local function pressed(v)
    return v == true or (type(v) == "number" and v ~= 0)
end

local function sample(fn, slot)
    if not fn then return nil end
    local ok, state = pcall(fn, slot)
    if ok and type(state) == "table" then return state end
end

function XInputPoller.new(getStateFn, keyboardFn)
    return setmetatable({
        getState = getStateFn or getXBox360ControllerState,
        keyboard = keyboardFn,
        down = {}, rising = {},
    }, XInputPoller)
end

function XInputPoller:update(nowMs)
    local pad
    if self.slot ~= nil then
        pad = sample(self.getState, self.slot)
        if not pad then
            self.slot = nil
            self.lastProbe = nowMs
        end
    elseif not self.lastProbe or nowMs < self.lastProbe or nowMs - self.lastProbe >= 1000 then
        self.lastProbe = nowMs
        for slot = 0, 3 do
            pad = sample(self.getState, slot)
            if pad then
                self.slot = slot
                break
            end
        end
    end

    local keys = sample(self.keyboard)
    local mask = math.tointeger(pad and pad.wButtons or 0) or 0
    for _, button in ipairs(buttons) do
        local key, field, bit = button[1], button[2], button[3]
        local v = pad and pad[field]
        if v == nil then v = (mask & bit) ~= 0 end
        local down = pressed(v) or pressed(keys and keys[key])
        self.rising[key] = down and not self.down[key]
        self.down[key] = down
    end
    if self.rising.X then self.pendingX = nowMs end
    if not self.down.X then self.pendingX = nil end
    return self
end

function XInputPoller:isDown(btn)
    return self.down[btn] == true
end

function XInputPoller:justPressed(btn)
    return self.rising[btn] == true
end

function XInputPoller:comboJustTriggered(combo, nowMs, chordToleranceMs)
    if combo ~= "LB+X" or not self.pendingX or not self.down.LB then return false end
    local age = nowMs - self.pendingX
    if self.rising.X or (self.rising.LB and age >= 0 and age <= (chordToleranceMs or 60)) then
        -- Consume the X edge even when LB is released and pressed again immediately.
        self.pendingX = nil
        return true
    end
    return false
end

function XInputPoller:describe()
    local held = {}
    for _, button in ipairs(buttons) do
        if self.down[button[1]] then held[#held + 1] = button[1] end
    end
    local status = self.slot and ("XInput #" .. self.slot) or "XInput 离线"
    return status .. "  " .. (#held == 0 and "-" or table.concat(held, "+"))
end

return XInputPoller
