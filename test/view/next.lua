-- Plays the script VIEW_SCRIPT for test/view/main.c. Its lines:
--   P addr hex            writes bytes
--   G n                   asks for work n and waits for it
--   D page offset length  saves bytes of RAM
--   W page offset hex     writes bytes of RAM
--   F page number byte    fills whole pages of RAM
-- What it saves goes to VIEW_OUT, one after the other, and the time of each work in seconds to VIEW_OUT.time.
-- VIEW_PROBES: addresses with commas between them. Each time that the program runs the code at one of them while
-- it works, VIEW_OUT.time gets a line with it. VIEW_BANKED: the page that must be in MMU6 then, for each of them.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local env = function(n) return tonumber(os.getenv(n), 16) end
local ask, done = env("VIEW_ASK"), env("VIEW_DONE")
local out = io.open(os.getenv("VIEW_OUT"), "wb")
local times = io.open(os.getenv("VIEW_OUT") .. ".time", "w")
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local lines = {}
for l in io.lines(os.getenv("VIEW_SCRIPT")) do lines[#lines + 1] = l end
local at, start = 1, nil

local function step()
  while at <= #lines do
    local l = lines[at]
    at = at + 1
    local k = l:sub(1, 1)
    if k == "P" then
      local a, h = l:match("^P (%x+) (%x+)$")
      a = tonumber(a, 16)
      for b in h:gmatch("%x%x") do
        space:write_u8(a, tonumber(b, 16))
        a = a + 1
      end
    elseif k == "G" then
      start = manager.machine.time:as_double()
      space:write_u8(ask, tonumber(l:sub(3)))
      return
    elseif k == "D" then
      local p, o, n = l:match("^D (%d+) (%d+) (%d+)$")
      out:write(pinesy.ram_read(0x40000 + p * 0x2000 + o, tonumber(n)))
    elseif k == "W" then
      local p, o, h = l:match("^W (%d+) (%d+) (%x+)$")
      local a = 0x40000 + p * 0x2000 + o
      for b in h:gmatch("%x%x") do
        ram:write(a, tonumber(b, 16))
        a = a + 1
      end
    elseif k == "F" then
      local p, n, b = l:match("^F (%d+) (%d+) (%d+)$")
      for a = 0x40000 + p * 0x2000, 0x40000 + (p + n) * 0x2000 - 1 do ram:write(a, tonumber(b)) end
    end
  end
  out:flush()
  times:write("end\n")
  times:flush()
  manager.machine:exit()
end

view_done = space:install_write_tap(done, done, "done", function(o, d, m)
  if d == 0x5A and start then
    times:write(string.format("%.7f\n", manager.machine.time:as_double() - start)) times:flush()
    start = nil
    step()
  elseif d == 0xA5 and at == 1 then step() end
end)

local io_space = cpu.spaces["io"]
local function page_of_6()
  local old = io_space:read_u8(0x243B)
  io_space:write_u8(0x243B, 0x56)
  local p = io_space:read_u8(0x253B)
  io_space:write_u8(0x243B, old)
  return p
end
local banked = (os.getenv("VIEW_BANKED") or ""):gmatch("%x+")
view_probes = {}
for a in (os.getenv("VIEW_PROBES") or ""):gmatch("%x+") do
  local n = tonumber(a, 16)
  local page = tonumber(banked(), 16)
  view_probes[#view_probes + 1] = space:install_read_tap(n, n, "probe", function(o, d, m)
    if start and cpu.state["PC"].value == n and page_of_6() == page then
      times:write(string.format("@%s %X %.7f\n", a, page, manager.machine.time:as_double() - start))
    end
  end)
end

-- VIEW_STOP: an address, with its page of MMU6 after a colon. The first time that the program gets there while it works,
-- pages 24, 25 and 46 are saved and the run ends.
local stop, stop_page = (os.getenv("VIEW_STOP") or ""):match("(%x+):(%x+)")
if stop then
  stop, stop_page = tonumber(stop, 16), tonumber(stop_page, 16)
  view_stop = space:install_read_tap(stop, stop, "stop", function(o, d, m)
    if start and cpu.state["PC"].value == stop and page_of_6() == stop_page then
      for _, p in ipairs({ 24, 25, 46 }) do out:write(pinesy.ram_read(0x40000 + p * 0x2000, 0x2000)) end
      out:flush()
      times:write("end\n")
      times:flush()
      manager.machine:exit()
    end
  end)
end
