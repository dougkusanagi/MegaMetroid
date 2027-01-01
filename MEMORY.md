# Memória do projeto

Fatos operacionais duráveis que o código não mostra. Uma linha por fato.

- XGM2 (SGDK 2.11) tem só 3 canais PCM (CH1–CH3); `SOUND_PCM_CH4` é do XGM antigo e corrompe o driver Z80, congelando o BlastEm conforme o tempo do quadro.
- Travamentos do smoke dependentes de tempo: teste com um laço de atraso no `render` (10, 40, 300 iterações) antes de culpar a mudança atual.
- O BlastEm usa a porta GDB fixa 1234 (o LM Studio também, por padrão); o smoke usa as portas a partir da 1234, com cópias do emulador em `tests/out/blastem-<porta>` e recusa rodar com porta ocupada.
- O stub GDB do BlastEm não atende interrupção assíncrona (``); para achar onde o jogo está, use breakpoint em `_VINT` (0x26c) com `ignore N`.
- Não há banco de paleta livre: PAL0/PAL1 são da sala, PAL2 da Samus e PAL3 do tiro/nave. O HUD reserva PAL0 1/2/3/4/8/13 reaproveitando duplicatas/entradas sem uso; novas salas precisam preservar esse contrato.
- Nesta máquina, Python vem de `uv` em `.venv` (Pillow, numpy); ponha `.venv\Scripts` no PATH antes de `scripts/test.ps1`, `build.ps1` e `smoke_test.py`.
- Só leia a SRAM por `src/savefile.c`: enquanto ela está ligada, a ROM acima de `$200000` (desenhos, mapas, `res/far_music.res`) some, e uma interrupção com DMA leria lixo (ADR 0016).
- O SGDK não tem `memcmp`/libc completa (`-fno-builtin`); compare buffers à mão.
- No 68000, `*`, `/` e `%` de `int` (32 bits) por valor variável chamam a libgcc (~1.000 ciclos, ~2 linhas de varredura cada): evite-os em laços por quadro; o traçado do canhão custava ~8 linhas por passo por isso. Uma instrução de 32 bits custa ~15 ciclos: campos e retângulos do núcleo ficam em `short`.
- Para cronometrar trechos, leia `GET_VCOUNTER` dentro da área visível (linhas 0–223, sem VInt no meio); o contador repete 0xE5–0xEA no VBlank, então não meça através dele. Um quadro NTSC tem 262 linhas (~488 ciclos cada).
- O `make`/`sh` do SGDK não rodam neste Windows (heap do Cygwin, barras comidas pelo bash), nem no link paralelo do LTO: use `scripts/build_rom.py`, que chama gcc/rescomp direto com `-flto=1`.
- `TILE_USER_MAX_INDEX` do SGDK já é o primeiro tile dos sprites: o último livre é um antes.
- Sala acima de 945 tiles (fg+bg) é recusada por `game_room_fits_vram` e o smoke TRAVA (timeout do GDB, sem falha registrada): confira `dc.w` de `crateria_N_fg_tileset` em `res/crateria_N.rs`. As portas exigem as entradas 0, 1, 3 e 9–14 do PAL1 do Landing Site em toda sala; as outras são de cada caverna (ADR 0004).
- Folhas grandes de sprites (Samus, inimigos) ficam com compressão `NONE`: o SGDK descompacta cada quadro novo durante o jogo (15 a 30 linhas).
- O Mesen em `--testrunner` lê a memória e os registradores do chip de som; com o `ffmpeg` do scoop (tem `libgme`), qualquer música do original vira WAV (`scripts/build_title_music.py`).
- A ROM de smoke tem ~15 KB de heap a menos que a de jogo: vetores `static` grandes nos testes fazem falhar a descompactação de fundos (`room_loaded` reprova sem defeito no jogo). Reaproveite `test_tiles`.
- Heap livre é ~16 KB: tileset compactado grande não carrega (descompacta na heap); o `fg` das salas usa `NONE`. O mapa salvo de Crateria está 5 telas à esquerda das coordenadas de `rooms/world.json`, e a grade de blocos dele começa em (6, 1) px.
- As coordenadas de inimigos na ROM original são centros e as caixas são raios; as salas 92B3 e 92FD do porte coincidem com as da ROM sem deslocamento.
- Captura do original com a câmera ou a Samus reposicionada à força não serve de referência do fundo: o jogo só atualiza as linhas perto da câmera, e o resto é sobra. Confira com os dados da ROM.
- A pilha do SGDK tem 2.560 bytes: vetores locais grandes nos testes da ROM (256 bytes já bastaram) travam o smoke com timeout do GDB. Declare-os `static`.
- Qualquer som do original sai do `title.spc.gz`: escreva o número nas portas do SPC (RAM 0xF4 = música, 0xF5–0xF7 = bibliotecas 1–3) e toque com `ffmpeg`. Música de outro conjunto precisa dos dados da ROM (`$8F:E7E1`).
- Criar vários sprites no mesmo quadro derruba o quadro (`SPR_addSprite` é caro): distribua a criação, um por quadro.
- O VDP guarda a interrupção de linha (HInt) que vence enquanto ela está desligada e a entrega ao religar: deixe-a ligada e ignore as repetidas no tratador (`src/water.c`).
- Com a tela ligada, o VDP em H32 aceita ~16 palavras por linha: 8 cores escritas pela CPU no retorno horizontal terminam a um terço da linha seguinte.
- A entrada 15 da PAL1 é o amarelo que pisca no mini-mapa: toda sala nova precisa mantê-la amarela.
- Cada sala do original tem o seu tileset (estado + 3): fundo e cenário precisam ser montados com ele, senão os tiles saem trocados.
- Cada retângulo testado por `mm_rect_blocked` custa 2 a 4 linhas (rampas custam mais) e percorre `world.solids`: mantenha a lista curta e evite testar pixel a pixel. Cronômetros no código também custam: meça a folga final sem eles.
- Nos testes da ROM, quem teleporta um rastejante precisa zerar `flat`, `far`, `sink` e `gap`; senão ele segue com o trecho plano ou o sono antigos.
- Com a CPU em 100% (jogo ou transmissão abertos), o smoke perde a conexão GDB ("Invalid hex digit", sem resultado no tempo): rode com `--jobs 2 --timeout 400` antes de suspeitar da ROM.
- O save state padrão do `sm_reference.ps1` não está em `Documentos` nesta máquina: em coletores que ligam o console, passe `-State` com um arquivo qualquer. As capturas do `--testrunner` atrasam 1 a 3 quadros; os registradores e a memória não.
- Depois de um fade assíncrono, leia a CRAM só após `PAL_waitFadeCompletion()` e mais um VBlank: as últimas cores ainda estão na fila.
- O arquivo da ROM só muda de tamanho em passos de 128 KB (`sizebnd`): para saber o uso real, leia a linha "Before alignment" da compilação.
- Só o driver XGM2 está na ROM: `src/unused_drivers.c` anula os outros do SGDK, e carregar um deles trava o som.
