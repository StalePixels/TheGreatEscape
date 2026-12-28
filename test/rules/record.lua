-- Runs the original in MAME's Spectrum with a list of moves on a Kempston joystick, and writes
-- its memory from 0x5B00 to 0xFFFF after each pass. ESCAPE_MEMORY is the file from
-- tools/map/memory.py, ESCAPE_STATES the file to write, and
-- ESCAPE_ROM one for the first 16 bytes of the ROM.
local cpu = manager.machine.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local MOVES = { 1, 1, 9, 8, 0, 4, 6, 2, 10, 24, 1, 5, 0, 8, 2, 20, 4, 4, 9, 18, 8, 0, 0, 17 }
local out = io.open(os.getenv("ESCAPE_STATES"), "wb")
local frames, pass, seen, busy = 0, 0, false, false
JOY = io_space:install_read_tap(0, 0xFFFF, "joy", function(a) if (a & 0xFF) == 0x1F then return MOVES[pass // 9 % #MOVES + 1] end end)
-- The loop starts with a look at the morale. 0x9DCF reads it, and nothing before it changes the state.
TOP = mem:install_read_tap(0xA13C, 0xA13C, "top", function()
    local pc = cpu.state["PC"].value
    if busy or frames < 150 or pc < 0x9DCF or pc > 0x9DD2 then return end
    busy = true         -- the copy reads this byte, too
    if seen then out:write(mem:read_range(0x5B00, 0xFFFF, 8)) pass = pass + 1 end
    seen, busy = true, false
end)
START = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames ~= 150 then return end
    local r = io.open(os.getenv("ESCAPE_ROM"), "wb") r:write(mem:read_range(0, 15, 8)) r:close()
    local f = io.open(os.getenv("ESCAPE_MEMORY"), "rb") local d = f:read("a") f:close()
    for a = 0x4000, 0xFFFF do mem:write_u8(a, d:byte(a + 1)) end
    for i = 0, 73 do mem:write_u8(0xF075 + i, d:byte(0xFE7E + i + 1)) end      -- the reader of the joystick, as the menu puts it there
    cpu.state["PC"].value = 0xF17D cpu.state["SP"].value = 0xFFFE cpu.state["IFF1"].value = 0
end)
