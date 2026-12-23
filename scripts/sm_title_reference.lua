-- Mede a abertura do Super Metroid original no Mesen 2 (modo --testrunner): liga o console, sem apertar nada, e grava
-- uma captura a cada STEP quadros, a memória de vídeo da cena final e o estado do chip de som com a música do título.
-- Rode por scripts/sm_reference.ps1 -Script scripts/sm_title_reference.lua -Out tests/out/sm_title/title.csv.
local OUT = os.getenv("MM_SM_OUT"):gsub("%.csv$", "")
local STEP, LAST = 2, 2700
local FIRST = 1800 -- Antes disso, uma captura a cada 30 quadros.
local SPC_AT = {300, 420, 600}
local csv = assert(io.open(OUT .. ".csv", "w"))
local frame = 0

local function save(name, data)
  local f = assert(io.open(OUT .. name, "wb")); f:write(data); f:close()
end

local function dump(kind, size)
  local t = {}
  for i = 0, size - 1 do t[#t + 1] = string.char(emu.read(i, kind, false)) end
  return table.concat(t)
end

local function on_frame()
  frame = frame + 1
  if frame % (frame < FIRST and 30 or STEP) == 0 then save(string.format("-%04d.png", frame), emu.takeScreenshot()) end
  if frame % 10 == 0 then
    local WR = emu.memType.snesWorkRam
    csv:write(string.format("%d,%04x,%04x,%04x\n", frame, emu.read16(0x1F51, WR, false), emu.read16(0x0998, WR, false), emu.read16(0x1993, WR, false)))
  end
  for _, at in ipairs(SPC_AT) do
    if frame == at then
      save(string.format("-spcram-%d.bin", at), dump(emu.memType.spcRam, 0x10000))
      save(string.format("-dsp-%d.bin", at), dump(emu.memType.spcDspRegisters, 128))
      local s = emu.getState()
      local f = assert(io.open(OUT .. string.format("-spc-%d.txt", at), "w"))
      for k, v in pairs(s) do if k:sub(1, 4) == "spc." then f:write(k, "=", tostring(v), "\n") end end
      f:close()
    end
  end
  if frame == 2100 then
    save("-vram.bin", dump(emu.memType.snesVideoRam, 0x10000)); save("-cgram.bin", dump(emu.memType.snesCgRam, 0x200)); save("-oam.bin", dump(emu.memType.snesSpriteRam, 0x220))
  end
  if frame == LAST then csv:close(); emu.stop(0) end
end
emu.addEventCallback(on_frame, emu.eventType.endFrame)
