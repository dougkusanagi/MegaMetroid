-- Mede a física do Super Metroid original no Mesen 2 (modo --testrunner).
-- Cada cenário carrega o save state, aplica uma sequência fixa de botões e grava, a cada quadro,
-- posição, velocidade e pose da Samus em CSV. Rode por scripts/sm_reference.ps1.
-- Endereços de RAM: src/memory.asm do disassembly (github.com/InsaneFirebat/sm_disassembly).

local STATE = os.getenv("MM_SM_STATE")
local OUT = os.getenv("MM_SM_OUT")
local ONLY = os.getenv("MM_SM_SCENARIO") -- opcional: roda só este cenário
if ONLY == "" then ONLY = nil end
local WR = emu.memType.snesWorkRam

local function r16(a) return emu.read16(a, WR, false) end
local function s16(a) return emu.read16(a, WR, true) end
local function w16(a, v) emu.write16(a, v, WR) end

-- Controles da Samus no save (padrão: X tiro, A pulo, B corrida). Nomes de botão do Mesen.
-- Os cenários usam: left right up down jump run shot.
local SETUP = {
  -- Moonwalk option: WRAM $09E4 (sm_disassembly/src/memory.asm).
  moonwalk = function() w16(0x09E4, 1) end,
  -- Dá a Morph Ball (bit 4 em equipados e coletados) para medir agachar e bola.
  morph = function() w16(0x09A2, r16(0x09A2) | 0x0004); w16(0x09A4, r16(0x09A4) | 0x0004) end,
  -- Dá munição e escolhe o item no HUD (1 = mísseis, 2 = super mísseis).
  boots = function() w16(0x09A2, r16(0x09A2) | 0x0100); w16(0x09A4, r16(0x09A4) | 0x0100) end,
  missiles = function() w16(0x09C6, 10); w16(0x09CA, 10); w16(0x09D2, 1) end,
  supers = function() w16(0x09C6, 10); w16(0x09CA, 10); w16(0x09D2, 2) end,
}

-- {quadros, "botões"}: os botões ficam segurados por esse número de quadros.
-- PREP leva a Samus do topo da nave ao chão plano à direita (y 1211, x 1444 a 1691), virada
-- para a direita e parada em x ~1513. As medidas começam no passo seguinte.
local PREP = {{175, "right"}, {40, ""}}
local function after_prep(...)
  local steps = {PREP[1], PREP[2]}
  for _, step in ipairs({...}) do steps[#steps + 1] = step end
  return steps
end

local SCENARIOS = {
  {name = "moonwalk_right", setup = "moonwalk", steps = after_prep({3, "shot"}, {110, "left shot"}, {15, "shot"}, {25, "left shot"}, {25, "left"})},
  {name = "moonwalk_left", setup = "moonwalk", steps = after_prep({1, "left"}, {40, ""}, {3, "shot"}, {110, "right shot"}, {15, "shot"}, {25, "right shot"}, {25, "right"})},
  {name = "land_shoot_right", steps = after_prep({10, "jump"}, {100, "jump shot"})},
  {name = "land_shoot_left", steps = after_prep({1, "left"}, {40, ""}, {10, "jump"}, {100, "jump shot"})},
  {name = "wall_open", steps = {{300, "left run"}, {15, "right"}, {10, "left"}, {14, "left jump"}, {2, "right"}, {80, "right jump"}}},
  {name = "walk_right", steps = {{900, "right"}}},
  {name = "run_left", steps = {{400, "left run"}}},
  {name = "walk_stop", steps = after_prep({30, "right"}, {40, ""})},
  {name = "turn", steps = after_prep({30, "left"})},
  {name = "jump_stand", steps = after_prep({100, "jump"})},
  {name = "spin_right", steps = after_prep({100, "right jump"})},
  {name = "jump_then_right", steps = after_prep({6, "jump"}, {94, "right jump"})},
  {name = "walk_spin", steps = after_prep({20, "right"}, {100, "right jump"})},
  -- A Samus gira até a parede da esquerda (x 37), encosta logo abaixo de um teto, aperta para longe e pula.
  {name = "wall_jump", steps = {{300, "left run"}, {15, "right"}, {10, "left"}, {14, "left jump"}, {2, "right"}, {80, "right jump"}}},
  {name = "run_jump", steps = {{115, "left run"}, {100, "left run jump"}}},
  {name = "fall_from_ship", steps = {{120, "right jump"}}},
  {name = "crouch_morph", setup = "morph",
   steps = after_prep({1, "down"}, {40, ""}, {1, "down"}, {40, ""}, {1, "up"}, {40, ""}, {1, "up"}, {40, ""})},
  {name = "down_hold", steps = after_prep({30, "down"}, {40, ""})},
  {name = "morph_jump", setup = "morph", steps = after_prep({1, "down"}, {10, ""}, {1, "down"}, {20, ""}, {40, "jump"})},
  {name = "morph_up_hold", setup = "morph", steps = after_prep({1, "down"}, {10, ""}, {1, "down"}, {20, ""}, {30, "up"}, {1, ""}, {10, "up"})},
  {name = "morph_air_jump", setup = "morph", steps = after_prep({10, "jump"}, {1, "down"}, {1, ""}, {1, "down"}, {8, ""}, {1, "jump"}, {60, ""})},
  {name = "spin_release", steps = after_prep({20, "right"}, {10, "right jump"}, {60, "jump"})},
  {name = "spin_reverse", steps = after_prep({20, "right"}, {10, "right jump"}, {60, "left jump"})},
  {name = "jump_release_dir", steps = after_prep({6, "jump"}, {20, "right jump"}, {60, "jump"})},
  {name = "run_jump_release", steps = {{115, "left run"}, {10, "left run jump"}, {60, "jump"}}},
  {name = "jump_reverse", steps = after_prep({6, "jump"}, {12, "right jump"}, {60, "left jump"})},
  {name = "turn_moving", steps = after_prep({30, "right"}, {40, "left"})},
  {name = "release_short", steps = after_prep({5, "right"}, {20, ""})},
  -- Pulos sem direção durante o deslize, empurrando a parede da esquerda e no meio da virada.
  {name = "slide_jump", steps = after_prep({30, "right"}, {2, ""}, {60, "jump"})},
  {name = "wall_push_jump", steps = {{300, "left run"}, {20, "left"}, {60, "left jump"}}},
  {name = "turn_jump", steps = after_prep({30, "right"}, {3, "left"}, {60, "left jump"})},
  -- Virada no ar partindo do repouso: pulo parado e, no meio dele, a direção oposta.
  {name = "air_turn_rest", steps = after_prep({12, "jump"}, {40, "left jump"})},
  {name = "fall_release", steps = {{62, "right"}, {30, ""}}},
  {name = "fall_reverse", steps = {{62, "right"}, {30, "left"}}},
  {name = "shoot_left", steps = after_prep({7, "left"}, {20, ""}, {1, "shot"}, {90, ""})},
  {name = "morph_roll", setup = "morph", steps = after_prep({1, "down"}, {10, ""}, {1, "down"}, {20, ""}, {40, "right"}, {30, ""})},
  {name = "morph_air", setup = "morph", steps = after_prep({10, "jump"}, {1, "down"}, {60, ""})},
  {name = "morph_air_twice", setup = "morph", steps = after_prep({10, "jump"}, {1, "down"}, {1, ""}, {1, "down"}, {60, ""})},
  {name = "shoot_single", steps = after_prep({1, "shot"}, {60, ""})},
  {name = "shoot_hold", steps = after_prep({60, "shot"})},
  -- Direction probes for the Power Beam; take down shots in the air so the floor does not erase them immediately.
  {name = "beam_up", steps = after_prep({3, "up"}, {1, "up shot"}, {60, "up"})},
  {name = "beam_down", steps = after_prep({20, "jump"}, {3, "down jump"}, {1, "down shot jump"}, {60, "jump"})},
  {name = "beam_up_right", steps = after_prep({3, "right up"}, {1, "right up shot"}, {60, "up"})},
  {name = "beam_down_right", steps = after_prep({20, "jump"}, {3, "right down jump"}, {1, "right down shot jump"}, {60, "jump"})},
  {name = "beam_up_left", steps = after_prep({7, "left"}, {20, ""}, {3, "left up"}, {1, "left up shot"}, {60, "up"})},
  {name = "beam_down_left", steps = after_prep({7, "left"}, {20, ""}, {20, "jump"}, {3, "left down jump"}, {1, "left down shot jump"}, {60, "jump"})},
  -- (Super) missile probes: ammo and the HUD selection are injected in RAM. One new press of X fires.
  {name = "missile_right", setup = "missiles", steps = after_prep({1, "shot"}, {60, ""})},
  {name = "missile_up_right", setup = "missiles", steps = after_prep({3, "right up"}, {1, "right up shot"}, {60, "up"})},
  {name = "super_right", setup = "supers", steps = after_prep({1, "shot"}, {60, ""})},
}
for n = 1, 30 do
  SCENARIOS[#SCENARIOS + 1] = {name = "jump_hold_" .. n, steps = after_prep({n, "jump"}, {90 - n, ""})}
end
-- Andando para a direita, a Samus sai da borda da nave e começa a cair no quadro 55.
for k = 0, 4 do
  SCENARIOS[#SCENARIOS + 1] = {name = "ledge_jump_" .. k, steps = {{54 + k, "right"}, {40, "right jump"}}}
end
local mash = {}
for _ = 1, 30 do mash[#mash + 1] = {1, "shot"}; mash[#mash + 1] = {1, ""} end
SCENARIOS[#SCENARIOS + 1] = {name = "shoot_mash", steps = after_prep(table.unpack(mash))}

-- Água: o chão plano do Landing Site com a superfície forçada em `level` (o tipo de efeito 6 e $195E são tudo
-- o que a física e as animações da Samus consultam), a partir do quadro `from`, para a corrida até o chão plano
-- acontecer no seco. 900 cobre a Samus inteira; os pés ficam em y 1232.
local function water(name, level, setup, steps, from)
  SCENARIOS[#SCENARIOS + 1] = {name = "water_" .. name, water = level, from = from or 216, setup = setup, steps = steps}
end
water("walk_right", 900, nil, after_prep({150, "right"}))
water("walk_stop", 900, nil, after_prep({60, "left"}, {60, ""}))
water("run_left", 900, nil, after_prep({150, "left run"}))
water("walk_turn", 900, nil, after_prep({60, "right"}, {60, "left"}, {40, ""}))
water("jump_stand", 900, nil, after_prep({200, "jump"}))
water("jump_tap", 900, nil, after_prep({12, "jump"}, {80, ""}))
water("jump_reverse", 900, nil, after_prep({12, "jump"}, {40, "right jump"}, {40, "left jump"}, {60, "jump"}))
water("walk_spin", 900, nil, after_prep({60, "right"}, {150, "right jump"}))
water("spin_reverse", 900, nil, after_prep({40, "right"}, {40, "right jump"}, {110, "left jump"}))
water("crouch_morph", 900, "morph", after_prep({1, "down"}, {40, ""}, {1, "down"}, {40, ""}, {1, "up"}, {40, ""}, {1, "up"}, {40, ""}))
water("morph_roll", 900, "morph", after_prep({1, "down"}, {20, ""}, {1, "down"}, {40, ""}, {150, "left"}, {30, ""}, {30, "right"}))
water("wall_open", 100, nil, {{300, "left run"}, {15, "right"}, {10, "left"}, {14, "left jump"}, {2, "right"}, {80, "right jump"}}, 339)
water("high_jump", 900, "boots", after_prep({240, "jump"}))
-- A superfície na altura do peito: o pulo sai da água e volta para ela.
water("surface_jump", 1205, nil, after_prep({160, "jump"}))
water("surface_spin", 1205, nil, after_prep({20, "right"}, {120, "right jump"}))
water("ledge_fall", 1000, nil, {{120, "right"}}, 1)

local scenario_index = 0
local frame = 0
local inputs = {}
local step_of = {} -- passo de cada quadro, para separar a preparação das medidas
local pending_load = false
local load_ref = nil
local out = nil
local state_data = nil
local load_state

local function buttons_for(frame_number)
  return inputs[frame_number] or ""
end

local function expand(steps)
  local list, index = {}, {}
  for n, step in ipairs(steps) do
    for _ = 1, step[1] do list[#list + 1] = step[2]; index[#index + 1] = n end
  end
  return list, index
end

local function next_scenario()
  repeat scenario_index = scenario_index + 1
  until scenario_index > #SCENARIOS or not ONLY or SCENARIOS[scenario_index].name == ONLY or
        (ONLY:sub(-1) == "*" and SCENARIOS[scenario_index].name:sub(1, #ONLY - 1) == ONLY:sub(1, -2))
  if scenario_index > #SCENARIOS then
    out:close()
    emu.stop(0)
    return
  end
  inputs, step_of = expand(SCENARIOS[scenario_index].steps)
  frame = -1 -- o quadro em que o state é carregado não conta
  pending_load = true
  -- emu.loadSavestate só funciona dentro de um callback de execução da CPU principal.
  load_ref = emu.addMemoryCallback(load_state, emu.callbackType.exec, 0x000000, 0xFFFFFF)
end

load_state = function()
  if not pending_load then return end
  pending_load = false
  emu.removeMemoryCallback(load_ref, emu.callbackType.exec, 0x000000, 0xFFFFFF)
  emu.loadSavestate(state_data)
  local setup = SCENARIOS[scenario_index].setup
  if setup then SETUP[setup]() end
end

local MAP = {left = "left", right = "right", up = "up", down = "down", jump = "a", run = "b", shot = "x"}

emu.addEventCallback(function()
  if pending_load or frame < 0 then return end
  -- Keep the room intact; relocate the spinning Samus to a wall without the old low ceiling.
  if SCENARIOS[scenario_index].name:find("wall_open") and frame == 339 then
    w16(0x0AF6, 629); w16(0x0AFA, 720); w16(0x0B2E, 0); w16(0x0B2C, 0)
  end
  local level = SCENARIOS[scenario_index].water
  if level and frame + 1 >= SCENARIOS[scenario_index].from then w16(0x196E, 6); w16(0x195E, level); w16(0x1978, level); w16(0x197E, 1) end
  local pad = {a = false, b = false, x = false, y = false, l = false, r = false,
               up = false, down = false, left = false, right = false, start = false, select = false}
  for word in buttons_for(frame + 1):gmatch("%a+") do pad[MAP[word]] = true end
  emu.setInput(pad, 0)
end, emu.eventType.inputPolled)

emu.addEventCallback(function()
  if pending_load then return end
  frame = frame + 1
  if frame == 0 then return end
  local s = SCENARIOS[scenario_index]
  local projectiles = {}
  local vectors = {}
  for i = 0, 4 do
    if r16(0x0C18 + i * 2) ~= 0 then
      projectiles[#projectiles + 1] = string.format("%.4f:%.4f", r16(0x0B64 + i * 2) + r16(0x0B8C + i * 2) / 65536,
                                                    r16(0x0B78 + i * 2) + r16(0x0BA0 + i * 2) / 65536)
      vectors[#vectors + 1] = string.format("%d:%d:%d:%d:%04X", i, r16(0x0C04 + i * 2),
        s16(0x0BDC + i * 2), s16(0x0BF0 + i * 2), r16(0x0C18 + i * 2))
    end
  end
  out:write(string.format("%s,%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%04X,%d,%d,%s\n",
    s.name, frame, step_of[frame], (buttons_for(frame):gsub(" ", "+")),
    r16(0x0AF6), r16(0x0AF8), r16(0x0AFA), r16(0x0AFC),
    r16(0x0B2E), r16(0x0B2C), r16(0x0B36),
    r16(0x0B46), r16(0x0B48), r16(0x0B42), r16(0x0B44),
    r16(0x0A1C), emu.read(0x0A1F, WR, false), r16(0x0AFE), r16(0x0B00),
    r16(0x0CCE), r16(0x0CCC), table.concat(projectiles, " "), r16(0x008B),
    r16(0x0A96), r16(0x0A94), table.concat(vectors, " ")))
  if frame >= #inputs then next_scenario() end
end, emu.eventType.endFrame)

local f = assert(io.open(STATE, "rb"))
state_data = f:read("a")
f:close()
out = assert(io.open(OUT, "w"))
out:write("scenario,frame,step,buttons,x,xsub,y,ysub,vy,vysub,ydir,vx_base,vx_basesub,vx_extra,vx_extrasub," ..
          "pose,movement,xradius,yradius,projectiles,cooldown,shots,pad,anim_frame,anim_timer,shot_vectors\n")
next_scenario()
