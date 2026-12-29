-- The probe of onnext.scn: plays, and writes a record for each question: your
-- choice, then rules_state_t, then what the computer thinks of both players.
-- test/rules/replay.c plays the same game and compares. SAMFOX_WAYS: how many
-- times it presses SPACE before ENTER, one digit for each question in turn.
local pinesy = ...
local out = assert(io.open(os.getenv("SAMFOX_LOG"), "wb"))
local ways = os.getenv("SAMFOX_WAYS")
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local at = {}
for line in io.lines(os.getenv("SAMFOX_MAP")) do
    local name, a = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then at[name] = tonumber(a, 16) end
end
local function b(name, n) return mem:read_u8(at[name] + (n or 0)) end
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function press(key)
    pinesy.type(key)
    repeat wait(1) until not pinesy.typing()
    wait(3)
end
local STATE, MINDS = 52, 2252
local co = coroutine.create(function()
    repeat wait(5) until b("game_state") == 1 and b("orig_maps") + b("orig_maps", 1) > 0
    wait(60)
    while b("game_state") == 1 do press("{SPACE}") end
    wait(5)
    out:write(string.char(b("game_seed")))
    local n = 0
    while true do
        if b("game_state") == 2 and b("view_args", 8) == 0xFE then
            local t = {}
            for i = 0, STATE - 1 do t[#t + 1] = string.char(b("rules", i)) end
            local minds = pinesy.ram_read(0x40000 + 32 * 0x2000 + at.minds % 0x4000, MINDS)
            n = n + 1
            local k = (n - 1) % #ways + 1
            for _ = 1, tonumber(ways:sub(k, k)) do press("{SPACE}") end
            repeat press("{ENTER}") until b("view_args", 8) ~= 0xFE
            out:write(string.char(b("view_args", 8)), table.concat(t), minds)
            out:flush()
        elseif b("game_state") ~= 2 then
            press("{SPACE}")
        end
        wait(1)
    end
end)
onnext_frames = emu.add_machine_frame_notifier(function()
    local good, why = coroutine.resume(co)
    if not good then print("onnext.lua: " .. tostring(why)) manager.machine:exit() end
end)
