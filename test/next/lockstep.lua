-- The harness's probe of lockstep.py: gives the program on the Next the keys and the
-- random numbers of a game of test/rules/run.py, and writes its state at each pass as
-- host.c does, and how long its passes and pictures take.
--   FRED_MAP, FRED_OUT, FRED_KEYS, FRED_SEEDS, FRED_ROW, FRED_LEVEL, FRED_PASSES
--   FRED_ROM  the ROM of the Spectrum: the program must have the same
--   FRED_60  1: the video runs at 60 Hz     FRED_WORST  1: every thing stays near Fred
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("FRED_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local f = assert(io.open(os.getenv("FRED_KEYS"), "rb")); local keys = f:read("a"); f:close()
local seeds = {}
for n in os.getenv("FRED_SEEDS"):gmatch("[^,]+") do seeds[#seeds + 1] = tonumber(n) end
local PASSES = tonumber(os.getenv("FRED_PASSES"))
local out = assert(io.open(os.getenv("FRED_OUT"), "w"))
local function rd(a) return mem:read_u8(a) end
local function hex(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.format("%02x", rd(a + i)) end return table.concat(t) end

local pass, level, stopped, fresh = 0, 0, false, false
local pictures, frames, late, most = 0, 0, 0, 0
local FIRST = { 0, 60, 120, 150, 180, 220, 280 }
local function dump()
    local fr = at.fred
    if fresh then
        fresh = false
        out:write(string.format("L %d %d", rd(at.level), rd(at.exit_x)))
        for i = 0, 1055 do out:write(i % 32 == 0 and " " or "", rd(at.maze + i)) end
        out:write("\n")
    end
    local t = { "P", pass, string.format("%04x", rd(at.random_at) | rd(at.random_at + 1) << 8), "F" }
    for _, o in ipairs { 0, 1, 2, 3, 4, 6, 8, 9, 10 } do t[#t + 1] = rd(fr + o) end
    t[#t + 1] = "B " .. rd(at.bullet + 3)
    if rd(at.bullet + 3) ~= 0 then for i = 0, 2 do t[#t + 1] = rd(at.bullet + i) end end
    t[#t + 1] = "S " .. hex(at.score, 6):gsub("0(.)", "%1")
    t[#t + 1] = rd(at.treasures)
    for k = 1, 7 do
        local s = ("RDGMBLS"):sub(k, k)
        for i = 0, rd(at.count_of + k - 1) - 1 do s = s .. hex(at.things + 7 * (FIRST[k] + i), k == 7 and 6 or 5) end
        t[#t + 1] = s
    end
    local s = ""
    for i = 0, rd(at.items_n) - 1 do s = s .. hex(at.items + 3 * i, 3) end
    t[#t + 1] = "I " .. s
    s = ""
    for i = 0, 10 do
        local p = at.puffs + 3 * i
        s = s .. (rd(p + 2) >= 128 and string.format("%02x%02x%02x", rd(p) + 1 & 255, rd(p + 1), rd(p + 2)) or "-")
    end
    t[#t + 1] = "U " .. s
    out:write(table.concat(t, " "), "\n")
end

-- The worst scene: things of every kind around Fred, in all passes.
local function crowd()
    local x, y = rd(at.fred), rd(at.fred + 1)
    for k = 1, 7 do
        for i = 0, math.min(rd(at.count_of + k - 1), 6) - 1 do
            local p = at.things + 7 * (FIRST[k] + i)
            mem:write_u8(p + 2, (x + (i * 7 + k * 3) % 24 - 10) & 255)
            mem:write_u8(p + 3, (y + (i * 5 + k * 4) % 20 - 8) & 255)
        end
    end
    mem:write_u8(at.fred + 8, 5)
end

local n60 = 0
T = {}
if os.getenv("FRED_60") == "1" then
    T.sixty = emu.add_machine_frame_notifier(function()
        n60 = n60 + 1
        if n60 ~= 370 then return end           -- NextZXOS is up, the program is not
        io_space:write_u8(0x243b, 5)
        io_space:write_u8(0x253b, io_space:read_u8(0x253b) | 4)
    end)
end
local function finish()
    if stopped then return end
    stopped = true
    out:write(string.format("END %d pictures in %d frames of %.3f ms, %d late, the longest %.2f ms\n", pictures, frames,
        (T.last - T.first) / (frames - 1) * 1000, late, most * 1000))
    out:close()
end
T.go = emu.add_machine_frame_notifier(function()
    if T.set or m.time:as_double() < 12 then return end
    T.set = true
    T.level = mem:install_write_tap(at.treasures, at.treasures, "level", function(_, v)
        if v ~= 0 or stopped or fresh then return end
        level = level + 1
        fresh = true
        if level == 1 then
            local r = assert(io.open(os.getenv("FRED_ROM"), "rb")); local rom = r:read("a"); r:close()
            local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
            local got = ram:read_block(0x40000 + 44 * 0x2000, 16384)
            -- where the program would start by itself
            out:write(string.format("SEED %d %d\n", rd(at.random_at + 1), rd(at.random_at)))
            out:write("ROM ", got == rom and "the same" or "another", "\n")
        end
        if not seeds[level] then finish() return end
        mem:write_u8(at.random_at, seeds[level] & 255); mem:write_u8(at.random_at + 1, seeds[level] >> 8)
        if level == 1 then
            mem:write_u8(at.level, tonumber(os.getenv("FRED_LEVEL")) - 1)
            mem:write_u8(at.level_row, tonumber(os.getenv("FRED_ROW")))
        end
    end)
    T.pass = mem:install_write_tap(at.fred + 7, at.fred + 7, "pass", function(_, v)
        if v ~= 0 or stopped or level == 0 then return end
        if rd(at.fred + 7) == 0 and T.done == pass then return end
        dump()
        out:write(string.format("T %.7f %d\n", m.time:as_double(), rd(at.pass_long) | rd(at.pass_long + 1) << 8))
        if (os.getenv("FRED_WORST") or "") ~= "" then crowd() end
        if pass == PASSES then finish() end
        pass = pass + 1
    end)
    T.keys = io_space:install_read_tap(0, 0xffff, "keys", function(a, v)
        if a == 0xfbfe and level > 0 and not stopped then
            local k, b = keys:byte(pass + 1) or 0, 0
            if k & 1 > 0 then b = b | 8 end
            if k & 2 > 0 then b = b | 4 end
            if k & 4 > 0 then b = b | 1 end
            if k & 8 > 0 then b = b | 2 end
            if k & 16 > 0 then b = b | 16 end
            return 0xff & ~b
        end
    end)
    -- a picture is ready; the interrupt takes it
    local since
    T.ticks = mem:install_write_tap(at.ticks, at.ticks, "ticks", function()
        if pass < 2 or stopped then return end
        frames = frames + 1
        if not T.fresh_picture then late = late + 1 end
        T.fresh_picture = false
        since = m.time:as_double()
        T.first, T.last = T.first or since, since
    end)
    T.ready = mem:install_write_tap(at.picture_ready, at.picture_ready, "ready", function(_, v)
        if v == 1 and pass >= 2 and not stopped then
            pictures = pictures + 1
            T.fresh_picture = true
            if since then most = math.max(most, m.time:as_double() - since) end
        end
    end)
end)
