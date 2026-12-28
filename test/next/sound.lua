-- The harness's probe of sound.py: lockstep.lua, and the samples that each pass makes.
--   FRED_WAVES  the file to write: "W PASS SAMPLES"
local pinesy = ...
assert(loadfile(os.getenv("FRED_LOCKSTEP")))(pinesy)
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("FRED_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("FRED_WAVES"), "w"))
SOUND = {}
SOUND.go = emu.add_machine_frame_notifier(function()
    if SOUND.set or m.time:as_double() < 13.5 then return end
    SOUND.set = true
    local pass, t = 0, {}
    SOUND.pass = mem:install_write_tap(at.pass_no, at.pass_no, "pass", function()
        out:write("W ", pass - 1, " ", table.concat(t), "\n")
        pass, t = pass + 1, {}
    end)
    SOUND.wave = mem:install_write_tap(at.wave, at.wave + 1023, "wave", function(_, v) t[#t + 1] = string.format("%02x", v) end)
end)
SOUND.stop = emu.add_machine_stop_notifier(function() out:close() end)
