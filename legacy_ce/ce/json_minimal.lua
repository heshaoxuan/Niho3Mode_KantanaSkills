-- Lua 5.3 JSON. Preserve nulls and distinguish decoded [] from {}.
local json = {}
local null, arrayMT = {}, {}

local escapes = {
    ['"'] = '\\"', ['\\'] = '\\\\', ['\b'] = '\\b', ['\f'] = '\\f',
    ['\n'] = '\\n', ['\r'] = '\\r', ['\t'] = '\\t',
}
local unescape = { ['/'] = '/' }
for raw, code in pairs(escapes) do unescape[code:sub(2)] = raw end

local function quote(s)
    assert(utf8.len(s), "invalid UTF-8 string")
    return '"' .. s:gsub('[%z\1-\31"\\]', function(c)
        return escapes[c] or string.format("\\u%04x", c:byte())
    end) .. '"'
end

local function finite(n)
    return n and n == n and math.abs(n) ~= math.huge
end

function json.encode(tbl, pretty)
    local stack = {}
    local function encode(v, depth)
        if v == nil or v == null then return "null" end
        local kind = type(v)
        if kind == "string" then return quote(v) end
        if kind == "boolean" then return tostring(v) end
        if kind == "number" then
            assert(finite(v), "non-finite JSON number")
            if math.type(v) == "integer" then return tostring(v) end
            return (string.format("%.17g", v):gsub(",", "."))
        end
        assert(kind == "table", "unsupported JSON type: " .. kind)
        assert(not stack[v] and depth < 128, "cyclic or deeply nested JSON")
        stack[v] = true

        local keys, count = {}, 0
        for k in pairs(v) do
            if type(k) == "string" then
                keys[#keys + 1] = k
            else
                assert(type(k) == "number" and math.tointeger(k) and k > 0, "bad JSON key")
                count = count + 1
            end
        end
        local array = count > 0 or getmetatable(v) == arrayMT
        local items, open, close = {}, "{", "}"
        if array then
            assert(#keys == 0, "mixed JSON keys")
            open, close = "[", "]"
            for i = 1, count do
                assert(v[i] ~= nil, "sparse JSON array")
                items[i] = encode(v[i], depth + 1)
            end
        else
            table.sort(keys)
            for i, key in ipairs(keys) do
                items[i] = quote(key) .. (pretty and ": " or ":") .. encode(v[key], depth + 1)
            end
        end
        stack[v] = nil
        if not pretty or #items == 0 then return open .. table.concat(items, ",") .. close end
        local indent = "\n" .. string.rep("  ", depth)
        local inner = indent .. "  "
        return open .. inner .. table.concat(items, "," .. inner) .. indent .. close
    end
    return encode(tbl, 0)
end

function json.decode(str)
    assert(type(str) == "string" and utf8.len(str), "expected UTF-8 JSON text")
    local i = 1
    local function fail(message)
        error("JSON byte " .. i .. ": " .. message, 0)
    end
    local function skip()
        i = str:find("[^ \t\n\r]", i) or #str + 1
    end
    local function take(c)
        if str:sub(i, i) ~= c then return false end
        i = i + 1
        return true
    end
    local function hex4()
        local hex = str:match("^%x%x%x%x", i)
        if not hex then fail("expected four hex digits") end
        i = i + 4
        return tonumber(hex, 16)
    end
    local function unicode()
        local cp = hex4()
        if cp >= 0xD800 and cp <= 0xDBFF then
            if not take("\\") or not take("u") then fail("missing low surrogate") end
            local low = hex4()
            if low < 0xDC00 or low > 0xDFFF then fail("invalid low surrogate") end
            cp = 0x10000 + (cp - 0xD800) * 0x400 + low - 0xDC00
        elseif cp >= 0xDC00 and cp <= 0xDFFF then
            fail("unpaired low surrogate")
        end
        return utf8.char(cp)
    end
    local function readString()
        if not take('"') then fail("expected string") end
        local parts = {}
        while true do
            local pos = str:find('[%z\1-\31"\\]', i)
            if not pos then fail("unterminated string") end
            parts[#parts + 1] = str:sub(i, pos - 1)
            i = pos
            if take('"') then return table.concat(parts) end
            if not take("\\") then fail("unescaped control character") end
            local code = str:sub(i, i)
            i = i + 1
            parts[#parts + 1] = code == "u" and unicode() or unescape[code] or fail("bad escape")
        end
    end
    local function digits()
        local _, last = str:find("^%d+", i)
        if not last then fail("expected decimal digit") end
        i = last + 1
    end
    local function number()
        local start = i
        take("-")
        if not take("0") then digits() end
        if take(".") then digits() end
        if take("e") or take("E") then
            if not take("+") then take("-") end
            digits()
        end
        local n = tonumber(str:sub(start, i - 1))
        if not finite(n) then fail("number out of range") end
        return n
    end
    local function value(depth)
        skip()
        local c = str:sub(i, i)
        if c == '"' then return readString() end
        if c == "-" or c:match("%d") then return number() end
        if str:sub(i, i+3) == "true" then i = i + 4 return true end
        if str:sub(i, i+4) == "false" then i = i + 5 return false end
        if str:sub(i, i+3) == "null" then i = i + 4 return null end
        if depth >= 128 then fail("too much nesting") end

        local array = take("[")
        if not array and not take("{") then fail("expected value") end
        local result, close = array and setmetatable({}, arrayMT) or {}, array and "]" or "}"
        skip()
        if take(close) then return result end
        repeat
            skip()
            local key = #result + 1
            if not array then
                key = readString()
                if result[key] ~= nil then fail("duplicate key") end
                skip()
                if not take(":") then fail("expected ':'") end
            end
            result[key] = value(depth + 1)
            skip()
        until not take(",")
        if not take(close) then fail("expected '" .. close .. "'") end
        return result
    end

    local result = value(0)
    skip()
    if i <= #str then fail("trailing content") end
    return result
end

return json
