-- Puts a state from a file (CC_SCENE, 0x900 bytes from 0xB700) in a running game at CC_AT seconds, and then opens the view of
-- the Manta or of another machine with the clicks of CC_CLICKS. The bytes of the input and of the page stay as they are.
local pinesy = ...
local space = manager.machine.devices[":maincpu"].spaces["program"]
local file = assert(io.open(os.getenv("CC_SCENE"), "rb"))
local state = file:read("*a")
file:close()
local when = tonumber(os.getenv("CC_AT") or "20")
scene_notifier = emu.add_machine_frame_notifier(function()
    if not when or manager.machine.time:as_double() < when then return end
    when = nil
    for i = 0x100, 0x8FF do
        local a = 0xB700 + i
        if a ~= 0xB949 and a ~= 0xB936 and (a < 0xB93B or a > 0xB956) and (a < 0xB8D8 or a > 0xB8DB) then
            space:write_u8(a, state:byte(i + 1))
        end
    end
    local live = space:read_u8(0xB8F9) + 256 * space:read_u8(0xB8FA)
    for i = 0, 13 do space:write_u8(0xB723 + i, space:read_u8(live + i)) end    -- the camera is there
end)
assert(loadfile(os.getenv("CC_TESTS") .. "/watch.lua"))(pinesy)
