<h1 align="center">Mega Metroid</h1>

Powered by  <a href="https://github.com/Stephane-D/SGDK">SGDK</a>

![Tela principal do Mega Metroid](.github/preview.png)

Build instructions: [`docs/BUILD.md`](docs/BUILD.md).

Instruções de contribuição com agentes: [`AGENTS.md`](AGENTS.md). O
[`CLAUDE.md`](CLAUDE.md) importa essas regras e orienta a investigação de
fidelidade e desempenho por evidências, sem mudar o objetivo do porte.
Exemplos de pedidos e orientações para formulá-los: [`PROMPTS.md`](PROMPTS.md).
Modelos, esforço e seleção de subagentes: [`docs/AGENTES.md`](docs/AGENTES.md).
Entrada no T3 Code: **Claude / Sonnet 5.5 / low** ou
**Codex / GPT-6.1 Sol / low / service tier default**, conforme a assinatura usada.

Os smoke tests usam BlastEm acelerado, sem áudio e headless por padrão.
Após compilar com `-SmokeTest`, use `python scripts/smoke_test.py --mode quick` para movimento e combate ou `--mode affected` para selecionar grupos pelas alterações locais. Antes de integrar, rode `./scripts/test.ps1` e `python scripts/smoke_test.py --mode full` para incluir todas as capturas. O paralelismo é automático. Veja os [critérios de seleção](docs/BUILD.md).
Para conferir só o título e os menus, use `python scripts/smoke_test.py --menus --capture-scenes` após compilar com `-SmokeTest`.

Pipeline de extração e importação de sprites: [`docs/SPRITES.md`](docs/SPRITES.md).

Histórico de correções, melhorias e adições: [`CHANGELOG.md`](CHANGELOG.md).

O Landing Site usa a arte nova de Crateria: paredes e vegetação restauradas,
quatro portas azuis fechadas e a nave. O céu é o da ROM original, com as cinco telas de altura, as faixas de nuvens que
deslizam, os relâmpagos e a chuva. Os passos levantam respingos no local de pouso e nas salas 7 e 8 de Crateria. Na sala 7, a câmera só desce quando Samus passa pelo piso quebrável. Blocos de bomba fecham a passagem sob a torre, como no original.
As portas azuis abrem com um tiro e só deixam passar depois de terminar a abertura; a porta
de chegada fecha assim que Samus libera a passagem. Para voltar, atire de novo. A tampa usa os cinco quadros originais da
abertura. Num jogo novo, Samus sai de dentro da nave. Na escotilha dela, **↓** faz Samus entrar para recarregar energia e munição e salvar o jogo; o jogo continua dali
quando você escolhe o mesmo arquivo na tela DADOS DA SAMUS. Há três jogos salvos, na memória de bateria do cartucho. Há adaptação de cores às
quatro paletas do Mega Drive. Regeneração e capturas da ROM em `docs/BUILD.md`.

A porta leste superior do Landing Site leva à Crateria 2. A leste inferior leva ao túnel da Crateria e, dele, a uma sala
com um bloco que quebra com tiro e um poço abaixo. A porta leste da Crateria 6 leva à estação do mapa na Crateria 9. Caminhe até encostar no terminal para revelar o mapa de Crateria. Salve na nave para manter o mapa ao continuar. A porta oeste da Crateria 3 leva à Crateria 10, com um tanque de energia, espinhos e paredes destrutíveis. Junto à porta oeste dessa sala, uma Yapping Maw ataca pelo teto e um Zebbo sai do piso e voa na direção de Samus. Depois de derrotado, ele pode voltar sem sair da sala. A câmera libera o corredor quando Samus entra no túnel sob a estátua. A porta no piso da Crateria 4 leva à Crateria 11, um poço de nove telas de altura com passagens fechadas por paredes que a bomba quebra. Para abri-la, pule, segure **↓** e atire.
No fundo do poço, a porta leste leva à Crateria 17, a antiga sala da Mother Brain, e dela à Crateria 18, com o elevador de Brinstar. Fique na plataforma e aperte **↓** para descer; embaixo, **↑** volta. A Brinstar 1 tem a Morph Ball; a Brinstar 2, blocos que quebram com tiro; e a Brinstar 3, os primeiros mísseis. Depois de pegar a Morph Ball, o olho de Brinstar acompanha Samus com um cone de luz que ilumina as rochas, o fundo da sala e a parte da armadura que atravessa o feixe.
As outras portas da Crateria 4 levam à estação de salvar (Crateria 12, **↓** na cápsula), ao túnel da bola (13), ao corredor dos Mellows (14) e à ladeira dos Zoomers (16). A porta vermelha da 14 pede mísseis e leva às bombas (15), na mão de uma estátua Chozo. Ao pegá-las, a porta tranca e só abre depois que você derrotar o Bomb Torizo.
As salas 12, 14 e 16 exigem a Morph Ball ou bombas. A cápsula da sala 12 salva sem recarregar energia nem munição. As portas cujas salas ainda não existem abrem, mas, na borda, o jogo
mostra `SALA AINDA EM CONSTRUCAO` por 120 quadros; afastar-se também remove o aviso.

A barra de status tem fundo preto e glifos pequenos branco/azul, com tanques acima
da energia e contadores abaixo dos ícones. A seleção usa realce rosa/branco.
Ocupa 32 px no topo; avisos em português aparecem abaixo por 120 quadros.
O minimapa e a pausa usam as grades de Crateria e de Brinstar extraídas da ROM do SNES. O rosa indica telas visitadas e o azul indica as reveladas pelo terminal. No minimapa, a posição de Samus pisca; na pausa, colchetes a marcam, e um ícone mostra a nave. O mapa inclui salas ainda sem acesso no porte.

Nas portas horizontais, as faixas de terreno acima e abaixo da moldura cobrem
a Samus durante entrada e saída do túnel, mantendo a abertura central visível.

A Samus usa animações originais de movimento, pulo, agachar, bola, mira e virada.
A virada tem três quadros, tanto no chão quanto no ar, preservando a física do movimento.
O pulo de parede mantém a sequência de chute e giro até pousar ou interromper
o giro, com tempos visuais baseados na referência original arquivada.

Small project with the intention of porting Super Metroid for Mega Drive / Sega Genesis.

Update: simple tile collision system implemented. 

O jogo começa com a abertura do original, de 24 segundos. No título, **START**, **A**, **B** ou **C** pulam a abertura e, depois, abrem a tela DADOS DA SAMUS. Nela há três jogos: SAMUS A, B e C,
com a energia, os tanques e o tempo de cada um. **↑/↓** escolhem, **START**, **A** ou **C** confirmam e **B** volta. Um lugar
vazio mostra **NOVO JOGO**. Durante a cópia ou exclusão, ele aparece como **LIVRE**. Os demais continuam do último save.
COPIAR JOGO e APAGAR JOGO pedem confirmação.
Se você apertar **B** junto com **START**, **A** ou **C**, o jogo cancela a operação mesmo com SIM selecionado. Um save de
uma versão anterior aparece em SAMUS A.

TESTE DE SOM, na mesma tela, toca as músicas e os efeitos do jogo: **↑/↓** trocam de lista, **←/→** escolhem (segure para percorrer a lista), **A** ou **C**
tocam, **B** para e **START** volta. Sem energia, o jogo acaba e oferece continuar do último save (ou recomeçar, se não houver)
ou voltar ao título.

| Botão | No jogo |
|---|---|
| Direcional | Andar, mirar, agachar (↓), virar bola (↓ duas vezes) |
| A | Atirar; em bola, soltar bomba |
| B (segurar) | Correr |
| C | Pular |
| Y / Z | Mirar na diagonal acima / abaixo (6 botões) |
| MODE ou X | Trocar de arma (6 botões) |
| START | Mapa e equipamento |
| ↓ na escotilha da nave | Salvar e recarregar |

Em controles de 3 botões não há troca de arma nem mira diagonal parada.

Detalhes dos controles (Mega Drive): direcional para andar, **B segurado**
para correr, **C** para pular (soltar C na subida para a subida na hora, como no Super Metroid; não dá para pular depois de sair de uma borda), **C** durante o pulo
giratório, encostado numa parede e com o direcional apontando para longe dela, faz pulo de parede, e **A** para atirar. **MODE** (o SELECT do SNES; ou **X**) troca a arma: Power Beam,
míssil e super míssil (os compartimentos vazios são pulados). No teclado
do Fusion configurado nesta máquina: A = tecla A, B = tecla S, C = tecla D.
Na pausa, o direcional move o mapa, **B** troca entre o mapa e o equipamento, **A** põe ou tira o item escolhido e
**START** volta ao jogo.

No controle de 6 botões, a mira de L/R do SNES fica em Z (baixo) e Y (cima); X alterna a arma como o MODE e fica livre para
cancelar item. Depois de selecionar o míssil, **A** o dispara; o ícone destacado na barra mostra a arma ativa. Nas portas conectadas, aproxime-se e use **A** para atirar na porta; atravesse
quando a animação terminar. O jogo mostra esse comando ao chegar perto. Segure Y para mirar na diagonal acima ou Z para a diagonal abaixo, inclusive
parado e agachado; soltar retorna à mira do direcional. Y+Z juntos deixam a mira no direcional. Para jogar com um controle Xbox no layout do SNES, veja o
remap do RetroArch descrito em `docs/BUILD.md`.
Segure cima para mirar acima; cima + esquerda/direita mira na diagonal, parado ou andando, e a pose
de mira aparece mesmo sem atirar. Baixo + esquerda/direita anda mirando na diagonal abaixo. No ar,
baixo mira para baixo. Tocar A dispara; segurar repete, como o Power Beam sem Charge medido no original. O tiro sai da boca do canhão da pose,
usa o sprite original nas oito direções e mostra um impacto animado ao atingir paredes.
Moonwalk frontal está ligado: no chão, segure A e aperte para trás para andar de costas
a 0,5 px por tick, mantendo o canhão para a frente, inclusive mirando nas diagonais. Solte A para virar.
Pular de costas solta o tiro e vira a Samus no ar.
↓ no chão agacha, com hitbox e pose menores; a Samus continua agachada ao soltar,
independentemente do tempo segurado. Para levantar, dê um novo toque de ↑, ande ou pule,
desde que haja espaço.
Dois toques de ↓ em até 1/3 de segundo, sem atirar, entram em bola, no chão ou no ar (hitbox de 10×14 px).
Com as bombas, **A** em bola deixa uma bomba, que explode depois de um segundo e arremessa a bola.
O traje Varia deixa a Samus laranja. Ao levar um golpe ela brilha em branco e pisca enquanto está invulnerável.
Com o **salto espacial**, aperte C de novo durante a queda do pulo giratório para subir outra vez. O **ataque giratório**
destrói inimigos e blocos de bomba ao tocar. Com menos de 30 de energia, a Samus parada fica ofegante.
Tanque de energia, tanque de mísseis, os três raios, os dois giros, botas de salto alto e traje Varia (metade do dano) estão na
Crateria 2, em posições provisórias, no lugar da bomba de força, que ainda não existe no porte. Uma partida nova começa sem Morph Ball e sem bombas. A Morph Ball fica na Brinstar 1 e as bombas, na Crateria 15, como no original. Saves anteriores preservam os equipamentos adquiridos.
Agachada, um novo toque de ↓ também entra em bola, sem pressa. Um toque no ar não faz nada. A bola não
atira e só gira enquanto se move. ↑ ou C desfaz a bola sem dar impulso de pulo;
no chão, volta para agachada se houver espaço. Outro toque de ↑ levanta. Segurar ↑
não conta como um segundo toque; em túneis que só comportam a bola, ela permanece bola.

As hitboxes seguem as dimensões medidas no original: 10×42 px em pé, 10×38 no
pulo normal, 10×24 no giro e 10×32 agachada. A caixa só cresce quando há espaço.

A caminhada acelera 0,1875 px/tick por tick até 2,75 px/tick (11 ticks); soltar o direcional desliza
a 0,5 px/tick por tick e virar leva 7 ticks. A corrida acrescenta 0,0625 px/tick a cada tick
no chão, até +2 após 32 ticks (4,75 px/tick no total). O salto conserva o bônus;
parar, inverter, bater numa parede ou soltar B no chão reinicia a corrida.
No ar o pulo normal anda a 1,25 px/tick e para ao soltar o direcional; o giro anda a 1,375 e mantém a
inércia; a queda de uma borda anda a 1 px/tick; a bola rola a 3,25. Os valores foram medidos no Super
Metroid original no Mesen 2 (`docs/FISICA.md`).
Referência: [disassembly de Super Metroid, banco 90](https://github.com/InsaneFirebat/sm_disassembly/blob/main/src/bank_90.asm),
rotina `Handle_Samus_XExtraRunSpeed` e tabela `SamusXSpeedTable_Normal`.

O Power Beam não consome munição e mantém até três projéteis. Os raios encontrados se somam:
**carregado** (segure A por um segundo e solte: dano triplo; com ele, segurar não repete o tiro), **gelo** (congela o
inimigo, que vira um bloco onde a Samus pode pisar; o segundo golpe fatal o quebra) e **onda** (atravessa paredes).
Sua velocidade base é 4 px/tick na horizontal/vertical e cerca de 2,668 por eixo
diagonal, acelerando 1/16 por eixo ativo a cada tick, como nas tabelas originais.
Há colisão com paredes, rampas e tetos inclinados, descarte ao sair da tela e o som de tiro original.
Mísseis e super mísseis entram como armas selecionáveis pelo MODE (SELECT do SNES), com a arte original de 16×16
nas oito direções e paleta própria (a PAL3 do beam é trocada enquanto a arma está ativa). Um jogo novo
começa sem mísseis: eles vêm dos tanques. Um míssil abre porta azul, cinco (ou um super) abrem vermelha, e verde só aceita super. Uma porta vermelha ou verde já aberta fica azul e abre com qualquer tiro.
A troca de arma espera o projétil e o impacto saírem da tela para não misturar as paletas. Os mísseis deixam fumaça e
explodem. Inimigos mortos explodem e deixam energia, mísseis ou nada, com as chances do original.
Os efeitos sonoros do Super Metroid ficam em `res/sound/Sound-Effects/`; o tiro, o giro (em loop
enquanto a Samus gira) e o pouso já tocam. As músicas do Landing Site ("Arrival on Crateria")
e do título tocam como PCM em meia taxa ([ADR 0008](docs/adr/0008-musica-em-meia-taxa.md)), geradas por `scripts/convert_music.py` e
`scripts/build_title_music.py`. A de Brinstar toca no chip de som ([ADR 0022](docs/adr/0022-musica-no-chip-de-som.md), `scripts/build_fm_music.py`); a luta com o Bomb Torizo
e a caverna do elevador têm a sua gravação (`scripts/build_game_music.py`). Os sons dos inimigos vêm do programa de som do original (`scripts/build_original_sounds.py`).
Os inimigos das Crateria 2, 3 e 4 são os da ROM original, nas mesmas posições: três Wavers na Crateria 3; onze Zoomers, três
Skrees e dois Rippers na Crateria 4. O Zoomer percorre chão, paredes e teto; o Skree fica pendurado no teto, gira,
mergulha quando a Samus passa perto, enterra no chão e solta quatro fragmentos; o Ripper voa em altura fixa; o Waver voa em onda. A Crateria 2 é a
sala da bomba de força do original, com três Alcoons, que saltam de dentro dos pilares e cospem fogo. O Landing Site não tem inimigos, como no original.
Os poços das Crateria 6 e 7 têm Mellows, um Rio, dois Scisers e dois Kihunters, nas posições do original e com o
comportamento dele. A arte e os sons deles vêm da ROM original.
A Crateria 8 é um poço com água: dentro dela a Samus acelera, pula e cai devagar, solta bolhas e não usa o salto espacial nem o ataque giratório.
A Crateria 3 tem também quatro Yapping Maws, plantas presas ao teto e ao chão: elas agarram a Samus sem ferir e a soltam depois. Presa, ela só pode atirar.
O Landing Site e as Crateria 3 e 4 têm blocos que só uma bomba quebra; eles voltam quando a sala é carregada de novo.
A bola continua bola ao atravessar uma porta.
Quando a energia acaba, a sala escurece, a Samus pisca e a armadura se parte antes da tela de fim de jogo.
O sprite da Samus usa as poses originais do jogo (parada, andando, pulando, girando, agachando, em bola, mirando e atirando, cada uma com desenho próprio para a esquerda). Ver a etapa 3.2 em `docs/HISTORICO.md`.

O salto giratório só começa quando C é pressionado enquanto Samus já estava em
movimento (andando ou deslizando). Direcionar depois de um salto parado move no ar sem iniciar o giro.
Atirar no ar interrompe o giro e mostra a pose correspondente à direção do tiro.

Compilação com SGDK 2.11, Java e Python 3, a partir da raiz do projeto:

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe
```

A ROM final para jogar é `out/rom.bin`; a build também copia a ROM para `~/Downloads/MegaMetroid.bin`. Testes e variantes ficam em `~/Downloads/MegaMetroid-testes/`. A ROM com sufixo `-smoke` executa testes automaticamente. Os intermediários ficam em `out/`,
a pasta padrão do SGDK (a mesma do `make -f %GDK%\makefile.gen`, ver `docs/BUILD.md`), que não é versionada.
Para começar com a Morph Ball, as bombas e dez mísseis, gere a ROM de teste `~/Downloads/MegaMetroid-testes/MegaMetroid-com-itens.bin`:

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe -Define '-DMM_TEST_ITEMS=1' -Name com-itens
```

Para ver posição, velocidade, chão e tiles sob os pés na tela, gere a variante de
depuração. Ela vai para `tests/out/variant.bin` e não substitui a ROM padrão:

```powershell
./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe -Define '-DMM_DEBUG_OVERLAY=1'
```

O núcleo em `src/core` não depende do SGDK; `src/game.c` integra entrada,
renderização e áudio. Os projéteis usam um pool fixo, sem alocar durante o jogo.

<h3>✔️ To do</h3>

Next things i plan to make. <br><br>

- [x] Crateria first scenario
- [x] Sprite Animations
- [x] Platform Collisions
- [ ] Slopes Collisions

<h3>☕ Seja um dos contribuidores</h3>

Feel free to fork and contribute or just using for study this lil snippet code.
