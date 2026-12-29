-- Plays the file CASES in the NEX of build.sh, and compares the state after each job with the one in the file.
-- Writes a line for each job to the file OUT: scene, case, pass, job, T-states, number of bytes that differ, the first ones.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at, bank = {}, {}
for line in io.lines(os.getenv("CC_MAP")) do
    local name, v = line:match("^_([%w_]+)%s+= %$(%x+)")
    if name then
        v = tonumber(v, 16)
        at[name], bank[name] = v & 0xFFFF, v >> 16
    end
end
-- The harness can only read physical RAM.
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local function ram_write(at, bytes)
    for i = 1, #bytes do ram:write(at + i - 1, bytes:byte(i)) end
end
local STATE, LENGTH = 0xB700, 0x900
local file = io.open(os.getenv("CASES"), "rb")
local out = io.open(os.getenv("OUT"), "w")
local started, begin, want, label, done
local names = { "fuel_wait", "runway_wait", "repair_timer", "hangar_timer", "build_timer" }
-- Addresses that are not compared.
local skip = {}
for a in os.getenv("SKIP"):gmatch("%d+") do skip[tonumber(a)] = true end

local function put(name, v)
    if bank[name] == 0 then mem:write_u8(at[name], v)
    else ram_write(0x40000 + bank[name] * 0x2000 + at[name] - 0xC000, string.char(v)) end
end
local function next_job()
    while true do
        local kind = file:read(1)
        if not kind or kind == "E" then
            done = true
            return
        end
        if kind == "S" then
            local s, more = file:read(LENGTH), file:read(12)
            for i = 1, LENGTH do mem:write_u8(STATE + i - 1, s:byte(i)) end
            put("pointer_shown", more:byte(1))
            for i, name in ipairs(names) do put(name, more:byte(i + 1)) end
            for i = 1, 6 do mem:write_u8(at.landing + i, more:byte(i + 6)) end
        else
            local n, byte, sight, job, click = file:read(5):byte(1, 5)
            label = file:read(n)
            want = file:read(LENGTH)
            mem:write_u8(at.rnd_byte, byte)
            mem:write_u8(at.in_sight, sight)
            if click == 1 then mem:write_u8(0xB751, 1) end
            mem:write_u8(at.job, job)
            return
        end
    end
end
local function compare(ticks)
    local bad, first = 0, {}
    for i = 1, LENGTH do
        local a = STATE + i - 1
        if not skip[a] and mem:read_u8(a) ~= want:byte(i) then
            bad = bad + 1
            if bad < 12 then first[#first + 1] = string.format("%04X:%d/%d", a, want:byte(i), mem:read_u8(a)) end
        end
    end
    out:write(string.format("%s %.0f %d %s\n", label, ticks, bad, table.concat(first, " ")))
end
local busy
local function on_write(a, v)
    if busy or not started then return end
    busy = true
    if v == 1 then
        begin = manager.machine.time:as_double()
    else
        compare((manager.machine.time:as_double() - begin) * 28e6)
        next_job()
    end
    busy = false
end
objects_tap = mem:install_write_tap(at.running, at.running, "running", function(a, v) on_write(a, v) end)
objects_notifier = emu.add_machine_frame_notifier(function()
    if not started and mem:read_u8(at.ready) == 1 then
        ram_write(0x40000 + 48 * 0x2000, io.open(os.getenv("BANKS"), "rb"):read("a"))
        started = true
        next_job()
    elseif done then
        out:write("end\n")
        out:close()
        manager.machine:exit()
        done = false
    end
end)
