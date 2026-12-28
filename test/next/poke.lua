-- The harness's probe of scenes.py: writes variables of the program at set times.
--   FRED_MAP    the link map      FRED_POKES  "SECONDS NAME OFFSET VALUE", with ;
--               VALUE is a number, or NAME:OFFSET:TIMES:PLUS of another variable
--   FRED_WATCH  names of bytes to print at each second, with ,
--   FRED_TOP    1: each level starts below the way out
--   FRED_LEVEL  the first level of a game
--   FRED_LOADING  a file for the pixels of Layer 2 when the start-up shows them
local pinesy = ...
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("FRED_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local pokes = {}
for t, n, o, v in (os.getenv("FRED_POKES") or ""):gmatch("([%d.]+) ([%w_]+) (%d+) ([^; ]+)") do
    pokes[#pokes + 1] = { tonumber(t), assert(at[n], n) + tonumber(o), v }
end
local function value(v)
    local n, o, k, p = v:match("^([%w_]+):(%d+):(%d+):(%-?%d+)$")
    return n and (mem:read_u8(at[n] + o) * k + p) & 255 or tonumber(v)
end
local loading, last = os.getenv("FRED_LOADING") or "", 0
FRAMES = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    while pokes[1] and now >= pokes[1][1] do
        mem:write_u8(pokes[1][2], value(pokes[1][3]))
        table.remove(pokes, 1)
    end
    if (os.getenv("FRED_TOP") or "") ~= "" and now > 12 and not TOP then
        -- the end of level_new
        TOP = mem:install_write_tap(at.map_asked, at.map_asked, "top", function(_, v)
            if v == 0 and mem:read_u8(at.fred + 1) == 155 then
                mem:write_u8(at.fred, mem:read_u8(at.exit_x) * 4)
                mem:write_u8(at.fred + 1, 5)
            end
        end)
    end
    local first = tonumber(os.getenv("FRED_LEVEL") or "")
    if first and now > 12 and not FIRST then
        -- game_new writes 0, level_new adds 1
        FIRST = mem:install_write_tap(at.level, at.level_row, "level", function(a, v)
            if v == 0 and (a == at.level or a == at.level_row) then return first - 1 end
        end)
    end
    if loading ~= "" and now > 8.8 then
        local f = io.open(loading, "wb")
        for p = 18, 23 do f:write(pinesy.ram_read(0x40000 + p * 0x2000, 0x2000)) end
        f:close()
        loading = ""
    end
    if os.getenv("FRED_WATCH") and now - last >= 1 then
        last = now
        local t = {}
        for n in os.getenv("FRED_WATCH"):gmatch("[^,]+") do t[#t + 1] = n .. "=" .. mem:read_u8(at[n]) end
        print(string.format("W %.1f pc=%04x %s", now, m.devices[":maincpu"].state["PC"].value, table.concat(t, " ")))
    end
end)
