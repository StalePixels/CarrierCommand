-- Logs the AY chips for next.py, in SOUND_LOG: S stage, M mark, P a value for port 0xFFFD,
-- D one for 0xBFFD, each with its time in seconds. E is the end: slots_wrong. R and T are NextReg 0x08 before the first tick
-- and after sound_stop.
local cpu = manager.machine.devices[":maincpu"]
local program, ports = cpu.spaces["program"], cpu.spaces["io"]
local regs = manager.machine.devices[":regs_map"].spaces["program"]
local out, address, line, on = io.open(os.getenv("SOUND_LOG"), "w"), {}, {}, false
for l in io.lines(os.getenv("CC_MAP")) do
  local name, at = l:match("^_(%w+)%s*=%s*%$(%x+)")
  if not name then name, at = l:match("^_(slots_wrong)%s*=%s*%$(%x+)") end
  if name then address[name] = tonumber(at, 16) end
end
local function put(letter, value)
  line[#line + 1] = string.format("%s %.7f %d\n", letter, manager.machine.time:as_double(), value)
  if #line > 500 or letter == "S" then out:write(table.concat(line)) out:flush() line = {} end
end
sound_taps = {
  program:install_write_tap(address.stage, address.stage, "stage", function(_, d)
    if d == 100 then on = true put("R", regs:read_u8(8)) end
    if not on then return end
    put("S", d)
    if d == 18 then put("T", regs:read_u8(8)) end
    if d == 20 then
      put("E", program:read_u8(address.slots_wrong))
      out:write(table.concat(line)) out:close()
      on = false
      manager.machine:exit()
    end
  end),
  program:install_write_tap(address.mark, address.mark, "mark", function(_, d) if on then put("M", d) end end),
  ports:install_write_tap(0xFFFD, 0xFFFD, "select", function(_, d) if on then put("P", d) end end),
  ports:install_write_tap(0xBFFD, 0xBFFD, "data", function(_, d) if on then put("D", d) end end),
}
