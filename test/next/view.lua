-- The harness's probe of view.py: lockstep.lua, and at the end of every tenth pass the
-- memory of the sprites and of the tilemap goes to FRED_VIEW/PASS.txt.
local pinesy = ...
assert(loadfile(os.getenv("FRED_LOCKSTEP")))(pinesy)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("FRED_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local function item(name) return emu.item(m.devices[":sprites"].items["0/:sprites:" .. name]) end
local function hex(s) return (s:gsub(".", function(c) return string.format("%02x", c:byte()) end)) end
local function bytes(it) local t = {} for i = 0, it.count - 1 do t[#t + 1] = string.format("%02x", it:read(i)) end return table.concat(t) end
VIEW = {}
VIEW.go = emu.add_machine_frame_notifier(function()
    if VIEW.set or m.time:as_double() < 12.5 then return end
    VIEW.set = true
    local pass, started = -1, false
    VIEW.level = mem:install_write_tap(at.treasures, at.treasures, "view level", function() started = true end)
    VIEW.pass = mem:install_write_tap(at.pass_no, at.pass_no, "view", function()
        if not started then return end
        pass = pass + 1                         -- this one begins, so the last one is complete
        if pass == 0 or pass % 10 ~= 0 then return end
        local f = io.open(string.format("%s/%d.txt", os.getenv("FRED_VIEW"), pass - 1), "w")
        f:write(bytes(item("attr_ram")), "\n", bytes(item("pattern_ram")), "\n", hex(pinesy.ram_read(0x40000 + 10 * 0x2000, 0x1B00)), "\n",
            hex(pinesy.ram_read(0x40000 + 11 * 0x2000, 0xA00)), "\n",
            mem:read_u8(at.scroll_x) | mem:read_u8(at.scroll_x + 1) << 8, " ", mem:read_u8(at.scroll_y), "\n")
        f:close()
    end)
end)
