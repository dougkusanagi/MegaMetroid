-- Captura a água da sala 95FF (Crateria 8) no Super Metroid original: telas, VRAM/CGRAM/OAM e um CSV com a Samus
-- entrando na água. Parte da nave e pede ao próprio jogo a transição pela porta 948C -> 95FF ($83:8A36).
-- Rode por scripts/sm_reference.ps1 -Script.
local STATE, OUT = os.getenv("MM_SM_STATE"), os.getenv("MM_SM_OUT")
local WR = emu.memType.snesWorkRam
local function r16(a) return emu.read16(a, WR, false) end
local function w16(a, v) emu.write16(a, v, WR) end
local f = assert(io.open(STATE, "rb")); local data = f:read("a"); f:close()
local csv = assert(io.open(OUT, "w"))
csv:write("frame,samus_x,samus_y,camera_x,camera_y,surface,pose,bg3_x,bg3_y,atmospheric\n")

local loaded, load_ref, room, frame = false, nil, -1, -1
load_ref = emu.addMemoryCallback(function()
  if loaded then return end
  loaded = true
  emu.removeMemoryCallback(load_ref, emu.callbackType.exec, 0, 0xFFFFFF)
  emu.loadSavestate(data)
end, emu.callbackType.exec, 0, 0xFFFFFF)

-- Quadros contados a partir da sala pronta: parada, anda até cair na água, afunda, pula de volta.
local function buttons(n)
  if n < 200 then return {} end
  if n < 420 then return {right = true} end
  if n < 520 then return {} end
  if n < 640 then return {a = true} end
  return {}
end
emu.addEventCallback(function()
  local pad = {a = false, b = false, x = false, y = false, up = false, down = false, left = false, right = false}
  for k in pairs(buttons(room)) do pad[k] = true end
  emu.setInput(pad, 0)
end, emu.eventType.inputPolled)

local function dump(name)
  for kind, size in pairs({snesVideoRam = 65536, snesCgRam = 512, snesWorkRam = 131072, snesSpriteRam = 544}) do
    local raw, bytes = assert(io.open(OUT .. "." .. name .. "." .. kind, "wb")), {}
    for a = 0, size - 1 do bytes[#bytes + 1] = string.char(emu.read(a, emu.memType[kind], false)) end
    raw:write(table.concat(bytes)); raw:close()
  end
  local state = assert(io.open(OUT .. "." .. name .. ".state.txt", "w"))
  for k, v in pairs(emu.getState()) do state:write(k .. "=" .. tostring(v) .. "\n") end
  state:close()
end

emu.addEventCallback(function()
  if not loaded then return end
  frame = frame + 1
  if frame == 5 then w16(0x078D, 0x8A36); w16(0x099C, 0xE17D); w16(0x0998, 9) end
  if room < 0 then
    if frame > 60 and r16(0x079B) == 0x95FF and r16(0x0998) == 8 then room = 0 end
    if frame > 1500 then csv:close(); emu.stop(3) end
    return
  end
  room = room + 1
  -- A porta empurra a Samus do lugar em que estava na nave: fica no vão da entrada, em pé.
  if room == 1 then w16(0x0AF6, 80); w16(0x0AFA, 139); w16(0x0B10, 80); w16(0x0B14, 139) end
  local gfx = {}
  for i = 0, 3 do gfx[#gfx + 1] = string.format("%04X:%d:%d:%d", r16(0x0AEC + 2 * i), r16(0x0AD4 + 2 * i), r16(0x0ADC + 2 * i), r16(0x0AE4 + 2 * i)) end
  csv:write(string.format("%d,%d,%d,%d,%d,%d,%02X,%d,%d,%s\n", room, r16(0x0AF6), r16(0x0AFA), r16(0x0911), r16(0x0915),
    r16(0x195E), r16(0x0A1C), r16(0xB9), r16(0xBB), table.concat(gfx, " ")))
  if room == 100 then dump("still") end
  if (room >= 100 and room <= 180) or (room > 200 and room % 4 == 0) or (room >= 230 and room < 420 and room % 2 == 0) then
    local png = assert(io.open(string.format("%s.f%03d.png", OUT, room), "wb"))
    png:write(emu.takeScreenshot()); png:close()
  end
  if room >= 700 then csv:close(); emu.stop(0) end
end, emu.eventType.endFrame)
