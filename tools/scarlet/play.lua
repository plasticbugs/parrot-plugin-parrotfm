-- the cart's side of synthkernel.asm in MAME: a list at $9000 for each $FFF0 read
-- SQ_LISTS=file of fixed-size lists, SQ_LIST=bytes each, SQ_N=samples each, SQ_OUT=dir, SQ_SNAP=seconds,...
local f = assert(io.open(os.getenv("SQ_LISTS"), "rb")); local data = f:read("a"); f:close()
local L, N = tonumber(os.getenv("SQ_LIST")), tonumber(os.getenv("SQ_N"))
local total = #data // L
local out = os.getenv("SQ_OUT")
local log = assert(io.open(out .. "/timing.txt", "w"))
local prog = manager.machine.devices[":maincpu"].spaces["program"]
local Z = 3579545
local cur, base, t0, tprev, gaps = -1, 0, nil, nil, {}
local snaps = {}
for s in string.gmatch(os.getenv("SQ_SNAP") or "", "[%d%.]+") do snaps[#snaps + 1] = tonumber(s) end
local reports, done = {}, false
local function now() return manager.machine.time:as_double() end
if tap1 then return end
tap1 = prog:install_read_tap(0xFF80, 0xFFFF, "sel", function(o, d, m)
  if o >= 0xFFF0 then
    if cur < 0 then t0 = now() end
    cur = cur + 1; base = cur * L
    if cur >= total and not done then
      done = true
      local t = now()
      log:write(string.format("%d lists, %.6f s, %.3f T a sample, %.1f samples a second\n", total, t - t0, (t - t0) * Z / (total * N), total * N / (t - t0)))
      local k = {}
      for g, c in pairs(gaps) do k[#k + 1] = g end
      table.sort(k)
      for _, g in ipairs(k) do log:write(string.format("gap %d T: %d\n", g, gaps[g])) end
      for a, c in pairs(reports) do log:write(string.format("report %04X: %d\n", a, c)) end
      log:close()
      manager.machine:exit()
    end
    if #snaps > 0 and now() - t0 >= snaps[1] then table.remove(snaps, 1); manager.machine.video:snapshot() end
  else reports[o] = (reports[o] or 0) + 1 end
  return 0xFF
end)
local first5 = {}                      -- the offsets of each packet's first byte
do local p = 0; for i = 0, N - 1 do first5[p] = true; p = p + (i < N - 23 and 5 or 3) end end
tap2 = prog:install_read_tap(0x9000, 0x9FFF, "list", function(o, d, m)
  local i = o - 0x9000
  if first5[i] and cur < 400 then
    local t = now()
    if tprev then local g = math.floor((t - tprev) * Z + 0.5); gaps[g] = (gaps[g] or 0) + 1 end
    tprev = t
  end
  if done or cur < 0 then return 0x9F end
  return data:byte(base + i + 1) or 0x9F
end)
