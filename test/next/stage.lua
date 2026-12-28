-- A probe that sets up a scene. ESCAPE_STAGE has steps, with semicolons between them. T is in seconds:
--   T poke NAME+OFFSET VALUE     a byte of a variable, by its name in the link map
--   T word NAME+OFFSET VALUE     two bytes
--   T block ADDRESS VALUE        a byte of the original's memory below 0x9B00
--   T print NAME+OFFSET COUNT    some bytes of a variable, to the log
--   T down KEY    T up KEY       a key of the keyboard, by its name in MAME
--   T type TEXT                  keys, as in a scenario of the harness
--   T start                      from the menu into a game with the Kempston joystick
--   T joy BITS                   the joystick: right 1, left 2, down 4, up 8, fire 16
--   T go ROOM X Y H              the hero is there from the next pass on, as through a door
--   T state                      a line with the program counter and the main numbers
--   T crowd X Y                  seven people walk about at x, y of the map
--   T replay EVERY               the joystick follows a list of moves by the number of the pass, and the state goes to
--                                the log at each pass that EVERY divides. replay.c plays the same moves
--   T ay SECONDS                 what goes to the AY: time in T-states of 3.5 MHz, register, value. ay.py judges it
--   T log SECONDS                a line for each second with pictures and passes
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at, keys, steps = {}, {}, {}
for l in io.lines(os.getenv("ESCAPE_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
    a = l:match("^figures_c__used%s+= %$(%x+) ;")
    if a then at.figures_made = tonumber(a, 16) end
end
for _, p in pairs(m.ioport.ports) do for n, f in pairs(p.fields) do keys[n] = f end end
local function key(k, v)
    for n, f in pairs(keys) do
        if n:lower() == k:lower() or n:lower():match("^" .. k:lower() .. "%s") then f:set_value(v) end
    end
end
for s in os.getenv("ESCAPE_STAGE"):gmatch("[^;]+") do
    local w = {}
    for x in s:gmatch("%S+") do w[#w + 1] = x end
    if w[1] then
        if w[2] == "start" then
            local t = tonumber(w[1])
            steps[#steps + 1] = { t, "type", "2" }
            steps[#steps + 1] = { t + .5, "type", "0" }
        else steps[#steps + 1] = w end
    end
end
table.sort(steps, function(a, b) return tonumber(a[1]) < tonumber(b[1]) end)
local function where(x)
    local n, o = x:match("^([%w_]+)%+?(%d*)$")
    return at[n] + (tonumber(o) or 0)
end
local pinesy = ...
local io_space = cpu.spaces["io"]
local logging, last, joy = 0, 0, nil
local every
local MOVES = { 1, 1, 9, 8, 0, 4, 6, 2, 10, 24, 1, 5, 0, 8, 2, 20, 4, 4, 9, 18, 8, 0, 0, 17 }
JOY = io_space:install_read_tap(0, 0xFFFF, "joy", function(a, d)
    if (a & 0xFF) ~= 0x1F then return end
    if every then return MOVES[mem:read_u16(at.passes_made) // 9 % #MOVES + 1] end
    if joy then return joy end
end)
local function hex(a, n)
    local o = {}
    for i = 0, n - 1 do o[#o + 1] = string.format("%02x", mem:read_u8(a + i)) end
    return table.concat(o)
end
local ay_until, ay_reg = 0, 0
AY = io_space:install_write_tap(0, 0xFFFF, "ay", function(a, d)
    if a == 0xFFFD then ay_reg = d
    elseif a == 0xBFFD then
        local t = m.time:as_double()
        if t < ay_until then print(string.format("harness: stage ay %.0f %d %d", t * 3500000, ay_reg, d)) end
    end
end)
PASS = mem:install_write_tap(at.passes_made, at.passes_made, "pass", function()
    if not every then return end
    local n = mem:read_u16(at.passes_made) + 1
    if n == 1 or n % every == 0 then
        print("harness: stage replay " .. n .. " " .. hex(at.actors, 8 * 28) .. " " .. hex(at.g, 51) .. " " .. hex(0x7612 - 0x5B00, 294) .. " " .. hex(at.text, 39))
    end
end)
local function go(room, x, y, h)
    -- hero is actors[0]: 14, 16, 18 are x, y, h and 26 is his room; g.room is g+0. The rules do the rest at a pass.
    mem:write_u8(at.test_go + 1, x) mem:write_u8(at.test_go + 2, y) mem:write_u8(at.test_go + 3, h) mem:write_u8(at.test_go, room)
end
STAGE = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    while steps[1] and t >= tonumber(steps[1][1]) do
        local w = table.remove(steps, 1)
        local v = tonumber(w[3])
        if w[2] == "poke" then mem:write_u8(where(w[3]), tonumber(w[4]))
        elseif w[2] == "word" then mem:write_u16(where(w[3]), tonumber(w[4]))
        elseif w[2] == "block" then mem:write_u8(tonumber(w[3]) - 0x5B00, tonumber(w[4]))
        elseif w[2] == "print" then
            local o = {}
            for i = 0, tonumber(w[4]) - 1 do o[#o + 1] = string.format("%02x", mem:read_u8(where(w[3]) + i)) end
            print("harness: stage " .. w[1] .. " " .. w[3] .. " " .. table.concat(o, " "))
        elseif w[2] == "type" then pinesy.type(w[3])
        elseif w[2] == "down" then key(w[3], 1)
        elseif w[2] == "up" then key(w[3], 0)
        elseif w[2] == "joy" then joy = v
        elseif w[2] == "go" then go(v, tonumber(w[4]), tonumber(w[5]), tonumber(w[6]))
        elseif w[2] == "crowd" then
            local y = tonumber(w[4])
            for i = 0, 6 do
                local p = 0x7612 - 0x5B00 + 7 * ((i < 4 and 12 or 16) + i)
                for k, b in ipairs({ 0, v + i % 3, y + i // 3, 3, 255, 8 }) do mem:write_u8(p + k, b) end
            end
        elseif w[2] == "replay" then every = v
        elseif w[2] == "ay" then ay_until = t + v
        elseif w[2] == "state" then
            print(string.format("harness: stage %.2f pc %04x sp %04x pictures %d passes %d room %d map %d,%d", t, cpu.state["PC"].value, cpu.state["SP"].value,
                mem:read_u16(at.pictures_made), mem:read_u16(at.passes_made), mem:read_u8(at.g), mem:read_u8(at.g + 2), mem:read_u8(at.g + 3)))
        elseif w[2] == "log" then logging = t + v
        elseif w[2] == "sixty" then
            io_space:write_u8(0x243B, 5)
            io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
        end
    end
    if t < logging and t - last >= 1 then
        last = t
        print(string.format("harness: log %.2f pictures %d passes %d most %d room %d", t, mem:read_u16(at.pictures_made), mem:read_u16(at.passes_made), mem:read_u8(at.frames_most), mem:read_u8(at.g)))
        mem:write_u8(at.frames_most, 0)
    end
end)
-- With ESCAPE_TIMES: how long the parts of a turn take, in thousands of T-states at 28 MHz, each second.
if os.getenv("ESCAPE_TIMES") then
    local mark, sum = nil, {}
    local function tick(n)
        local t = m.time:as_double()
        if mark then
            local s = sum[n] or { 0, 0, 0 }
            local d = (t - mark) * 28000
            sum[n] = { s[1] + d, s[2] + 1, math.max(s[3], d) }
        end
        mark = t
    end
    T1 = mem:install_write_tap(at.passes_made, at.passes_made, "t1", function() tick("rules") end)
    T2 = mem:install_write_tap(at.arg, at.arg, "t2", function() tick("before") end)
    T3 = mem:install_write_tap(at.figures_made, at.figures_made, "t3", function()
        local pc = cpu.state["PC"].value
        if pc >= 0xC000 then tick("frame") end
    end)
    T4 = mem:install_write_tap(at.pictures_made, at.pictures_made, "t4", function() tick("wait and send") end)
    local shown = 0
    T5 = emu.add_machine_frame_notifier(function()
        local t = m.time:as_double()
        if t - shown < 1 then return end
        shown = t
        local o = {}
        for n, s in pairs(sum) do o[#o + 1] = string.format("%s %.0f, most %.0f", n, s[1] / s[2], s[3]) end
        table.sort(o)
        print(string.format("harness: stage %.1f times: ", t) .. table.concat(o, "; "))
        sum = {}
    end)
end
