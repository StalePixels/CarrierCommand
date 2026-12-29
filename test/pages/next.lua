-- Runs the test program of the pages with the states of PAGES_CASES, and writes to PAGES_OUT the picture's
-- window after each, and to PAGES_OUT.time the microseconds of page_facts, page_make and page_over.
-- PAGES_BANKS has the original's banks: 128K. A case is 2304 bytes of state.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local at = {}
for l in io.lines(os.getenv("CC_MAP")) do
  local n, v = l:match("^(_%w+)%s*= %$(%x+)")
  if n then at[n] = tonumber(v, 16) end
end
local ask, done, picture = at._ask, at._done, at._picture
local function whole(name)
  local f = assert(io.open(os.getenv(name), "rb"))
  local s = f:read("a")
  f:close()
  return s
end
local banks, cases = whole("PAGES_BANKS"), whole("PAGES_CASES")
local out = io.open(os.getenv("PAGES_OUT"), "wb")
local times = io.open(os.getenv("PAGES_OUT") .. ".time", "w")
local count, n, step, start, row = #cases // 2304, 0, 0, 0, {}

local function go(what)
  start = manager.machine.time:as_double()
  space:write_u8(ask, what)
end
local function save()
  local first = space:read_u8(picture)
  for y = 16, 111 do
    out:write(pinesy.ram_read(0x40000 + (first + (y >> 5)) * 0x2000 + (y & 31) * 256 + 32, 192))
  end
end
local function next_step()
  if step == 0 then
    if n == count then
      out:close()
      times:close()
      print("harness: expect pages all cases ran MATCH")
      manager.machine:exit()
      return
    end
    for i = 1, 2304 do space:write_u8(0xB6FF + i, cases:byte(n * 2304 + i)) end
    n, step, row = n + 1, 2, {}
    go(2)
  elseif step == 4 then
    times:write(table.concat(row, " "), "\n")
    save()
    step = 0
    next_step()
  else
    step = step + 1
    go(step)
  end
end
-- `done` is seen in the frame after its write; the time is that of the write.
local ended, waits = 0, false
pages_tap = space:install_write_tap(done, done, "done", function(_, v)
  if v == 0xA5 or v == 0x5A then
    ended = manager.machine.time:as_double()
    waits = v
  end
end)
pages_frame = emu.add_machine_frame_notifier(function()
  if not waits then return end
  local v = waits
  if space:read_u8(ask) ~= 0 or space:read_u8(done) ~= v then return end
  waits = false
  if v == 0xA5 then
    for b, first in pairs({[0] = 48, [2] = 50, [3] = 52, [4] = 54, [5] = 56, [6] = 58, [7] = 60}) do
      for i = 0, 16383 do ram:write(0x40000 + first * 0x2000 + i, banks:byte(b * 16384 + i + 1)) end
    end
    go(1)
    return
  end
  if step > 0 then row[#row + 1] = string.format("%.0f", (ended - start) * 1e6) end
  next_step()
end)
