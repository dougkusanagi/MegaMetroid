# Build do MegaMetroid

Como compilar a ROM (`out/rom.bin`) a partir de um clone limpo.

## Requisitos

- **SGDK** instalado e apontado pela variável de ambiente `GDK` (raiz do SGDK, a pasta que contém `bin/`, `inc/`, `src/`, `makefile.gen`).
  - Testado com SGDK 2.11 (abril de 2025).
- **Java** no `PATH` para o `rescomp.jar` (compilador de recursos do SGDK). Testado com OpenJDK 17. Neste ambiente o JRE está em `D:\apps\jre` (fora da pasta do SGDK), por isso é preciso adicioná-lo ao `PATH`.
- O `make.exe` e o `gcc` vêm com o SGDK (`%GDK%\bin`). Não precisa de MSYS/MinGW à parte.

## Ambiente (PowerShell)

```powershell
$env:GDK = 'D:\apps\sgdk'                 # ajuste para o seu SGDK
$env:PATH = "D:\apps\jre\bin;" + $env:PATH  # Java para o rescomp
```

Para deixar permanente, defina `GDK` nas variáveis de ambiente do usuário e adicione o Java ao `PATH`.

## Comando de build

A partir da raiz do projeto, com o Python de `.venv` no `PATH`:

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe
```

O wrapper chama `scripts/build_rom.py`, que executa as mesmas etapas e opções do alvo `release` do
`makefile.gen` sem `make` nem shell: os do SGDK falham nas versões atuais do Windows. Os objetos são
compilados em paralelo e só quando a fonte, um cabeçalho, um recurso ou uma opção muda.

Saída padrão para jogar: `out/rom.bin`. O wrapper `scripts/build.ps1` também
mantém essa saída, sem criar `build.bin` na raiz. Os `.o` intermediários ficam em
`out/`. Builds `-SmokeTest` usam `out/smoke` e não alteram `out/rom.bin`; a ROM de smoke fica em
`tests/out/smoke.bin`.

Para forçar uma build limpa, apague `out/` antes de rodar. 

A compilação informa quantos bytes ainda cabem antes da SRAM, sem contar o preenchimento para múltiplos de 128 KiB. Se falhar, a ROM anterior permanece no destino. Confira o resultado do comando antes de testar.

## Arquivos gerados pelo makefile

- `src/boot/sega.s` é copiado do SGDK na primeira build, está no `.gitignore` e não deve ser editado aqui. `src/boot/rom_head.c` é o cabeçalho da ROM (nome do jogo, SRAM) e é do projeto; tamanho e soma são preenchidos por `scripts/finalize_rom.py`.
- `res/*.rs` e `res/*.d` são intermediários do `rescomp` e são removidos ao fim da build.

## Emulador

Teste das ROMs em:

- **BlastEm** (preciso, recomendado para validar comportamento).
- **Gens KMod** (permite depuração com GDB na porta `6868`, ver `.vscode/launch.json`).

Neste ambiente o BlastEm 1.0.0 está em `D:\emuladores\blastem\blastem-win64-1.0.0\blastem.exe`. Abra com `blastem.exe out\rom.bin`. O FPS aparece no título da janela.

## Teste automatizado no BlastEm, acelerado e headless

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe -SmokeTest
python scripts/smoke_test.py
```

Para conferir apenas o título e os menus durante uma edição, use
`python scripts/smoke_test.py --menus`. Acrescente `--capture-scenes` para reconstruir
as oito telas em `tests/out/blastem-menu-*.png` sem executar as salas. O script confere a
quantidade e a ordem das cenas recebidas. A captura parcial fica em arquivos separados
e não substitui a validação completa antes do commit.

Ao repetir a compilação, o script compara os hashes dos objetos em ordem, bibliotecas,
ferramentas, scripts e saídas da ligação. Se tudo continuar igual, reutiliza a ROM e
os símbolos. Apagar `link.sha256` no diretório da build força uma nova ligação.
O BlastEm sempre executa os testes solicitados.

Recompile com `-SmokeTest` após mudar o código. O script de testes usa a ROM já compilada.

| Comando de desenvolvimento | Cobertura |
|---|---|
| `python scripts/smoke_test.py --mode quick` | Personagem, combate e movimento (1, 8 e 16). |
| `python scripts/smoke_test.py --mode affected` | Une os grupos mapeados para título e menus, chefe, salvamento, pausa, mapa e água. Consulta o Git em relação a HEAD, inclusive mudanças preparadas e arquivos novos não ignorados. Sem mudanças, sem Git ou com qualquer caminho desconhecido, executa a suíte completa com capturas. |
| `python scripts/smoke_test.py --mode full` | Todos os grupos e as 77 capturas do VDP. Use junto com `./scripts/test.ps1` antes de integrar. |

Os dois primeiros modos servem para iterações locais. Acrescente `--capture-scenes` para incluir os grupos de vídeo e reconstruir as cenas. Sem modo explícito, continuam valendo todos os grupos sem transferir as capturas. Os grupos 32768 e 524288 verificam a travessia e a simulação aleatória de Brinstar, respectivamente.

No Windows, o script mede a CPU ociosa no início e reserva cerca de 700 MiB disponíveis por emulador. Com a CPU ocupada, usa até dois processos. `--jobs` limita o máximo. No modo acelerado oculto, a janela usa 320 × 240 com OpenGL desativado (`-g`). O VDP e as leituras de memória permanecem ativos.

As verificações estão divididas em grupos independentes (`MM_SMOKE_*` em `tests/rom_smoke.c`). Cada grupo parte de um `game_init` novo e roda no
seu próprio emulador, ao mesmo tempo, nas portas a partir da 1234. A porta do BlastEm é fixa no executável:
o script cria em `tests/out/blastem-<porta>` uma cópia em que só esse número muda. `--sequential` roda
tudo em uma sessão, assim como `--visible` e `--realtime`. Com o computador ocupado, use `--jobs 2`. Uma exceção do 68000 encerra o grupo na hora, com `STOPPED_AT` e a pilha. `--part N [N…]` roda só esses grupos; as capturas exigem os grupos 64, 32768, 65536 e 131072 juntos. Para verificar também os limites de sprites em todas as salas, inclua 262144. Recompile com `-SmokeTest` após atualizar os grupos. O script abre no máximo
metade dos processadores lógicos, até seis emuladores por vez, com prioridade abaixo do normal. Uma verificação nova entra no grupo a que
pertence e não pode depender do estado deixado por outro grupo.

O script inicia o BlastEm com `-D` e conecta ao protocolo GDB em
`localhost:1234`. Aguarda o fim da sequência roteirizada e lê `mm_smoke_result`
diretamente da RAM (1 = passou, 2 = falhou). O log fica em
`tests/out/smoke-gdb.log`; o processo iniciado é encerrado mesmo se o teste falhar.
O padrão é acelerado, sem áudio e headless: o driver de áudio SDL `disk`, sem
atraso e descartando a saída, remove o limite de 60 fps apenas neste processo.
O VDP continua renderizando para as leituras de VRAM/CRAM/SAT. `--hidden` é
um alias explícito desse padrão. `--visible` mostra a janela somente no monitor
secundário, sem ativação nem mudança de foco; sem ele, recusa iniciar essa sessão.
`--realtime` fica reservado a verificações que precisam de áudio ou tempo de parede;
não o use como contorno para falhas GDB. Por padrão, `scripts/blastem_gdb.py` fala
o protocolo remoto GDB diretamente por IPv4. Ele verifica o checksum dos pacotes,
o endereço de parada e o resultado da ROM. Lê as métricas em blocos de até 160 bytes.
Com `--capture-scenes`, o cliente direto confere a ordem dos oito blocos de cada cena
e lê a VRAM em pacotes de até 240 bytes. Só `--gdb CAMINHO` usa o executável do GDB,
sem a negociação opcional `qSupported`, com timeout remoto de 10 s.
Não usa cliques, teclado ou captura da área de trabalho. Se a porta já estiver
ocupada, recusa executar para não interferir em outra sessão. Ajuste os caminhos
com `--blastem` e `--gdb`. O limite de espera por sessão é de 120 segundos
por padrão (`--timeout`).
A build `-SmokeTest` copia `symbol.txt` para `tests/out/` junto com a ROM, então
uma build padrão posterior não faz `smoke_test.py` ler símbolos de outro binário
(antes isso podia produzir breakpoints e leitura de memória errados, com sprites
e paletas aparentemente corrompidos). Para uma ROM em outro diretório, passe os
caminhos correspondentes com `--rom` e `--symbols`.
A build `-SmokeTest` valida o cache original e gera as expectativas de animação
em `tests/out/sm_wall.h`, sem iniciar o Mesen. O smoke compara os 80 quadros
arquivados do wall jump com a tira e o quadro do sprite após cada VBlank.
Ao fim, o smoke imprime também as métricas de orçamento (`VRAM_TILES_*`, `HEAP_*`;
ver 6.4 em `docs/HISTORICO.md`) e falha se uma sala não couber na VRAM, a troca vazar heap ou
uma porta fechada deixar passar (6.6.2).
O log também imprime `MM_SMOKE_FAILURE`, uma máscara dos grupos que falharam
(zero quando todos passaram). Os bits são definidos junto às verificações em
`tests/rom_smoke.c`, para localizar falhas pela API sem abrir a interface.

## Medidas do Super Metroid original (Mesen 2)

**Antes de executar o emulador**, consulte `tests/reference/super_metroid/`:
as capturas existentes estão versionadas em CSV comprimido sem perdas, com
manifesto e checksums. `python scripts/sm_reference_cache.py check` valida os
dados sem iniciar o Mesen. Use o original apenas para lacunas, contradições ou
mudanças na referência; consulte o README dessa pasta para importar medições.

`scripts/sm_reference.ps1` roda o Super Metroid no Mesen 2 sem janela (`--testrunner`), com
`scripts/sm_reference.lua`. Cada cenário carrega o save state, aperta uma sequência fixa de botões e
grava posição, velocidade, pose e hitbox da Samus a cada quadro em `tests/out/sm_reference.csv`.
`python scripts/sm_reference_report.py` resume o CSV; os números estão em `docs/FISICA.md`.

```powershell
./scripts/sm_reference.ps1                      # todos os cenários (~1,5 min)
./scripts/sm_reference.ps1 -Scenario jump_stand # só um
python scripts/sm_reference_report.py
```

- Padrões: Mesen 2.1.1 em `D:\emuladores\Mesen_2.1.1_Windows\Mesen.exe`, ROM em
  `D:\roms\snes\Super Metroid (Japan, USA) (En,Ja).zip` e save state do slot 1
  (`Documentos\Mesen2\SaveStates\Super Metroid (Japan, USA) (En,Ja)_1.mss`; em 29/12/2026 esse arquivo não existia mais, e a referência dos
  menus usou outro com `-State`). Troque com `-Mesen`, `-Rom` e `-State`.
- O save state é a Samus em pé sobre a nave no Landing Site, com os controles padrão (X tiro, A pulo,
  B corrida). Os cenários dependem desse ponto de partida.
- Sem esse save state, recrie-o a partir da ROM. O wrapper exige um `.mss` qualquer em `-State`, que o script não usa:
  `./scripts/sm_reference.ps1 -State <qualquer>.mss -Script "$PWD/scripts/sm_make_state.lua" -Out tests/out/ship.mss`.
  Depois, use `-State "$PWD/tests/out/ship.mss"`. As velocidades, os quadros e as poses saem iguais às das capturas arquivadas; o
  x inicial difere em 1 px.
- `-Scenario` aceita curingas (`-Scenario 'water_*'`). Os cenários `water_*` forçam a água na sala da nave;
  `scripts/sm_water_reference.lua` entra na `95FF` de verdade e grava telas e memória de vídeo.
- O `--testrunner` não abre ROM dentro de `.zip`: o script extrai para uma pasta temporária.
- O script Lua precisa de `io`/`os` (ler o state e gravar o CSV). O `.ps1` liga a opção só nesta
  execução, por linha de comando, sem mudar as configurações do Mesen.

## Controle Xbox no layout do SNES (RetroArch, core BlastEm)

O core BlastEm do RetroArch liga o RetroPad ao Mega Drive de outro jeito que o jogo espera. Para ter correr = Xbox A (baixo), pular = Xbox B (direita) e atirar = Xbox Y (cima), crie `config\remaps\BlastEm\BlastEm.rmp` na pasta do RetroArch com:

```
input_player1_btn_b = "8"
input_player1_btn_a = "11"
input_player1_btn_x = "0"
input_player1_btn_y = "1"
input_player1_btn_l = "10"
input_player1_btn_r = "9"
```

L e R chegam ao jogo como Z e Y do controle de 6 botões (ainda sem uso).

## Problemas conhecidos

- Build atual com avisos de `const` em `src/map_crateria_1.c` e `src/map_crateria_2.c`. Serão tratados na etapa 0.3.
- Se uma build antiga deixou `out/` com arquivos `.d` que apontam para outro caminho (ex.: `D:/MegaDrive/Projects/MegaMetroid`), a build falha com `No rule to make target ...`. Solução: apague `out/` e compile de novo.


## Salas: mapas Tiled e exportador (etapa 6.2)

As salas não são mais editadas em C. Cada `rooms/<id>.tmj` é um mapa do
[Tiled](https://www.mapeditor.org/) (JSON, tiles 8×8) com a camada de colisão
(`collision.tsj`: sólido, aberto, duas rampas e dois tetos inclinados), o ponto de partida (`spawn`),
zonas de câmera (`camera`), portas (`doors`) e inimigos (`enemies`); as
propriedades do mapa dão as imagens de cenário, a rolagem do fundo, a linha da água (`water`) e `world_node`, a sala
do Super Metroid (`rooms/world.json`) que o mapa é ou representa. Cada porta tem `color`,
`facing` e `link`, o índice da porta no nó dessa sala: destino e ponto de chegada vêm do
grafo, e uma porta cuja sala vizinha ainda não foi construída fica sem destino. A ordem em
`rooms/index.json` define os números `ROOM_*`. O cabeçalho de `scripts/export_rooms.py`
descreve cada camada e propriedade.

```powershell
python scripts/export_rooms.py           # rooms/*.tmj -> src/map_*.c, inc/map*.h, res/*.res, src/map.c
python scripts/export_rooms.py --check   # falha se algum gerado estiver desatualizado
```

Os arquivos gerados têm aviso de "Generated" no topo e ficam no Git; não os edite
à mão. No Tiled, mantenha o formato da camada de tiles em CSV. O exportador
recusa mapa com célula de colisão vazia, imagem de tamanho diferente do mapa,
spawn/porta/inimigo/zona fora dos limites, porta para sala inexistente ou sala
fora do índice. `tests/check_rooms.py` (parte de `scripts/test.ps1`) cobre isso.
Para criar uma sala nova: copie um `.tmj`, ajuste e acrescente o id em `index.json`.
O `-SmokeTest` compila automaticamente todo `src/map*.c`.

O tileset de primeiro plano de cada sala é gravado sem compressão (`TILESET ... NONE`
em `res/<id>.res`): `VDP_loadTileSet` o copia direto da ROM e não aloca heap. Um tileset
compactado seria descompactado num buffer da heap, que só tem ~18 KB livres (ver
`HEAP_FREE_*` no smoke); uma sala com 872 tiles (27 KB) não carregaria. O orçamento que
vale é o da VRAM (`game_room_fits_vram`).

A arte e a colisão da Crateria 3 (`92B3`) e da Crateria 4 (`92FD`) saem do mapa de Crateria salvo, não de edição
manual: `python scripts/build_crateria_west.py` regenera os PNGs e as camadas de colisão
de `rooms/crateria_3.tmj` e `rooms/crateria_4.tmj` (`--check` verifica; roda em `scripts/test.ps1`). Depois rode
`export_rooms.py`. As coordenadas do mapa salvo são as de `world.json` menos 5 telas em x
(a `92FD` fica em `(3328, 1024)` px, a `92B3` em `(3328, 512)`), mais `(6, 1)` px, onde começa a grade
de blocos do mapa. Sem esse desvio a arte parece certa, mas quase nenhum tile se repete.

Cada tile distinto da arte custa VRAM e heap: `game_room_fits_vram` recusa a sala se o
tileset de primeiro plano mais o de fundo passar de 950 tiles, e então o smoke trava em vez
de falhar. Confira o `dc.w` de `crateria_N_fg_tileset` em `res/crateria_N.rs` depois de mudar
a arte (a `92FD` tem 167 + 44).

As portas usam as entradas 0, 1, 3 e 9 a 14 da PAL1, iguais em todas as salas; as demais são de cada caverna, para o
fundo e os inimigos dela ([ADR 0004](adr/0004-rom-original-como-referencia.md)). `python scripts/build_cave_art.py` gera
os fundos `bg-<sala>.png` e as folhas de inimigos nessas cores (`--check` roda em `scripts/test.ps1`).

A Crateria 2 (`93AA`) vem da ROM original ([ADR 0005](adr/0005-salas-lidas-da-rom-original.md)):
`python scripts/build_original_rooms.py` gera a arte e a camada de colisão do mapa (`--check` roda em `scripts/test.ps1`).
Para outra sala, acrescente o endereço em `ROOMS` do extrator e a paleta em `ROOMS` do gerador.

A escotilha da nave vem de `python scripts/build_ship_hatch.py`. Os rostos de pedra e o olho de Brinstar vêm de `python scripts/build_watchers.py`, a partir dos desenhos lidos por
`extract_original_art.py`. O gerador também cria `res/images/enemies/eye_beam.bin` a partir dos dois planos da sala 9E9F.
Rode-o ao alterar a arte da sala. Com `--check`, ele só confere os arquivos. A captura `watchers-jump` do teste
completo compara os pixels iluminados com os dois planos lidos do VDP durante um salto vertical.
As capturas `watchers` e `watchers-jump` comparam a armadura com a folha de poses e o feixe lido separadamente na PAL1.

O Bomb Torizo da Crateria 15 vem de `python scripts/build_torizo.py`, que lê a ROM original e gera a folha de tiles e
`src/core/torizo_data.c` ([ADR 0013](adr/0013-chefe-montado-por-partes.md)); não edite esse arquivo à mão.

Os tetos inclinados das quatro salas vêm da ROM ([ADR 0007](adr/0007-tetos-inclinados-na-colisao.md)). Os geradores acima
já os aplicam; no Landing Site, cuja colisão é editada à mão, rode `python scripts/ceilings.py` (`--check` roda em
`scripts/test.ps1`).

As fontes são versionadas. Só para acrescentar arte é preciso a ROM original:
`python scripts/extract_original_art.py [caminho do .zip ou .sfc]` monta os quadros dos inimigos, os fundos e as
salas com as cores do original.

Num inimigo do mapa, `kind` é o tipo (`MM_ENEMY_*`), e `back` e `direction` são a orientação e a direção de um
rastejante, com os números do original (`MM_CRAWL`, em `inc/core/enemy.h`); num voador, `direction` 1 começa para a
direita. A posição é o canto da caixa de colisão: o original guarda o centro.

## Arte e verificação visual do Landing Site

Os PNGs e dados de referência necessários estão versionados. Para regenerar
com Pillow e numpy, sem abrir emulador:

```powershell
python scripts/build_landing_site.py
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe -SmokeTest
python scripts/smoke_test.py --capture-scenes
```

`--capture-scenes` salva o readback da VRAM/CRAM e reconstrói a nave, as quatro
portas e a base de blocos em `tests/out/blastem-*.png`. Os pixels dos planos,
paletas e scroll são conferidos automaticamente. Há oito vistas: seis do cenário
e quatro das portas abertas na moldura completa; nestas, a máscara
transparente e a sobreposição da moldura são verificadas nos pixels da SAT. Não captura a área de trabalho.
Headless é o padrão; use `--visible` somente para inspeção no monitor secundário. As leituras reservam um buffer de 8 KB na ROM de
smoke, sem afetar a ROM padrão.

A variante da sala 2 também grava o readback de VRAM/CRAM de seis vistas da sala
(`tests/out/scene-*.bin`); como o verificador padrão espera 20 cenas, ele reclama
no fim, e as imagens saem do mesmo formato (`scripts/check_room_video.py` tem `plane()`).
Para conferir separadamente o carregamento da segunda sala, gere uma variante
com diretório de saída próprio e use a tabela de símbolos correspondente:

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe -SmokeTest -Define '-DMM_SMOKE_ROOM=1' -OutDir out/room2-smoke
python scripts/smoke_test.py --rom tests/out/smoke.bin --symbols out/room2-smoke/symbol.txt --timeout 60
```

Somente se faltar referência visual, o coletor de cena roda uma vez no Mesen:

```powershell
./scripts/sm_reference.ps1 -Script "$PWD/scripts/sm_scene_reference.lua" -Out tests/out/scene-state.txt
python scripts/sm_reference_cache.py import-scene tests/out/scene-state.txt
```

O cache inclui screenshot original, memória de vídeo, CGRAM, OAM, WRAM e estado
PPU comprimidos, com checksums, origem e limites em seu manifesto. Não distribui
ROM nem save state. Não repetir a captura para ajustes comuns no cenário.


O smoke também imprime `NORMAL_CPU/DMA/MISSED` e `SPIN_CPU/DMA/MISSED` para dois
saltos atravessando a emenda do fundo. CPU é o maior valor da média de oito
quadros do SGDK; DMA é a maior fila em bytes; MISSED conta VInts além de um por
frame. A fase faz 40 quadros de aquecimento e mede 110 quadros por salto.

Além disso, o smoke imprime `PROFILE_<n>_LEFT_MIN/TIGHT/MISSED/DMA` para 24 cenários de 300 quadros
(parado, andando, pulos, giros atirando, nas salas de Crateria; lista em `profile_scenarios`, `tests/rom_smoke.c`).
`LEFT_MIN` é a menor folga, em linhas de varredura de 224, entre o fim da lógica e o próximo VBlank
(lida do contador V do VDP); `TIGHT` conta quadros com menos de 16 linhas; `MISSED` conta VInts perdidos.
Os grupos `RANDOM_<n>_FRAMES/TIGHT/MISSED/WORST` jogam ao acaso em todas as salas e toleram até três quadros isolados.
Um quadro perdido em qualquer cenário reprova o smoke; a folga serve para comparar antes e depois. Um quadro NTSC
tem 262 linhas, cerca de 488 ciclos cada.

A tela de título vem de uma execução do original no Mesen (abertura inteira, sem apertar nada). O resumo dela está em
`tests/reference/super_metroid/title/`, e só ele é preciso para refazer a tela e a música (a música exige o `ffmpeg` com
`libgme`):

```powershell
python scripts/build_title.py --preview tests/out/titulo.png
python scripts/build_opening.py       # depois do título, cujas cores usa; --check confere sem gravar
python scripts/build_title_music.py
python scripts/build_menu.py          # menus fora do jogo; --check confere sem gravar
python scripts/build_pause.py --preview tests/out/pausa.png
```

O mesmo estado do chip de som serve para outros sons do original (também exige o `ffmpeg` com `libgme`):

```powershell
python scripts/build_original_sounds.py              # todos
python scripts/build_original_sounds.py skree_dive   # só um
python scripts/build_game_music.py                   # músicas das salas; lê a ROM original
python scripts/build_game_music.py --measure         # só mede a repetição, sem gravar
python scripts/build_fm_music.py                     # música de Brinstar para o chip de som; lê a ROM original
```

A ROM vai até 4 MB. Código e sons ficam abaixo de `$200000`, e a compilação mostra a folga das duas partes. Uma música vai para
`res/far_music.res`, na parte de cima, só se nunca tocar no título, nos menus nem numa sala em que se salva
([ADR 0016](adr/0016-rom-de-ate-4-mb-com-o-save-por-cima.md)).

Para medir de novo, rode `scripts/sm_reference.ps1 -Script scripts/sm_title_reference.lua -Out tests/out/sm_title/title.csv`
e passe a pasta com `--measure` a `build_title.py` e `build_title_music.py`. Para a abertura, use
`scripts/sm_opening_reference.lua`, com `-Out tests/out/sm_opening/opening.csv`, e `build_opening.py --measure`. O wrapper exige um save state existente, mas este coletor não o usa.

Para preencher uma lacuna de referência de céu, o coletor específico é
`scripts/sm_sky_reference.lua`, usando o mesmo wrapper headless. Os probes já
estão arquivados; não executar novamente para ajustar o port. A opção
`sm_reference_cache.py import-sky prefixo1 prefixo2` preserva CSV, screenshots,
VRAM/CGRAM e hashes da ROM/state/script de cada captura. O cenário `wall_open`
no coletor de física documenta seu reposicionamento, para não confundir uma
amostra controlada com uma travessia normal da sala.

## Grafo do mundo de Crateria (etapa 6.5)

`rooms/world.json` guarda as salas de Crateria do Super Metroid e as portas entre elas,
extraídas do original; o jogo e os testes só leem esse arquivo versionado. Para regenerar
(precisa da ROM, só leitura; padrão `D:/roms/snes/Super Metroid (Japan, USA) (En,Ja).zip`):

```powershell
python scripts/extract_world.py                 # reescreve rooms/world.json
python scripts/extract_world.py --check         # falha se o arquivo não bater com a ROM
python tests/check_world.py                     # validação sem ROM (também em scripts/test.ps1)
```
