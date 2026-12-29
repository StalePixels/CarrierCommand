-- Puts the original's banks in RAM, starts the passes of next_main.c, and writes the state to the file OUT.
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local at = {}
for line in io.lines(os.getenv("CC_MAP")) do
    local name, v = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then at[name] = tonumber(v, 16) & 0xFFFF end
end
local wait = coroutine.yield
local function all()
    while mem:read_u8(at.ready) ~= 1 do wait() end
    local banks = io.open(os.getenv("BANKS"), "rb"):read("a")
    for i = 1, #banks do ram:write(0x40000 + 48 * 0x2000 + i - 1, banks:byte(i)) end
    local n = tonumber(os.getenv("PASSES"))
    local from = manager.machine.time:as_double()
    mem:write_u8(at.passes + 1, n >> 8)
    mem:write_u8(at.passes, n & 255)
    while mem:read_u8(at.ready) ~= 2 do wait() end
    local seconds = manager.machine.time:as_double() - from
    local t = {}
    for a = 0xB700, 0xBFFF do t[#t + 1] = string.char(mem:read_u8(a)) end
    local out = io.open(os.getenv("OUT"), "wb")
    out:write(string.pack("<d", seconds), table.concat(t))
    out:close()
    manager.machine:exit()
end
local co = coroutine.create(all)
strategy_notifier = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) ~= "suspended" then return end
    local ok, e = coroutine.resume(co)
    if not ok then print("fault " .. tostring(e)) manager.machine:exit() end
end)
