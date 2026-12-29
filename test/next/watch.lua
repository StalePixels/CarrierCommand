-- Prints the variables of CC_WATCH ("name name:2 0xB755") from the link map CC_MAP, with PC and the MMU, each CC_EVERY seconds.
-- CC_CLICKS "T x y, T x y": clicks at a place of the display. CC_POKES "T address value, ...": bytes of main memory.
-- A name has one byte, or the number after the colon. Lines start with "watch".
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local at = {}
local file = assert(io.open(os.getenv("CC_MAP")))
for line in file:lines() do
    local name, address = line:match("^_(%w[%w_]*)%s+= %$(%x+) ; addr")
    if name then at[name] = tonumber(address, 16) end
end
file:close()
local list = {}
for item in (os.getenv("CC_WATCH") or ""):gmatch("%S+") do
    local name, size = item:match("^([^:]+):?(%d*)$")
    local a = tonumber(name) or at[name]
    if a then list[#list + 1] = { name = name, a = a, size = tonumber(size) or 1 } else print("watch: no " .. name) end
end
local every, next_time = tonumber(os.getenv("CC_EVERY") or "1"), tonumber(os.getenv("CC_FROM") or "14")
watch_notifier = emu.add_machine_frame_notifier(function()
    local now = manager.machine.time:as_double()
    if now < next_time then return end
    next_time = next_time + every
    local out = { string.format("watch %.2f pc %04X sp %04X", now, cpu.state["PC"].value, cpu.state["SP"].value) }
    for _, v in ipairs(list) do
        local n = 0
        for i = v.size - 1, 0, -1 do n = n * 256 + space:read_u8(v.a + i) end
        out[#out + 1] = string.format("%s=%X", v.name, n)
    end
    print(table.concat(out, " "))
end)

local jobs = {}
for t, x, y in (os.getenv("CC_CLICKS") or ""):gmatch("([%d.]+) (%d+) (%d+)") do
    jobs[#jobs + 1] = { tonumber(t), function()
        space:write_u8(0xB731, tonumber(x)) space:write_u8(0xB732, tonumber(y))
        space:write_u8(0xB751, space:read_u8(0xB751) | 1)
    end }
end
for t, a, v in (os.getenv("CC_POKES") or ""):gmatch("([%d.]+) (%w+) (%w+)") do
    jobs[#jobs + 1] = { tonumber(t), function() space:write_u8(tonumber(a) or at[a], tonumber(v)) end }
end
table.sort(jobs, function(a, b) return a[1] < b[1] end)
job_notifier = emu.add_machine_frame_notifier(function()
    while jobs[1] and manager.machine.time:as_double() >= jobs[1][1] do table.remove(jobs, 1)[2]() end
end)
