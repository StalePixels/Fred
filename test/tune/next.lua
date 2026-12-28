-- The harness's probe of tune.py: each sample of the sound, and F at each interrupt.
--   FRED_MAP, FRED_WAVES   the link map, the file to write
--   FRED_TUNE              best, out, end or key    FRED_FROM  the second to start at
--   FRED_TOP               1: the level starts below the way out
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("FRED_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("FRED_WAVES"), "w"))
local from = tonumber(os.getenv("FRED_FROM"))
T = {}
if os.getenv("FRED_TOP") == "1" then
    T.top = emu.add_machine_frame_notifier(function()
        if T.on or m.time:as_double() < 12 then return end
        T.on = mem:install_write_tap(at.map_asked, at.map_asked, "top", function(_, v)
            if v == 0 and mem:read_u8(at.fred + 1) == 155 then
                mem:write_u8(at.fred, mem:read_u8(at.exit_x) * 4); mem:write_u8(at.fred + 1, 5)
            end
        end)
    end)
end
T.go = emu.add_machine_frame_notifier(function()
    if T.set or m.time:as_double() < from then return end
    T.set = true
    if os.getenv("FRED_TUNE") == "end" then
        mem:write_u8(at.fred + 8, 0); mem:write_u8(at.fred + 9, 1)
        mem:write_u8(at.things + 842, mem:read_u8(at.fred) + 1); mem:write_u8(at.things + 843, mem:read_u8(at.fred + 1) + 1)
    end
    T.ticks = mem:install_write_tap(at.ticks, at.ticks, "ticks", function() out:write("F\n") end)
    T.wave = mem:install_write_tap(at.wave, at.wave + 1023, "wave", function(_, v) out:write(string.format("%d\n", v)) end)
end)
T.stop = emu.add_machine_stop_notifier(function() out:close() end)
