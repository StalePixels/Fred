-- Runs the original in a 48K Spectrum in MAME, from the bytes of the tape, and
-- writes its state at each pass of the main loop, as host.c does.
--   FRED_TAP, FRED_LOG, FRED_KEYS    the tape, the file to write, a byte for each pass
--   FRED_SEEDS, FRED_ROW, FRED_LEVEL, FRED_PASSES   as for host.c
--   FRED_SOUND   not empty: the times when the speaker goes on and off
--   FRED_SNAP    passes to save a picture at, with commas
-- Nothing of the original is different but the menu, how it gets its keys, and
-- the start of its random numbers.
local out = assert(io.open(os.getenv("FRED_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local function file(n) local f = assert(io.open(os.getenv(n), "rb")); local s = f:read("a"); f:close(); return s end
local tape, keys = file("FRED_TAP"), file("FRED_KEYS")
local PASSES = tonumber(os.getenv("FRED_PASSES"))
local seeds, snaps = {}, {}
for n in os.getenv("FRED_SEEDS"):gmatch("[^,]+") do seeds[#seeds + 1] = tonumber(n) end
for n in (os.getenv("FRED_SNAP") or ""):gmatch("%d+") do snaps[tonumber(n)] = true end
local function rd(a) return mem:read_u8(a) end
local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end

local stopped, pass, key, nlevel = false, 0, 0, 0
local function finish(why)
    if stopped then return end
    stopped = true
    if why then out:write(why, "\n") end
    out:close(); m:exit()
end

local KINDS = { { "R", 0xbf66, 9, 0x68e8 }, { "D", 0xc182, 9, 0x68e9 }, { "G", 0xbc00, 29, 0x68e7 }, { "M", 0xc39e, 29, 0x6d91 },
    { "B", 0xc704, 17, 0x6d8d }, { "L", 0xc9ac, 9, 0x6d92 }, { "S", 0xcbc8, 38, 0x6d8f } }
local function hex(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.format("%02x", rd(a + i)) end return table.concat(t) end

local function pass_start()
    if stopped then return end
    if fresh then
        fresh = false
        out:write(string.format("L %d %d", rd(0x65bb), rd(0x91fe)))
        for i = 0, 1055 do out:write(i % 32 == 0 and " " or "", rd(0xe000 + i)) end
        out:write("\n")
    end
    local t = { "P", pass, string.format("%04x", rd(0x628d) | rd(0x628e) << 8), "F", rd(0x6628), rd(0x6629), rd(0x6516),
        rd(0x6514) == 0x14 and 1 or 0, rd(0x6513), rd(0x6648), rd(0x8cc0), rd(0x8cbf), rd(0x8cbd), "B", rd(0x8cbc) }
    if rd(0x8cbc) ~= 0 then for i = 0, 2 do t[#t + 1] = rd(0x8cad + i) end end
    t[#t + 1] = "S " .. rd(0x65db) .. rd(0x65dc) .. rd(0x65dd) .. rd(0x65de) .. rd(0x65df) .. rd(0x65e0)
    t[#t + 1] = rd(0xaff4)
    for _, k in ipairs(KINDS) do
        local s = k[1]
        for i = 0, rd(k[4]) - 1 do s = s .. hex(k[2] + i * k[3], k[1] == "S" and 6 or 5) end
        t[#t + 1] = s
    end
    local s = ""
    for i = 0, rd(0x9202) - 1 do s = s .. hex(0xd11f + 11 * i, 3) end
    t[#t + 1] = "I " .. s
    s = ""
    for i = 0, 10 do s = s .. (rd(0xd03e + 15 * i) >= 128 and hex(0xd03c + 15 * i, 3) or "-") end
    t[#t + 1] = "U " .. s
    out:write(table.concat(t, " "), "\n")
    out:write(string.format("T %.7f\n", m.time:as_double()))
    if snaps[pass] then m.video:snapshot() end
    key = keys:byte(pass + 1) or 0
    if pass == PASSES then finish() end
    pass = pass + 1
end

local function start()
    for i = 0, 30765 do if i < 0x1c00 or i > 0x1d20 then mem:write_u8(0x4000 + i, tape:byte(476 + i)) end end
    local row, level = tonumber(os.getenv("FRED_ROW")), tonumber(os.getenv("FRED_LEVEL")) - 1
    put(0x7f48, 0xfe, 0x20)
    put(0x76ca, 0xcd, 0x00, 0x5b, 0, 0, 0, 0)
    put(0x5b00, 0x3e, level, 0x32, 0xbb, 0x65, 0x3e, row, 0x32, 0xe8, 0xaf, 0xc9)
    put(0x5b40, 0x3e, 2, 0xcd, 0x01, 0x16, 0xcd, 0xb0, 0x60, 0xc3, 0xb9, 0x76)
    put(0x61cd, 0)                                              -- the seed: inc de goes to 0x5B60
    put(0x61c9, 0xcd, 0x60, 0x5b, 0)
    put(0x5b60, 0xed, 0x5b, 0xf0, 0x5b, 0xed, 0x53, 0x8d, 0x62, 0xc9)
    put(0x61cd, 0x13)
    -- the keys Q W E R T: the original has them as left, right, down, up, fire
    taps = { io_space:install_read_tap(0, 0xffff, "keys", function(a, v)
        if a == 0xfbfe then
            local k = 0
            if key & 1 > 0 then k = k | 8 end
            if key & 2 > 0 then k = k | 4 end
            if key & 4 > 0 then k = k | 1 end
            if key & 8 > 0 then k = k | 2 end
            if key & 16 > 0 then k = k | 16 end
            return 0xff & ~k
        end
    end),
    mem:install_write_tap(0x68e0, 0x68e0, "pass", function(_, v) if cpu.state["CURPC"].value == 0x77f8 then pass_start() end end),
    -- In a pass the original can read random numbers past the end of the ROM, from
    -- the screen. Here they come from the start of the ROM, as in the new rules.
    mem:install_read_tap(0x4000, 0x43ff, "random", function(a)
        local pc = cpu.state["CURPC"].value
        if pc >= 0x6de6 and pc < 0x9100 then return rd(a & 0x3fff) end
    end),
    mem:install_read_tap(0x5bf0, 0x5bf1, "seed", function(a)
        if a == 0x5bf0 then nlevel = nlevel + 1; fresh = true end
        local s = seeds[nlevel]
        if not s then finish(); s = 0 end
        return a == 0x5bf0 and s & 255 or s >> 8
    end),
    mem:install_read_tap(0xaffe, 0xaffe, "noise", function(_, v)
        if cpu.state["CURPC"].value == 0x79ee and not stopped then out:write(string.format("N %02x\nn %.7f\n", v, m.time:as_double())) end
    end),
    mem:install_write_tap(0xaffe, 0xaffe, "noise end", function(_, v)
        if cpu.state["CURPC"].value == 0x7ab6 and not stopped then out:write(string.format("e %.7f\n", m.time:as_double())) end
    end),
    mem:install_write_tap(0x643a, 0x643a, "end", function(_, v)
        if stopped then return end
        local pc = cpu.state["CURPC"].value
        if pc == 0x7bd9 then finish("DEAD") end
    end),
    mem:install_read_tap(0xaff2, 0xaff2, "out", function() out:write(string.format("OUT\nt %.7f\n", m.time:as_double())) end) }
    if (os.getenv("FRED_SOUND") or "") ~= "" then
        taps[#taps + 1] = io_space:install_write_tap(0, 0xffff, "speaker", function(a, v)
            if a & 1 == 0 and not stopped then out:write(string.format("O %d %.8f\n", v >> 4 & 1, m.time:as_double())) end
        end)
    end
    cpu.state["SP"].value = 0xdea8
    cpu.state["PC"].value = 0x5b40
end

local frames, last, last_frame = 0, -1, 0
ticks = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if pass ~= last then last, last_frame = pass, frames end
    if frames == 110 then start(); last_frame = frames end
    if frames > 110 and frames - last_frame > 1500 then finish("STOPPED " .. string.format("%04x", cpu.state["PC"].value)) end
end)
