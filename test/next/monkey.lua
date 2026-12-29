-- Random clicks and keys for the whole run, to find what stops the game. It keeps the game off the disk icon and off PAUSE.
-- Prints the deepest stack, the passes and the pictures. Lines start with "watch". CC_SEED changes the play.
local space = manager.machine.devices[":maincpu"].spaces["program"]
local cpu = manager.machine.devices[":maincpu"]
local at, file = {}, assert(io.open(os.getenv("CC_MAP")))
for line in file:lines() do
    local name, address = line:match("^_(%w[%w_]*)%s+= %$(%x+) ; addr")
    if name then at[name] = tonumber(address, 16) end
end
file:close()
math.randomseed(tonumber(os.getenv("CC_SEED") or "1"))
local function word(a) return space:read_u8(a) + 256 * space:read_u8(a + 1) end
local columns = { 16, 40, 64, 88, 112 }
local frame, low, last, same = 0, 0xFFFF, -1, 0
monkey_notifier = emu.add_machine_frame_notifier(function()
    local now = manager.machine.time:as_double()
    if now < 20 then return end
    frame = frame + 1
    local sp = cpu.state["SP"].value
    if sp >= 0xB000 and sp < 0xB700 and sp < low then low = sp end
    if frame % 7 == 0 and space:read_u8(0xB755) < 25 then
        local x, y
        local r = math.random(100)
        if r < 25 then
            repeat x, y = math.random(2) == 1 and 16 or 240, columns[math.random(5)] until x ~= 16 or y ~= 16
        elseif r < 55 then x, y = math.random(32, 223), math.random(16, 111)
        else x, y = math.random(16, 247), math.random(136, 175) end
        space:write_u8(0xB731, x) space:write_u8(0xB732, y)
        space:write_u8(0xB751, space:read_u8(0xB751) | 1)
        if math.random(4) == 1 then space:write_u8(0xB743, math.random(0, 255)) space:write_u8(0xB744, math.random(0, 255)) end
    end
    if frame % 500 == 0 then
        local p = word(at.pictures)
        same = p == last and same + 1 or 0
        last = p
        print(string.format("watch %.0f passes %d pictures %d page %d stack %04X%s", now, word(at.passes), p,
            space:read_u8(0xB755), low, same > 1 and " STOPPED" or ""))
    end
end)
