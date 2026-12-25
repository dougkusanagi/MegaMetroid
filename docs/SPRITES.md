# Pipeline de sprites

## HUD: correção visual de 04/11/2026

`python scripts/build_hud.py` reserva seis posições na PAL0: preto (1), azul (2),
branco (3), rosa (4), rosa escuro (8) e claro (13). Landing Site usa entradas
duplicadas sem pixels; Crateria 2 reindexa o terreno em entradas livres. O teste
por hash RGB/32 conserva a cor de cada pixel na precisão do VDP. PAL1/2/3 não mudam.
O gerador do Landing Site aplica a reserva após quantizar, sem usar as novas
cores para escolher os pixels do terreno. A reserva é idempotente.

ENERGY mantém 32×8, números 8×8 e ícones 24×16/16×16; sem escala. O separador
verde da prancha ENERGY não faz parte das letras. Fundo preto, glifos branco/azul,
ícones e tanques rosa. Ícones ocupam linhas 1–2, contadores e energia a linha 3,
tanques a linha 2. Avisos em português expandem a janela de 32 para 40 px por
120 quadros, sem substituir os indicadores; reaparecem apenas ao voltar à porta.

Continuam 37 tiles / 1.184 bytes VRAM e 96 glifos no lugar da fonte SGDK;
nenhum sprite adicional. Cache de células cresce 64 bytes e o aviso usa dois bytes.
Cache por estado e traçado otimizado de disparo permanecem. Novas salas precisam
reservar as mesmas cores PAL0. Mini-mapa e progressão de tanques ficam pendentes.
A captura original versionada confirma o pequeno ENERGY na linha inferior;
não se alegam medidas precisas da imagem ampliada nem fidelidade completa.

## ## Oclusão da porta: correção atualizada de 06/11/2026

A oclusão antiga cobria só os batentes superior e inferior (32×16 px, de
Y−8..Y+8 e Y+56..Y+72); os lados/centro da moldura ainda deixavam pixels da
Samus visíveis. `patch_door_lips` agora altera os atributos de BG_A em toda a
área de 32×64 px da porta, mais uma fileira de tiles acima e abaixo. Pixels
transparentes continuam transparentes; a abertura mostra o fundo e a animação
da tampa continua fornecida pelo sprite. O terreno/arte da moldura cobre a
Samus integralmente na faixa da porta.

Sem tiles, sprites ou cores novos. O callback do MAP percorre as portas e
apenas os quatro tiles de cada fileira que cruza a atualização. `scripts/test.ps1`
passa e a verificação VDP confere a prioridade em toda a moldura. As cenas de
sobreposição (6–10) passam a usar a porta leste inferior (sem destino) porque
as duas portas oeste agora estão ligadas a salas construídas; a ida e volta
pelas portas oeste é conferida no smoke de travessia.
Isso não mede todas as poses, salas futuras ou portas verticais. A revisão
também registra a ausência de readback específico da Crateria 2 e de uma
sequência incremental de scrolling junto às portas; as travessias passam,
mas não provam sozinhas todos os atributos visuais nesses casos.

As pranchas originais ficam em `res/images/original-references/` (só na máquina local e ignoradas pelo Git), **exceto** a prancha da Samus, versionada a pedido do usuário (ver `README.md` da pasta). Os scripts em `scripts/` extraem delas PNGs prontos para o `rescomp` do SGDK. O resultado é versionado em `res/images/*-original-sgdk/`.

Requisitos: Python 3 e Pillow (`python -m pip install "Pillow>=9.1"`). Execute os scripts na raiz do projeto.

## Princípios

- **Cores originais.** Os PNGs guardam as cores do SNES como estão na prancha. O `rescomp` converte para o formato do Mega Drive na hora do build, então nunca é preciso editar cor no PNG nem extrair de novo para mudar uma cor.
- **Paleta indexada fixa.** O índice 0 é transparente. Todos os quadros de um mesmo personagem usam a mesma ordem de cores, então um traje ou um ciclo de cor é só uma troca de paleta (`PAL_setPalette`), sem tiles novos.
- **Pivô comum.** Todos os quadros de um personagem têm o mesmo tamanho, e o ponto de referência fica sempre no mesmo pixel. `SPR_setPosition` não precisa de correção por quadro.
- **Esquerda e direita separadas.** A Samus tem arte própria para cada lado (o canhão fica no braço direito). Não use `SPR_setHFlip` nela.
- **Nada entra na ROM sozinho.** O `makefile.gen` do SGDK só compila os `.res` da raiz de `res/`. Os `.res` gerados nas subpastas são catálogos: copie para o `.res` do jogo só o que for usado.

## Samus

```powershell
python scripts/extract_original_samus_sprites.py
```

Lê `res/images/original-references/SNES - Super Metroid - Playable Characters - Samus Aran.png` e regrava `res/images/samus-original-sgdk/`:

| Saída | Conteúdo |
|-------|----------|
| `poses/samus_<pose>_<nome>.png` | Uma tira por pose do jogo. Quadros de 64×64 (8×8 tiles), na ordem da prancha |
| `samus_poses.res`, `manifest_poses.csv` | Um `SPRITE` por pose; o manifesto tem o número da pose no jogo, o nome, as poses que usam os mesmos quadros (`aliases`) e a posição de cada quadro na prancha |
| `palettes/pal_samus_<nome>[_<n>].png` | Uma paleta de 16 cores por linha de amostra da prancha |
| `samus_palettes.res`, `manifest_palettes.csv` | Um `PALETTE` por paleta; o manifesto lista as 16 cores em hexadecimal |
| `effects/samus_fx_<nome>_<nn>.png` | Morte, Crystal Flash e *missile fins* |
| `samus_effects.res`, `manifest_effects.csv` | `SPRITE` dos efeitos de quadro único; o manifesto indica a paleta de cada um e se está pronto para o SGDK |

### Poses

O número da pose (`09`, `1A`…) é o do jogo original, lido das faixas azuis da prancha. A transcrição está em `scripts/data/samus_pose_labels.csv`, com a posição de cada faixa. Faixas empilhadas sem quadros entre elas são poses que compartilham os mesmos quadros: a tira recebe o nome da primeira, e as demais aparecem em `aliases`. Poses sem número na prancha usam `xx`. A coluna `diamond` registra a marca ♦ da prancha.

O quadro de 64×64 é a janela `(8, 8)–(72, 72)` da caixa de 80×80 da prancha, que contém todas as poses. Com a Samus em pé, os pés ficam na linha 59 do quadro e o corpo fica centrado por volta da coluna 32.

Os quadros de demonstração de paleta (o traje de frente em cada cor) não viram tiles, já que essas cores estão nas paletas.

### Paletas

Cada linha de amostra da prancha tem 15 cores (índices 1 a 15), na mesma ordem dos índices dos quadros. O índice 0 recebe a cor de fundo da caixa, só para marcar a transparência.

| Grupo | Linhas |
|-------|--------|
| `power_suit`, `varia_suit`, `gravity_suit` | 1 |
| `<traje>_yellow_cycle`, `_green_cycle`, `_blue_cycle`, `_white_cycle` | 3 |
| `<traje>_long_white_cycle` | 7 |
| `hyper_beam` | 10 |
| `flashback` | 1 |
| `death_tiles_suit`, `death_tiles_suitless`, `death_intro_*`, `death_unused_original` | 1 |
| `death_fading` | 9 |
| `crystal_flash_parts`, `crystal_flash_palette_animation` | 6 |
| `crystal_flash_reference_gray`, `crystal_flash_reference_suit`, `missile_fins` | 1 |

Exemplo de troca de traje sem trocar tiles:

```c
PAL_setPalette(PAL2, pal_samus_varia_suit.data, DMA);
```

### Efeitos

Cada figura avulsa vira um PNG numerado na ordem de leitura. O script escolhe a primeira paleta extraída que contém todas as cores da figura, testando antes as paletas da própria região (`palette` no manifesto). Quando nenhuma serve, a figura usa uma paleta própria (`own`).

Algumas regiões saem inteiras, como referência e sem `SPRITE` (`sgdk_ready = no`):

- `death_tiles_tileset` e `death_tiles_loose`: tiles de fundo da morte, com várias paletas.
- `death_sequence`: o corpo sem traje desenhado junto com as partículas, com duas paletas. No jogo são sprites separados: use `death_suitless_*` com as partículas de `death_shattering_suit`.
- `death_shattering_suit`: as partículas se sobrepõem entre quadros, então os quadros são recortados quando a morte for implementada.


### Folha de animação do jogo

O jogo não carrega as poses avulsas. `scripts/build_player_sheet.py` monta `res/images/player/samus_sheet.png` a partir delas, e gera `inc/player_anim.h` com o enum `PLAYER_ANIM_*`:

- Cada linha é uma animação e cada célula é um quadro de 64×64, lido da esquerda para a direita.
- A lista `ANIMATIONS` do script diz quais poses entram, em ordem: ação, pose para a direita, pose para a esquerda e, opcionalmente, a mira (`U`, `DU`, `D`, `DD`; frente se omitida). Para incluir uma pose nova, acrescente uma entrada e rode o script de novo.
- Uma pose pode ser `'NN'` (a tira inteira) ou `'NN:i'` / `'NN:i-j'` (só esses quadros). As tiras de mira começam com um quadro de transição; a folha usa só o quadro mantido.
- O script também gera `player_muzzle[]`: a boca do canhão no primeiro quadro de cada linha, em pixels a partir da posição do corpo. É o pixel das cores do canhão (índices 5, 7, 8 e 13 da paleta Power Suit) mais distante na direção da mira. O tiro sai desse ponto.
- A esquerda é sempre uma linha própria (`PLAYER_ANIM_<ação>_L` vem logo depois de `_R`). O código soma 1 à linha da direita; não use `SPR_setHFlip`.
- Linhas podem ter quantidades diferentes de quadros. O `rescomp` descarta as células vazias no fim de cada linha.
- Os pés das poses de chão (`GROUNDED`: parado, andando, pouso, agachar, abaixar e levantar) ficam todos na linha 58 da célula, a última do retângulo de colisão (`y + 47`). Cada pose anda inteira para isso, sem mudar a posição relativa entre os quadros da mesma pose. Sem isso a agachada da prancha original ficava 11 px acima do chão. As poses do ar não são alinhadas.
- O `.res` usa tempo 5 por quadro, como a folha antiga. Tempo 0 deixa a animação parada.

```powershell
python scripts/build_player_sheet.py
```

A paleta é `pal_samus_power_suit` (um `PALETTE` no `res/resources.res`). A folha é versionada, porque o build do SGDK não roda Python.

## Outras pranchas

### Tempos de agachar, bola e pousos (2.8.3)

As tiras existentes foram mantidas. Os tempos agora seguem a medição do Mesen:
abaixar/levantar duram 3 ticks, morfar/desmorfar 6 (3 por quadro), pouso normal
7 (5+2 por quadro) e pouso do giro 1. Para as transições de dois quadros e os
pousos, o render seleciona o quadro pelo contador da simulação, sem depender
dos 5 ticks padrão do SGDK. Desmorfar no chão termina na pose agachada.

Sem tiles, sprites ou paletas adicionais. O contador antigo de duração de ↓
foi removido: menos 4 bytes de RAM no núcleo do 68000. A hitbox original por
estado ainda será tratada na 2.8.4. Medidas e testes em `docs/FISICA.md`.

### Virada (3.2.7)

A folha inclui `TURN` (`25/26`, pés alinhados) e `TURN_AIR` (`2F/30`).
Os nomes das poses indicam o lado **inicial** da Samus. O núcleo mantém esse
lado e um contador visual de seis ticks; o render mostra os quadros 0, 1 e 2
por dois ticks cada, sem loop do SGDK. A frenagem continua usando `turn` e
`turned`, com as velocidades já medidas. Mira/tiro têm prioridade visual,
preservando a origem do canhão; bola, giro e chute não exibem a virada normal.

Medida reproduzível: cenários `turn`, `turn_moving` e `air_turn_rest` de
`scripts/sm_reference.ps1`, colunas `pose`, `anim_frame` e `anim_timer`.
No chão o original usa `25`, no ar `2F`, ambos por 2+2+2 ticks.

Custo: quatro linhas/12 quadros na folha, dois inteiros adicionais no núcleo
(8 bytes de RAM no 68000). Os novos quadros têm até 18 tiles, abaixo do máximo
já reservado pela Samus; sem sprite ou paleta adicional em VRAM. Ciclos de CPU
ainda não medidos em hardware. `build_player_sheet.py` valida os pixels gerados;
o teste da ROM verifica os três quadros nas quatro tiras pelo BlastEm via API.

### Pulo normal: sequência de quadros (correção de 18/10/2026)

O pulo normal usa a tira `4D/4E` na subida e na descida. `29/2A` é a queda
ao sair de uma borda. No Mesen, `jump_stand` mantém a pose `4D` por 91 ticks:
quadro 0 por 3 ticks, quadro 1 por 43, quadros 2, 3 e 4 por 4 ticks cada,
quadro 5 até pousar (33 ticks nessa medição). Esses tempos dependem da altura
do salto: o quadro 1 aguarda a descida, e o 5 aguarda o chão.

O núcleo controla `jump_frame` e `jump_frame_ticks`; o render escolhe esse
quadro, sem o loop automático do SGDK. A saída `4B/4C` continua com o tempo
de transição já existente no porte. Nenhum tile novo: os seis quadros estavam
na folha. Custo adicional: dois inteiros (8 bytes de RAM no 68000), um contador
atualizado por tick; ciclos de CPU ainda não medidos em hardware.

Para reproduzir a medida: `./scripts/sm_reference.ps1 -Scenario jump_stand
-Out tests/out/sm_jump_animation.csv`. O CSV inclui `anim_frame` e `anim_timer`,
lidos de `$0A96` e `$0A94`, conforme o
[mapa de RAM do disassembly](https://github.com/InsaneFirebat/sm_disassembly/blob/master/src/memory.asm).
`normal_jump_animation()` verifica os tempos na subida/descida, em ambos os
lados e com pulo curto; a ROM confere tira e quadros renderizados nos dois lados
pelo teste da API GDB do BlastEm.

### Power Beam em jogo (3.2.6)

`python scripts/build_beam_sheet.py` gera `res/images/player/beam.png` (8 direções,
na ordem do manifesto) e `beam_impact.png` (os cinco primeiros quadros laranja de
`weapons_impact_r00`; os dois últimos são azuis). A paleta compartilhada ocupa PAL3:
as 15 cores da tira do tiro, incluindo transparência, mais branco no índice 15.
Nenhuma cor é quantizada pelo script. Os PNGs gerados são versionados.

O impacto fica no primeiro pixel bloqueado pela varredura, por 10 ticks (2 por
quadro), inclusive quando há parede entre o corpo e a boca do canhão. Sair da tela
ou esgotar a vida do tiro não gera impacto. Cada uma das três entradas do pool
fica ocupada até seu impacto terminar. O render reserva 4 tiles por entrada
(12 tiles / 384 bytes de VRAM, contra 3 tiles antes), sem realocar durante a troca
de definição; usa até 3 sprites de hardware. O núcleo acrescenta 36 bytes de RAM
no 68000 (três inteiros de 32 bits por entrada); a cópia da definição do tiro
reserva os mesmos 4 tiles do impacto. A varredura existente mantém seu limite
de 12 passos por tick por tiro; não houve medição de ciclos no hardware.

```powershell
python scripts/extract_sheet_sprites.py            # todas
python scripts/extract_sheet_sprites.py weapons    # só uma
```

Cada prancha vira `res/images/<prancha>-original-sgdk/`, com um `.res` (catálogo) e um `manifest.csv`. As regiões de cada prancha ficam em `SHEETS`, no início do script. Os nomes seguem a posição na prancha (`_rNN` é a linha, `_N` é o pedaço de uma linha). Os nomes definitivos ficam para a etapa que usar cada recurso.

| Prancha | Pasta | Conteúdo |
|---------|-------|----------|
| Weapons | `weapons-original-sgdk` | Míssil e super míssil em 8 direções; tiro laranja em 8 direções (provavelmente o Power Beam sem carga, conferir no jogo); bomba, segunda bomba e fumaça; feixes fino e grosso (3 quadros por direção); impactos e explosões; grapple beam |
| Objects, Items & Doors | `objects-original-sgdk` | Tampas de porta por cor (vertical e horizontal, como tiles); itens e upgrades; estátuas Chozo, estações, elevador e portas grandes |
| Doors | `doors-original-sgdk` | Portas com batente e abertura da tampa (azul, rosa, verde, laranja, cinza) e portas de Ceres |
| Samus's Starship | `starship-original-sgdk` | Nave como `IMAGE` (192×80): luzes como uma imagem e 8 paletas (`starship_lights_pal_NN`), escotilha abrindo em 10 imagens |
| Status Bar | `status-bar-original-sgdk` | Tiles do HUD: texto ENERGY, ícones de item (apagado/aceso), AUTO, dígitos e tiles do minimapa em 3 cores. O preto vira o índice 0 |
| Enemies | `enemies-original-sgdk` | Uma tira por linha de inimigo nas três colunas da prancha. Mapeamento confirmado na 5.2: Zoomer = `enemies_left_r00`; Skree = `enemies_left_r01`, Waver = `enemies_left_r02`; Ripper = `enemies_left_r06`; Geemer = `enemies_right_r12_0` e `enemies_right_r13_2` |

Como na Samus, as cores são as originais e o índice 0 é transparente. Cada tira usa uma paleta só. Quando uma linha precisa de mais de 15 cores (quadros de dano piscando, por exemplo), ela é dividida em tiras consecutivas.

Quadros por tira: Zoomer 6 de 24×24, Skree 7 de 24×32, Waver 5 de 32×24, Ripper 3 de 24×16, Geemer 3 de 24×32 e 6 de 24×40.

O jogo não usa essas tiras para nenhum inimigo, e sim as de `enemies-original-rom`, montadas da ROM por
`scripts/extract_original_art.py` com o centro do inimigo num ponto fixo da célula. `scripts/build_cave_art.py` as
converte para a PAL1 da sala. No Skree, os quadros 0, 2, 3 e 4 giram o corpo e o 1 é o preparo. O Zoomer tem uma folha
de chão e outra de parede.

Ficam como referência em RGB, sem entrada no `.res` (`sgdk_ready = no` no manifesto):

- Recortes com mais de 15 cores, como as portas de Ceres em `doors` e alguns itens. No SNES esses gráficos são tiles de fundo com uma paleta por tile; no Mega Drive, as cores precisam ser separadas por tile entre as paletas disponíveis quando o recurso for usado.
- Quadros maiores que 128×128, que o SGDK não monta como sprite (limite de 16 sprites de hardware por quadro).
- `starship_tiles_and_palettes`: amostras de paleta e tiles da escotilha da prancha da nave.

Ainda não extraídos de forma geral: tilesets e mapas das demais salas (fase 6), chefes, cenas, título e fontes. Cada uma entra em `SHEETS` quando a etapa correspondente começar.


## Landing Site: integração visual 6.0

`python scripts/build_landing_site.py` regenera os recursos versionados em
`res/images/maps/landing_site/`, usando Pillow e numpy. A origem é o recorte
sem perdas da prancha nova de mapas de Crateria arquivado em
`tests/reference/super_metroid/landing_site/foreground.png`; não usa a imagem
editada anterior. O manifesto registra a prancha, checksum e recorte
(4615,1,2304,1248). O azul da prancha é transparência, não a cor do céu.

O fundo de 256×1280 vem dos cinco mapas de tiles do céu na ROM (`original-sky-91F8.png`, gerado por
`extract_original_art.py`), com os cinzas vistos na tela do original; ver o ADR 0006.

**Tons do céu.** O original tem sete cinzas com um leve azul na tela; o VDP tem três cinzas nessa faixa. Os outros quatro
alternam, pixel a pixel, um cinza e a entrada azulada mais próxima (`SKY_COLORS` em `build_landing_site.py`). Cores lisas
a um degrau do cinza foram testadas e saem verdes, roxas ou azuis demais; misturar só cinzas deixa grão visível.

**Explosões, fumaça e drops.** Desenhos comuns de sprite do original (`$9A:D200`), extraídos por `EFFECT_SHEETS` em
`scripts/extract_original_art.py`. Explosões, fumaça e super míssil usam a PAL2 (Samus); os drops de energia e o míssil
usam as entradas da PAL0 reservadas ao HUD, iguais em todas as salas. Enquanto a Samus brilha com o tiro carregado, as
explosões brilham junto. Só o que está na tela ocupa memória de vídeo (`passing_sprite` em `src/game.c`).

**Chuva.** No original é uma terceira camada (BG3), somada à imagem; o Mega Drive só tem duas. O porte usa 35 sprites
de 32×32 (`render_rain` em `src/game.c`), escritos direto na tabela de sprites, à frente dos do SGDK. A entrada 0 é sempre a
da frente: por isso ela troca de lugar com a 29, e a chuva ocupa a 0 e as 30 a 63. Numa linha cheia, somem os sprites de trás. Em salas com céu, o SGDK fica com as entradas 0 a 28;
se passar disso, a chuva não aparece naquele quadro. O desenho (`original-rain.png`) são os quatro trechos mais densos do
mapa de tiles da ROM, com os cinco quadros da animação: cerca de 1.560 pontos por tela, contra 1.700 no original.
Medidos no original: 6 px por quadro para baixo e ±4 ou ±6 px para o lado, sorteados ao entrar na sala, presos à tela e
não à sala. São dois tons, nas entradas 13 e 8. Como o Mega Drive não
soma cores, cada sprite escolhe a paleta pelo bloco atrás do seu centro: PAL0 sobre o céu e PAL1, mais escura, sobre a
rocha (`shade_rain`). A escolha vale para o sprite inteiro, então na borda da rocha alguns pontos ficam no tom vizinho. Não foi reproduzido o deslocamento de um quadro que o
original aplica quando a câmera muda de velocidade.

As portas usam o primeiro quadro fechado de `doors_door_r00`, espelhado na
parede direita: (0,608), (0,1120), (2272,352), (2272,1120). A nave usa
`starship_hatch_00` em (1057,1101), com precisão visual de um pixel contra a
captura do save. Toda a arte é composta no MAP de BG_A; o scroll do SGDK mantém
os objetos visíveis ao entrar e sair da tela. Nave/portas são estáticas e não
mudam colisão, spawn ou progressão. A base de blocos vem do próprio mapa novo;
blocos ainda não podem ser destruídos.

**Paletas.** PAL0: terreno; PAL1: céu e tons de porta; PAL2: Power Suit sem
alteração; PAL3: nove cores distintas do feixe no VDP, mais seis tons de nave.
Cada tile escolhe uma única paleta por erro de cor ponderado, sem dithering ou
redimensionamento. Assim, a forma dos pixels é preservada, mas há aproximações
nas cores de nave/portas. As nuvens mantêm tons neutros em vez de ficarem
avermelhadas pelo truncamento isolado de canais. As 15 cores SNES da prancha do
feixe já se reduziam a nove no VDP; a nova indexação mantém exatamente essas
cores e a transparência. `build_beam_sheet.py` reutiliza essa PAL3 e não repõe
a paleta antiga ao regenerar os tiros.

**Custo.** Tiles de cenário: 311 de foreground e 126 de background na build
validada, 437 tiles / 13.984 bytes de VRAM. Quatro bancos de 16 cores no total,
nenhum sprite adicional de hardware ou entidade alocada. A composição e escolha
de paletas são feitas no host; por frame permanece o scroll de dois MAPs. A ROM
continua alinhada em 1.441.792 bytes. A colisão conserva sua grade de 44.928 bytes
em ROM. O novo campo do nível usa dois bytes por definição. O readback de vídeo
reserva cerca de 8,4 KB apenas na ROM de smoke; não entra na ROM normal.

**Validação.** `scripts/test.ps1` confere dimensões, uma paleta por tile e as
cores efetivas do feixe/impacto, além das regressões do núcleo.
`python scripts/smoke_test.py --capture-scenes` reconstrói seis vistas a partir
da VRAM, CRAM, scroll e SAT lidos pela própria ROM no BlastEm, via GDB. Confere
os pixels dos planos, bancos de paleta e scroll contra os recursos compilados;
não é uma comparação automática com todas as cenas possíveis do SNES.


### 6.0.1 — Continuidade do scroll e medição dos saltos

O módulo `% 512` aplicado antes de `MAP_scrollTo` era incorreto: o próprio MAP
já repete os blocos do recurso. Cruzar 1024→1023 fazia o parâmetro do fundo saltar
0→511, solicitando um redraw completo. Agora o fundo recebe Y contínuo da câmera;
o hardware e o MAP cuidam da repetição. A arte não foi retocada por causa dessa
mudança.

No BlastEm NTSC, em 110 quadros medidos por salto, após aquecimento e com pelo
menos 24 px de movimento vertical de câmera (1024→988 na execução validada),
o resultado foi:

| Medida | Normal antes/depois | Giratório antes/depois |
|---|---|---|
| VInts perdidos | 2 → 0 | 2 → 0 |
| Maior fila DMA (bytes) | 4.368 → 912 | 4.872 → 1.032 |
| Maior carga média de 8 quadros (%) | 42 → 28 | 46 → 32 |

O smoke falha se esses trajetos perderem VInts, ultrapassarem 2 KB de DMA ou se
não executarem o salto com o deslocamento de câmera esperado. Os valores são
desse cenário, não um benchmark de todas as salas/inimigos nem garantia para
qualquer emulador ou hardware. O port não recebe instrumentação na ROM padrão.

`tests/reference/super_metroid/landing_sky/` conserva quatro probes adicionais
do original (câmeras Y=976, 1024, 688 e 43), incluindo scanlines, VRAM, CGRAM e
screenshots. **Correção (2026-12-23):** as posições high/upper foram forçadas, e a troca de linhas do céu não
acompanhou. A repetição vista nelas é resto da memória de vídeo, não comportamento do original (ADR 0006).

### Mira diagonal parada e agachada (3.3.1)

Y/Z selecionam diagonal acima/abaixo sem movimento. As poses de quadro único
05–08 (em pé) e 71–74 (agachada) usam o quadro 0; as oito linhas são alinhadas ao
chão pelo gerador, que calcula a boca do canhão para os tiros diagonais.
A folha passa de 64 para 72 linhas, mantendo streaming de um quadro por vez,
sem novos sprites simultâneos. O input acrescenta um inteiro a `MmInput`
(4 bytes no alvo), sem alocação dinâmica. Y+Z cancelam o modificador.

### Wall jump (3.3.2)

O cache `wall_open` fornece 80 quadros da pose 83, incluindo `anim_frame` e
`anim_timer`. Os desenhos 0/1 duram cinco ticks cada; depois os índices
originais 3–10 fazem um ciclo com três ticks nos ímpares e dois nos pares.
O render reutiliza os dois quadros de WALL_KICK e os quadros 1–8 de SPIN,
sem acrescentar tiles ou sprites. `jump_frame/jump_frame_ticks` são reutilizados,
sem aumento da struct ou do consumo de RAM da ROM padrão. Ao sair do chute,
o relógio é reiniciado para não passar um índice 6–10 à tira de pulo normal.

O smoke usa uma parede controlada de colisão (2 KB adicionais apenas na ROM
de teste), compara tira e quadro após cada VBlank nos dois lados e confere tiro
e pouso. Os tempos à esquerda são espelhados do cenário à direita; a captura
não demonstra todas as variantes de equipamento ou entrada. Limites físicos
da saída estão em `FISICA.md`.

### Porta animada, transparência e prioridade (6.6.3/6.6.4)

`python scripts/build_door_cap.py` gera cinco quadros completos de 32×64 px
(160×64), mantendo índice 0 transparente. O quadro 0 é a porta fechada;
1–3 retraem a tampa em passos de seis ticks; 4 conserva o batente aberto.
O metal fica no mesmo lugar nos cinco quadros: a folha desloca os dois últimos (1 e 4 px), e `SHEET_SHIFT` desfaz isso.
O metal e a tampa pertencem ao mesmo sprite. A PAL1 mantém azuis 9/10/11,
cinzas 3/6/8/12/13 e realce 14; o branco original aproxima para 14.

`build_landing_site.py` remove a máscara exata dos pixels azuis da tampa já
presente na referência e preserva o terreno restante. Esses pixels voltam à
transparência de céu. Não grava outra porta fechada por cima. O sprite deixa
aparecer o mapa e o céu nos pixels transparentes, sem preencher uma faixa preta.
O preto pertencente ao desenho original do batente continua opaco.

Portas usam `SPR_setAlwaysOnTop` (`SPR_MIN_DEPTH`), à frente de Samus e feixes.
Cada porta reserva 32 tiles e dois sprites de hardware (2×32×32); oito portas
reservam 256 tiles e 16 sprites, dentro dos 420 tiles da engine. Não há novos
campos em Game. Portas verticais continuam ocultas até haver sala construída.
A paleta de porta da Crateria 2 continua sendo uma aproximação da PAL1 local.

O host confere todos os pixels e máscaras dos cinco quadros, além da ausência
da tampa azul no mapa. O smoke confere quadro, espelhamento, posição e ordem;
o readback VDP verifica oito cenas, incluindo as duas portas inferiores abertas
com Samus sob o batente. Compara a máscara transparente e prova, pelos pixels
da SAT, que o metal cobre Samus nos dois sentidos, sem captura do desktop.

### Pouso atirando (3.3.4)

E6/E7 entram como LAND_SHOOT na folha, com os pés alinhados na linha 58.
Com LAND, mira frontal e pose de tiro ativa, o render usa essa tira e o mesmo
relógio do pouso normal: cinco ticks no quadro 0, dois no 1. Ao terminar volta
à pose de tiro parada; mirar em outra direção mantém a pose dessa mira.
Começar a andar cancela o pouso pelo núcleo existente.

As capturas `land_shoot_right/left` medem ambas as direções, em chão plano,
com salto normal e tiro segurado. O smoke compara os quadros após VBlank com
o cabeçalho gerado do cache. A cobertura não demonstra todas as combinações
de mira, equipamento ou disparo no instante do contato. A retenção curta da
pose após soltar o tiro segue a regra já existente do port.

Quatro desenhos de 64×64 são acrescentados à ROM; a reserva do sprite continua
sendo o máximo da folha, sem novo sprite ou campo na struct do jogo.

O piso controlado desta verificação reserva 2 KB estáticos apenas na ROM
de smoke, sem afetar a RAM da ROM padrão.

### Moonwalk frontal (3.3.5)

As tiras 4A (direita) e 49 (esquerda), seis desenhos cada, entram em MOONWALK,
com pés na linha 58. O núcleo mantém `moonwalk_ticks` em 1..96 e o render
seleciona `(ticks - 1) / 16`, sem depender do relógio automático do SGDK.
O canhão mantém a orientação e a origem de tiro da tira. A opção do núcleo
`moonwalk_enabled` começa ligada na Samus e desligada nos corpos genéricos.
Dois inteiros novos custam 4 bytes por corpo no 68000; a reserva de tiles do
sprite continua determinada pelo máximo da folha. O fixture do smoke usa
2 KB estáticos adicionais apenas na ROM de teste.

`moonwalk_right/left` medem a opção original ligada em $09E4, posição por
quadro, entrada, ciclo completo, parada e soltura de tiro em chão plano.
O cabeçalho gerado inclui 110 posições relativas e quadros que coincidem nos
dois sentidos. Sem nova medição para os testes rotineiros. Diagonais 75–78 e
transições BF/C0/C1–C4 ainda não são usadas; salto e mira diagonal seguem os
controles comuns. A entrada em movimento e as rampas precisam de cobertura.

### Moonwalk diagonal (3.3.6)

As tiras 76/75 (mira para cima em diagonal) e 78/77 (para baixo) entram como
`MOONWALK_AIM_UP` e `MOONWALK_AIM_DOWN`, seis desenhos cada, com os pés
alinhados na linha 58 como o frontal. Os rótulos da prancha nomeiam o lado de
cada pose, então a linha da direita é 76/78 e a da esquerda 75/77 (o `+1` da
esquerda vale como nas demais ações). O render usa `moonwalk_ticks` para o
quadro `(ticks - 1) / 16`, o mesmo relógio do frontal, e a boca do canhão vem
do primeiro quadro de cada tira (diagonais DU/DD). A reserva de tiles do sprite
continua determinada pelo máximo da folha; nenhum sprite, paleta ou campo novo.

### Moonwalk no salto (3.3.7)

BF/C0 e C1–C4 não têm tiras próprias: na prancha são aliases das poses de
virada `25/26` e `8B–8E` (mesmos quadros, ver `manifest_poses.csv`). A
transição do pulo a partir do moonwalk reutiliza `TURN`/`TURN_AIR`, sem linhas,
tiles ou paletas novos. O download restaurado da prancha (asset 182270,
6496×4384) regenerou a extração idêntica à versionada.

