-- Mede os passeios da abertura do Super Metroid original no Mesen 2 (modo --testrunner): liga o console, sem apertar nada,
-- e grava, por quadro, a posição e a escala da imagem e as cores dela; a imagem inteira, quando muda; e algumas capturas.
-- Rode por scripts/sm_reference.ps1 -Script scripts/sm_opening_reference.lua -Out tests/out/sm_opening/opening.csv.
local OUT = os.getenv("MM_SM_OUT"):gsub("%.csv$", "")
local FIRST, LAST = 400, 1840
local ZOOM = 1441 -- Daqui em diante a imagem também se mexe: ela é gravada a cada 2 quadros.
local REGISTERS = {"ppu.mode7.matrix[0]", "ppu.mode7.hscroll", "ppu.mode7.vscroll", "ppu.mainScreenLayers"}
local csv = assert(io.open(OUT .. ".csv", "w"))
local colors, images = assert(io.open(OUT .. "-colors.bin", "wb")), assert(io.open(OUT .. "-images.bin", "wb"))
local frame = 0

local function dump(kind, size)
  local t = {}
  for i = 0, size - 1 do t[#t + 1] = string.char(emu.read(i, kind, false)) end
  return table.concat(t)
end

local function on_frame()
  frame = frame + 1
  if frame < FIRST then return end
  local state, values = emu.getState(), {frame}
  for _, name in ipairs(REGISTERS) do values[#values + 1] = tostring(state[name]) end
  csv:write(table.concat(values, ","), "\n")
  colors:write(dump(emu.memType.snesCgRam, 256))
  if frame >= ZOOM and frame % 2 == 1 then images:write(dump(emu.memType.snesVideoRam, 0x8000)) end
  if frame % 10 == 0 then
    local f = assert(io.open(string.format("%s-%04d.png", OUT, frame), "wb"))
    f:write(emu.takeScreenshot()); f:close()
  end
  if frame == LAST then csv:close(); colors:close(); images:close(); emu.stop(0) end
end
emu.addEventCallback(on_frame, emu.eventType.endFrame)
