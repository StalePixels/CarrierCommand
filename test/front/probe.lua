-- Runs the steps of the file STEPS in the NEX of part.py, and writes what it finds to the file OUT.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local pinesy = ...
local out = io.open(os.getenv("OUT"), "w")
local at, steps = {}, {}
for line in io.lines(os.getenv("CC_MAP")) do
    local name, v = line:match("^_([%w_]+)%s+= %$(%x+)")
    if not name then name, v = line:match("^%w+_c__([%w_]+)%s+= %$(%x+)") end
    if name and not at[name] then at[name] = tonumber(v, 16) & 0xFFFF end
end
for line in io.lines(os.getenv("STEPS")) do steps[#steps + 1] = line end
local function say(...) out:write(string.format(...), "\n") out:flush() end
local function get(name) return mem:read_u8(at[name]) end
local function put(name, v) mem:write_u8(at[name], v) end
local wait = coroutine.yield
-- One call each frame. Main memory is always at 0x8000 to 0xBFFF.
local function idle()
    while get("job") ~= 0 do wait() end
end
local function hex(from, n)
    local t = {}
    for i = 0, n - 1 do t[#t + 1] = string.format("%02X", mem:read_u8(from + i)) end
    return table.concat(t)
end
local actions = {}
function actions.quiet(v) put("quiet", tonumber(v)) wait() end
function actions.name(s)
    for i = 0, 8 do mem:write_u8(at.job_name + i, s:byte(i + 1) or 0) end
end
-- fill FILE: 2304 bytes of the state from 0xB700
function actions.fill(path)
    local d = io.open(path, "rb"):read("a")
    for i = 1, #d do mem:write_u8(0xB700 + i - 1, d:byte(i)) end
end
function actions.job(n)
    put("job", tonumber(n))
    local from = manager.machine.time:as_double()
    idle()
    say("result %d %.4f", get("result"), manager.machine.time:as_double() - from)
end
function actions.start(n) put("job", tonumber(n)) wait() end
function actions.leave() put("leave", 1) idle() say("result %d", get("result")) end
function actions.wait(n) for _ = 1, tonumber(n) do wait() end end
function actions.poke(a, h)
    a = tonumber(a, 16)
    for b in h:gmatch("%x%x") do mem:write_u8(a, tonumber(b, 16)) a = a + 1 end
end
function actions.state(name) say("state %s %s", name, hex(0xB700, 0x900)) end
function actions.byte(a) say("byte %s %s", a, hex(tonumber(a, 16), 1)) end
function actions.var(name) say("var %s %d", name, get(name) | mem:read_u8(at[name] + 1) << 8) end
function actions.zero(name) put(name, 0) mem:write_u8(at[name] + 1, 0) end
function actions.key(s) pinesy.type(s) while pinesy.typing() do wait() end wait() wait() end
function actions.snap(name) manager.machine.screens[":screen"]:snapshot(name .. ".png") end
-- games: the list in the bank of the front
function actions.games()
    local base = 0x40000 + 74 * 0x2000
    local count = pinesy.ram_read(base + at.games_count - 0xC000, 1):byte()
    local t = {}
    for i = 0, count - 1 do
        t[#t + 1] = pinesy.ram_read(base + at.games_body - 0xC000 + 9 * i, 9):match("^[^%z]*")
    end
    say("games %s", table.concat(t, " "))
end
local function all()
    while not at.ready or get("ready") ~= 1 do wait() end
    say("boot %d", get("result"))
    for _, line in ipairs(steps) do
        local words = {}
        for w in line:gmatch("%S+") do words[#words + 1] = w end
        actions[words[1]](table.unpack(words, 2))
    end
    -- the free bytes under the deepest use of the stack, from the end of the program at 0xB600
    local free = 0
    while mem:read_u8(0xB600 + free) == 0xA5 do free = free + 1 end
    say("stack %d", free)
    say("end")
    out:close()
    manager.machine:exit()
end
local co = coroutine.create(all)
front_notifier = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) == "suspended" then
        local ok, e = coroutine.resume(co)
        if not ok then say("fault %s", tostring(e)) manager.machine:exit() end
    end
end)
