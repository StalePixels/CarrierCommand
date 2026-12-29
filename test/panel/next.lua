-- The cases of next.py on the Next: PANEL_CASES has them, and PANEL_OUT gets what each leaves behind.
-- A case is `ask`, 8 rows of keys, the stick, 3 bytes of the mouse, then the state and the variables of NAMES.
local cpu = manager.machine.devices[":maincpu"]
local space, ports = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("CC_MAP")) do
  local n, v = l:match("^(_[%w_]+)%s*= %$(%x+)")
  if n then at[n] = tonumber(v, 16) & 0xFFFF end
end
local f = assert(io.open(os.getenv("PANEL_CASES"), "rb"))
local cases = f:read("a") f:close()
local out = io.open(os.getenv("PANEL_OUT"), "wb")
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
-- the variables that go with the state: name, bytes. warning_wait is in the bank, so its page is read and written
local NAMES = {{"_lights", 9}, {"_pointer_shown", 1}, {"_message_new", 1}, {"_readout_blank", 1}, {"_readout_x", 2}, {"_readout_y", 2},
  {"_readout_heading", 2}, {"_radar_noise", 1}}
local BANK = 0x40000 + 72 * 0x2000 - 0xC000
local size = 13 + 2304 + 19 + 1
local n, keys, on = 0, {}, false
local function put(first)
  local p = first + 1
  local ask = cases:byte(p)
  for i = 1, 12 do keys[i] = cases:byte(p + i) end
  p = p + 13
  for i = 0, 2303 do space:write_u8(0xB700 + i, cases:byte(p + i)) end
  p = p + 2304
  for _, v in ipairs(NAMES) do for i = 0, v[2] - 1 do space:write_u8(at[v[1]] + i, cases:byte(p)) p = p + 1 end end
  ram:write(BANK + at._warning_wait, cases:byte(p))
  on = true
  space:write_u8(at._ask, ask)
end
local function get()
  local t = {}
  for i = 0, 2303 do t[#t + 1] = string.char(space:read_u8(0xB700 + i)) end
  for _, v in ipairs(NAMES) do for i = 0, v[2] - 1 do t[#t + 1] = string.char(space:read_u8(at[v[1]] + i)) end end
  t[#t + 1] = string.char(ram:read(BANK + at._warning_wait), space:read_u8(at._answer))
  out:write(table.concat(t))
  if cases:byte((n - 1) * size + 1) > 5 then
    for y = 0, 191 do out:write(ram:read_block(0x40000 + 18 * 0x2000 + y * 256, 256)) end
  end
end
keys_tap = ports:install_read_tap(0, 0xFFFF, "keys", function(a, d)
  if not on then return end
  if a & 0xFF == 0xFE then
    local v = 0xBF
    for i = 0, 7 do if a >> (8 + i) & 1 == 0 then v = v & keys[1 + i] end end
    return v
  end
  if a == 0x1F then return keys[9] end
  if a == 0xFBDF then return keys[10] end
  if a == 0xFFDF then return keys[11] end
  if a == 0xFADF then return keys[12] end
end)
done_tap = space:install_write_tap(at._done, at._done, "done", function(_, d)
  if d ~= 1 or not on then return end
  on = false
  get()
  if n * size >= #cases then
    out:close()
    manager.machine:exit()
    return
  end
  n = n + 1
  put((n - 1) * size)
end)
-- the first case, some seconds after the timing part and the harness's dumps of it
first_sub = emu.add_machine_frame_notifier(function()
  if n == 0 and manager.machine.time.seconds >= 32 then
    n = 1
    put(0)
  end
end)
