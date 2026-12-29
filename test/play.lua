-- The probe of play.scn: plays by itself and checks the state after each step.
-- SAMFOX_MAP is the link map, SAMFOX_LOG gets one line for each check, and DONE.
local pinesy = ...
local out = assert(io.open(os.getenv("SAMFOX_LOG"), "w"))
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local at = {}
for line in io.lines(os.getenv("SAMFOX_MAP")) do
    local name, a = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then at[name] = tonumber(a, 16) end
end
local function b(name, n) return mem:read_u8(at[name] + (n or 0)) end
local function w(name, n) return b(name, n) + 256 * b(name, n + 1) end
local MONEY, POT, TURN, OVER = { 0, 22 }, 44, 48, 49      -- rules_state_t
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function say(...) out:write(table.concat({ ... }, " "), "\n") out:flush() end
local function check(name, good, note) say(good and "ok  " or "FAIL", name, tostring(note or "")) end
local function press(key)
    pinesy.type(key)
    repeat wait(1) until not pinesy.typing()
    wait(3)
end
local wrong, seen = 0, 0
local busy, longest = 0, 0               -- frames of a hand between two questions
local function reach(state, keys, frames)       -- answers questions until the state comes
    local n = 0
    for _ = 1, frames do
        local now = b("game_state")
        if now == state then return true end
        if now == 2 and b("view_args", 8) == 0xFE then
            n = n + 1
            say("wait", busy, "cards", b("rules", 46), "pot", w("rules", POT))
            if busy > longest then longest = busy end
            busy = 0
            press(keys[n % #keys + 1])
        elseif now ~= 2 then
            press("{SPACE}")
            wait(20)
        end
        wait(1)
        busy = now == 2 and busy + 1 or 0
    end
    return false
end

local co = coroutine.create(function()
    repeat wait(5) until b("game_state") == 1 and b("orig_maps") + b("orig_maps", 1) > 0
    wait(60)
    check("title", b("game_state") == 1)
    pinesy.layer2("title")
    press("{SPACE}")
    local plays = { { "{ENTER}" }, { "{SPACE}", "{ENTER}" }, { "{SPACE}", "{SPACE}", "{ENTER}" } }
    for hand = 1, 6 do
        check("hand " .. hand, reach(2, { "{SPACE}" }, 3000))
        check("end of hand " .. hand, reach(3, plays[hand % 3 + 1], 6000))
        wait(30)
        local a, s, p = w("rules", MONEY[1]), w("rules", MONEY[2]), w("rules", POT)
        check("money", p == 0 and (a + s == 1998 or a + s == 1997), a .. " + " .. s .. " pot " .. p)
        pinesy.layer2("end" .. hand)
        wait(20)
    end
    reach(2, { "{SPACE}" }, 3000)
    wait(20)
    mem:write_u8(at.rules, 0x34) mem:write_u8(at.rules + 1, 0x08)     -- 2100: all six
    check("rich hand", reach(3, plays[1], 6000))
    wait(20)
    while b("game_state") == 3 do press("{SPACE}") end
    for n = 1, 6 do
        for _ = 1, 300 do if b("game_state") == 3 + n then break end wait(1) end
        check("picture " .. n, b("game_state") == 3 + n)
        wait(60)
        pinesy.layer2("picture" .. n)
        wait(5)
        for _ = 1, 20 do                -- the tune looks for a key only between its steps
            if b("game_state") ~= 3 + n then break end
            press("{SPACE}")
        end
    end
    check("next hand", reach(2, { "{SPACE}" }, 3000))
    for _ = 1, 40 do
        if b("game_state") == 1 then break end
        if b("view_args", 8) == 0xFE then press("q") wait(20) press("y") end wait(20)
    end
    check("quit", b("game_state") == 1)
    say("longest time from an answer to the next question:", longest, "frames")
    check("frames in the wrong colours", wrong == 0, wrong .. " of " .. seen)
    say("DONE")
    manager.machine:exit()
end)
-- On every frame that shows Layer 2: the table is in the table's colours, and a
-- picture is not. Index 16 is the cloth on the table, and no index is above 21.
local regs = manager.machine.devices[":regs_map"].spaces["program"]
local function colours()
    if regs:read_u8(0x69) < 0x80 then return end
    local c = manager.machine.palettes[":palette"]:pen_color(0x410) & 0xffffff
    local table_colours = c & 0xff00ff == 0 and c ~= 0
    local s, high = pinesy.ram_read(0x40000 + 18 * 0x2000 + 40 * 256, 4096), 0
    for i = 1, #s, 7 do if s:byte(i) > 21 then high = high + 1 end end
    seen = seen + 1
    if table_colours == (high > 20) then wrong = wrong + 1 end
end
play_frames = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) ~= "dead" then
        if at.game_state and b("game_state") > 0 and b("game_state") < 10 then colours() end
        local good, why = coroutine.resume(co)
        if not good then say("FAIL", why) manager.machine:exit() end
    end
end)
