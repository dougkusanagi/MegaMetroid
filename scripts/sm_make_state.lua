-- Recria o save state de referência (Samus sobre a nave no Landing Site, sem itens) ligando o jogo do zero.
-- Rode por scripts/sm_reference.ps1 (instruções em docs/BUILD.md). O state fica fora do repositório.
-- Endereços: memory.asm do disassembly. O jogo sai do menu direto para o estado 6 (carregar partida salva).
local OUT = os.getenv("MM_SM_OUT")
local WR = emu.memType.snesWorkRam
local function r16(a) return emu.read16(a, WR, false) end
local function w16(a, v) emu.write16(a, v, WR) end

local frame, phase, wait, save = 0, "menu", 0, false
local function log(name, data) local f = assert(io.open(OUT .. name, "wb")); f:write(data); f:close() end

emu.addEventCallback(function()
  -- Start a cada meio segundo passa pelo título até a escolha do arquivo (estado 4).
  local pad = {}
  if phase == "menu" and frame % 30 < 4 then pad.start = true end
  emu.setInput(pad, 0)
end, emu.eventType.inputPolled)

emu.addEventCallback(function()
  frame = frame + 1
  local state = r16(0x0998)
  if phase == "menu" and state == 4 then phase, wait = "file", 90 end
  if phase == "file" then
    wait = wait - 1
    if wait == 0 then
      -- O que NewSaveFile ($81:B2CB) grava em um arquivo novo.
      for a = 0x09A2, 0x09A8, 2 do w16(a, 0) end
      w16(0x09C2, 99); w16(0x09C4, 99)
      for a = 0x09C6, 0x09D8, 2 do w16(a, 0) end
      local config = {0x0800, 0x0400, 0x0200, 0x0100, 0x0040, 0x0080, 0x8000, 0x4000, 0x2000, 0x0020, 0x0010}
      for i, v in ipairs(config) do w16(0x09AA + 2 * (i - 1), v) end
      w16(0x09E4, 0)
      for a = 0xD830, 0xD92F, 2 do if a ~= 0xD914 then w16(a, 0) end end
      w16(0xD914, 5); w16(0x079F, 0); w16(0x078B, 0) -- partida salva em Crateria, estação 0 (a nave)
      w16(0x0998, 6)
      phase, wait = "load", 0
    end
  elseif phase == "load" and state == 8 then
    -- 0x0E16 != 0 enquanto a nave comanda a Samus; espera a subida terminar.
    wait = wait + 1
    if wait == 600 then save = true end
  end
  if frame > 6000 then
    log(".fail.txt", string.format("phase=%s state=%d", phase, state)); log(".png", emu.takeScreenshot()); emu.stop(2)
  end
end, emu.eventType.endFrame)

emu.addMemoryCallback(function()
  if save then
    save = false
    log("", emu.createSavestate()); log(".png", emu.takeScreenshot()); emu.stop(0)
  end
end, emu.callbackType.exec, 0x800000, 0x80FFFF)
