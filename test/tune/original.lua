-- Runs one long sound of the original in a 48K Spectrum in MAME, and writes the times
-- when the speaker changes: "O LEVEL SECONDS".
--   FRED_TAP, FRED_LOG    the tape, the file to write
--   FRED_TUNE             best, out, end or key
local out = assert(io.open(os.getenv("FRED_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local f = assert(io.open(os.getenv("FRED_TAP"), "rb")); local tape = f:read("a"); f:close()
local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end
-- what to call, and how. The end of a game needs the place of the picture.
local CODE = {
    best = { 0xcd, 0x3b, 0x60 },
    out = { 0xcd, 0x85, 0x7b, 0xcd, 0x85, 0x7b },
    ["end"] = { 0x21, 0x44, 0xed, 0x22, 0x8f, 0x63, 0x3e, 10, 0x32, 0x16, 0x65, 0xcd, 0xa2, 0x7b },
    key = { 0x21, 0x66, 0x06, 0x11, 0x32, 0x00, 0xcd, 0xbb, 0x7a },
}
local frames, stopped, level = 0, false, -1
local function finish() if not stopped then stopped = true; out:write("DONE\n"); out:close(); m:exit() end end
ticks = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames ~= 110 then return end
    for i = 0, 30765 do if i < 0x1c00 or i > 0x1d20 then mem:write_u8(0x4000 + i, tape:byte(476 + i)) end end
    put(0x5b00, 0x3e, 2, 0xcd, 0x01, 0x16, 0xcd, 0xb0, 0x60)
    put(0x5b08, table.unpack(CODE[os.getenv("FRED_TUNE")]))
    put(0x5b08 + #CODE[os.getenv("FRED_TUNE")], 0x32, 0xff, 0x5b, 0x18, 0xfe)
    speaker = io_space:install_write_tap(0, 0xffff, "speaker", function(a, v)
        v = v >> 4 & 1
        if a & 1 == 0 and not stopped and v ~= level then level = v; out:write(string.format("O %d %.8f\n", v, m.time:as_double())) end
    end)
    done = mem:install_write_tap(0x5bff, 0x5bff, "done", finish)
    -- the text after the six tones: the rest is a wait
    text = mem:install_read_tap(0x7c22, 0x7c22, "text", finish)
    cpu.state["SP"].value = 0xdea8
    cpu.state["PC"].value = 0x5b00
end)
