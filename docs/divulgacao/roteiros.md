# Divulgação — roteiros e postagens

Roteiros falados em inglês (como o canal). Notas em português.
Formato: vídeo longo de atualizações → cortes de 20–45 s para Shorts, TikTok e X.

## Já publicado

### Vídeo 1 — "I'm Porting Super Metroid to the Mega Drive (Wall Jump, Camera & More)"

- Vídeo: https://www.youtube.com/watch?v=EHHBxe-qnpw
- Shorts: btMtJfg0_fE, YIBCr7kxrC4, JhemaCMFOHY, y_cuO8tz_UY
- X: https://x.com/DougLopesReal/status/2111561883069116554

Roteiro (reconstituído a partir do resumo do vídeo):

| Tempo | Bloco | Conteúdo |
|---|---|---|
| 00:00 | Abertura | Retomei o porte depois de muito tempo; o desenvolvimento recente usa IA como apoio. |
| 00:14 | Corrida | Andar e correr com o botão mapeado (B no controle Xbox). |
| 00:33 | Tiro | Samus dispara projéteis. |
| 00:47 | Áudio | Música de fundo e sons de pulo, tiro e pouso. |
| 01:06 | Viradas | Sprites de virada para os dois lados; o braço muda conforme o lado do canhão. |
| 01:29 | Câmera | A câmera não mostra mais áreas fora do mapa no pulo alto. |
| 02:05 | Wall jump | Pulo na parede para alcançar plataformas altas. |

## Próximos vídeos

Conteúdo tirado do `CHANGELOG.md` e do `git log` desde 18/10/2026. Antes de gravar,
confirme na ROM atual (`out/rom.bin`) que cada cena funciona como descrito.

### Vídeo 5 — "Super Metroid on Mega Drive: Rain, Save Files & Every Power-Up"

Novidades de 22 e 23/12/2026. Duração prevista: cerca de 5 min. Cada bloco começa
com uma frase que funciona sozinha: o corte é o próprio bloco, sem regravar a voz.
Os tempos são estimativas; ajuste pela sua leitura.

Este vídeo não depende dos vídeos 2 a 4. Se eles não saíram, publique este primeiro.

#### Roteiro falado

**0. Gancho (0:00–0:15)** — Imagem: chuva e relâmpago, giro com Screw Attack,
Yapping Maw agarrando a Samus, tela de save. Um corte a cada 2 ou 3 s.

> This is Super Metroid running on a Mega Drive. Since the last video, it got rain,
> real enemies, bombs, beams, a map, and save files. Let me show you
> what's new.

**1. Chuva (0:15–0:50) — corte 5a** — Imagem: Samus parada na chuva, sobre a nave;
depois o antes e depois da chuva.

> The Mega Drive can't do this rain the way the Super Nintendo does.
> Super Metroid draws it on a third background layer. The Mega Drive only has two,
> and I'm already using both.
> So this rain is made of sprites. Thirty-five of them, falling six pixels per frame,
> with the pattern from the original game.
> In this video mode I get sixty-four sprites in total, so more than half of them
> are just weather.

**2. Céu (0:50–1:25) — corte 5b** — Imagem: subir o Landing Site pela parede; antes e
depois do céu; aproximação forte (4× ou mais) nos pontos alternados.

> My sky was wrong, and I didn't notice until I climbed to the top.
> The horizon was repeating, over and over. Now it follows the original, from the
> ground up to the clouds, with lightning.
> But there was one more problem: the Mega Drive only has eight levels of each color,
> so the sky had just three shades of gray.
> The fix is an old trick. Alternate the pixels of two colors, and your eye blends
> them. Three shades became seven, from the same palette.

**3. Bombas e passagem secreta (1:25–1:55) — corte 5c** — Imagem: pegar as bombas;
voltar à torre do Landing Site; bomba, blocos quebrando, passagem.

> You can't walk through here. Not until you find the bombs.
> They're in a cave to the west. Roll into a ball, drop one, and after a second
> it goes off, and even throws the ball into the air.
> Back at the Landing Site, those same bombs open the way under the tower.
> Just like in the original.

**4. Inimigos (1:55–2:40) — corte 5d** — Imagem: um inimigo por vez, com o nome na
tela. A Yapping Maw fica por último.

> I had the wrong monsters in these caves. So I went back to the original game, and
> now every enemy is the right one, in the right place.
> Zoomers crawl on floors, walls and ceilings.
> Skrees hang there, and dive when you get close.
> Rippers just fly, back and forth.
> Wavers move in waves.
> Alcoons jump out of the ground and spit fire.
> And this plant is a Yapping Maw. It doesn't hurt you. It just grabs you and
> pulls you in.

**5. Melhorias (2:40–3:45) — cortes 5e e 5f** — Imagem: coletar um item e usá-lo em
seguida, na ordem da sala. Nome do item na tela.

> This room has almost every power-up in the port. They don't belong here. I put them
> together so I can test them.
> High Jump. Varia Suit: Samus turns orange and takes half the damage.
> Charge Beam: hold for one second, and it does triple damage.
> Ice Beam: freeze an enemy, and use it as a platform.
> And the Wave Beam goes straight through walls.

> *(início do corte 5f)* Then it gets fun. Space Jump: press jump again while you
> fall, and you never have to land.
> Add the Screw Attack, and anything you touch is gone.
> On a Mega Drive.

**6. Mapa e save (3:45–4:15) — corte 5g** — Imagem: canto do mini-mapa ampliado;
entrar na nave; salvar; reiniciar; CONTINUAR.

> You can finally turn the console off.
> Press down on the ship: it refills your energy and missiles, and saves your game to
> the cartridge's battery memory. Then pick "continue" on the title screen.
> And the map in the corner fills in as you explore.

**7. O que falta (4:15–4:50)** — Imagem: jogo corrido, sem cortes rápidos.

> It's not finished. There are no Power Bombs, no bosses, and only four rooms to
> explore. The game still drops a few frames in the busiest fights. And so far I've
> only tested it in an emulator, not on a real console.
> This is an unofficial fan port, written in C with SGDK, and I use AI to help me
> build it.
> Next up is the rest of Crateria. What should I bring over first? Tell me in
> the comments, and subscribe if you want to see it.

#### Gravação, nesta ordem

Comece em NOVO JOGO: os itens ficam com a Samus, e as cenas sem eles não podem ser
refeitas no mesmo jogo. Grave pelo menos 3 s parados antes e depois de cada ação.

| # | Onde | O que gravar | Bloco |
|---|---|---|---|
| 1 | Título | Tela de título e NOVO JOGO | 6 |
| 2 | Sobre a nave | 2 min sem mexer: chuva e relâmpagos | 0, 1, 2 |
| 3 | Landing Site | Subir até o alto, devagar, para mostrar o céu inteiro | 2 |
| 4 | Torre do Landing Site | Chegar à passagem fechada | 3 |
| 5 | Porta oeste de cima | Wavers e Yapping Maws; deixe uma delas agarrar a Samus | 0, 4 |
| 6 | Porta oeste de baixo | Pegar as bombas, perto da entrada; Zoomers, Skrees e Rippers | 3, 4 |
| 7 | Torre do Landing Site | Virar bola (↓ duas vezes), soltar bomba (A) e passar | 3 |
| 8 | Porta leste de cima | Alcoons, antes de pegar os itens | 4 |
| 9 | Mesma sala | Um item por vez, usado logo após a coleta: salto alto, Varia, carregado, gelo, onda, salto espacial, ataque giratório | 5 |
| 10 | Landing Site | Salto espacial repetido (C na queda do giro) e ataque giratório contra blocos | 0, 5 |
| 11 | Escotilha da nave | ↓ para salvar; reiniciar; CONTINUAR | 6 |

Antes de gravar, confira:

- A `out/rom.bin` é a mais recente e cada cena funciona como o texto descreve. Se
  não funcionar, corte a frase; não a adapte de memória.
- O emulador guarda o arquivo de save ao reiniciar. Teste isso antes da cena 11.
- Grave o jogo sem filtro de imagem. Grave a voz separada, para reaproveitá-la nos cortes.

#### Imagens de antes e depois

Em `docs/divulgacao/video-5/`, sem legendas nem moldura, com 1024×896 px (4×). Cada par é
`<nome>-antes.png` e `<nome>-depois.png`; `indice.png` mostra todos e as imagens únicas. Ao ampliar, use só
múltiplos inteiros e o filtro "vizinho mais próximo"; qualquer outro borra os pontos do céu.

| Bloco | Nome | O que mostra |
|---|---|---|
| 1 | `1-chuva-nave`, `1-chuva-chao` | Sem chuva → com chuva |
| 2 | `2-horizonte-repetido` | O chão repetido no alto do céu → o céu certo |
| 2 | `2-tons-nave`, `2-tons-alto` | 3 tons → 7 tons; o do alto tem mais contraste |
| 2 | `2-tons-zoom` | O mesmo céu ampliado 16×, para mostrar os pontos alternados |
| 2 | `2-relampago` (só uma) | O relâmpago |
| 3 | `3-passagem` | Passagem fechada → primeiro bloco quebrado |
| 3 | `3-bomba-1-solta`, `3-bomba-2-explosao` (só uma cada) | Os passos entre as duas |
| 4 | `4-skree`, `4-zoomers`, `4-zoomers-ripper`, `4-waver`, `4-yapping-maw` | Cavernas com o inimigo certo e o fundo novo |
| 4, 5 | `4-alcoon`, `5-sala-melhorias` | Sala inventada → sala do original |
| 5 | `5-raio-carregado`, `5-raio-gelo`, `5-raio-onda` | Tiro comum → cada raio |
| 5 | `5-salto-espacial`, `5-ataque-giratorio`, `5-varia` | Giro e traje comuns → com a melhoria |
| 6 | `6-mini-mapa` | Barra sem mapa → com mapa |
| 6 | `6-salvar` | Antes de salvar → "Jogo salvo" |
| 6 | `6-titulo`, `6-pausa-mapa`, `6-pausa-equipamento` (só uma cada) | Telas novas, que não têm "antes" |
| 6 | `6-morte` (só uma) | A armadura da Samus se partindo |
| 6 | `6-fim-de-jogo` (só uma) | Tela de fim de jogo |

O "antes" vem da versão antiga do jogo, na mesma posição. São estados da versão atual, e não
versões antigas: `3-passagem` e `6-salvar`. Nos pares 1 e 5, o céu ou a caverna
também mudaram: não diga que só o item do bloco é novo. Se a cor do céu mudar, refaça os
"depois" do Landing Site.

#### Cortes verticais

Formato 1080×1920: jogo no centro, na largura toda e sem cortar as laterais; frase de
abertura em cima; legenda embaixo, longe dos botões do aplicativo. A frase
de abertura aparece já no primeiro quadro, sem logotipo nem vinheta.

| Corte | Bloco | Texto na tela no primeiro quadro | Título | Duração |
|---|---|---|---|---|
| 5a | 1 | This rain shouldn't work on a Mega Drive | Faking Super Metroid's rain on a Mega Drive | ~30 s |
| 5b | 2 | 3 grays → 7 grays. Same palette. | The trick that gave my Mega Drive sky more colors | ~35 s |
| 5c | 3 | You need bombs to get past this | Bombs work in my Super Metroid Mega Drive port | ~25 s |
| 5d | 4 | Wait for the last one | 6 Super Metroid enemies on a Mega Drive | ~40 s |
| 5e | 5, 1ª parte | Every power-up in one room | Super Metroid's power-ups on a Mega Drive | ~30 s |
| 5f | 5, 2ª parte | Space Jump + Screw Attack | Screw Attack on a Mega Drive | ~20 s |
| 5g | 6 | You can turn it off now | Save files in my Mega Drive Metroid port | ~20 s |

- **5f** pede um final igual ao começo: termine no meio de um giro e emende com o
  primeiro quadro, para repetir sem emenda visível.
- **5a** e **5b** dependem de comparação: mostre o "antes" por no máximo 3 s.
- Encerre cada corte com "Full video on my channel" na tela, sem falar.

Legenda (troque a primeira linha em cada corte):

> 35 sprites, just for the rain. 🌧️
> Super Metroid on the Mega Drive: an unofficial fan port in C with SGDK, made with
> AI assistance. Full video on my channel.
> #MegaDrive #Genesis #SGDK #homebrew #SuperMetroid

Primeiras linhas dos outros cortes:

- **5b** "Only 8 levels per color channel, so I had to cheat."
- **5c** "No bombs, no way through."
- **5d** "The last one just wants a hug."
- **5e** "They don't belong in this room. It's my test lab."
- **5f** "Who needs the ground?"
- **5g** "Battery save, like a real cartridge."

#### Ordem de postagem

| Dia | Postagem |
|---|---|
| D0 | Vídeo longo e **5f** (o mais visual) |
| D1 | **5a** |
| D2 | **5d** |
| D3 | **5b**; também serve às comunidades técnicas |
| D4 | **5e** |
| D5 | **5c** |
| D6 | **5g** |

#### O que não dizer

- Que o jogo está completo, que é igual ao original ou que roda em console real.
- Que as melhorias estão no lugar certo: a sala é provisória.
- Que as cores e os sons do gelo e da onda são os originais: são do porte.
- Não deixe link nem oferta da ROM, inclusive em resposta a comentários.

### Vídeo 2 — "Super Metroid on Mega Drive: Real Physics, Doors & Missiles"

Tema: deixar de "parecer" Super Metroid e passar a "se mover" como ele.

1. **Gancho (0–10 s)** — Lado a lado SNES × Mega Drive no mesmo pulo.
   "Last time Samus could run, shoot and wall jump. This time I made her move
   like the original — frame by frame."
2. **Física medida (≈60 s)** — "I recorded the original game's jump, gravity and
   running speeds and used those numbers on the Mega Drive. Jumping on slopes now
   keeps your speed, and crouch, morph ball and landings line up with the original.
   Each pose also uses the original hitbox size."
   Mostre: pulo, rampa, agachar → bola com dois toques para baixo.
3. **Power Beam (≈30 s)** — "The beam now has the original speed and
   acceleration, and the shots have impact animations."
4. **Mira em seis botões (≈30 s)** — "With a six-button pad you can aim
   diagonally, standing or crouched — like the shoulder buttons on the SNES."
5. **Landing Site (≈40 s)** — nave, arte do Landing Site, portas.
6. **Portas e transição de sala (≈60 s)** — "Shoot the door, it opens with the
   original animation timing, and only then can Samus go through. The screen
   fades and the next room loads, using a map of Crateria's rooms. Rooms that
   don't fit in video memory are refused at build time instead of crashing."
7. **Mísseis e super mísseis (≈40 s)** — troca de arma, som de troca.
8. **Fecho** — "Next: enemies. Subscribe to follow the port."

Cortes:
- **2a** "I measured Super Metroid's jump frame by frame" (comparação lado a lado).
- **2b** "Doors on the Mega Drive" — atirar, abrir, transição.
- **2c** "Missiles on a Mega Drive" — troca e disparo.
- **2d** "Diagonal aim with a 6-button pad".

### Vídeo 3 — "Super Metroid on Mega Drive: Enemies, Energy & HUD"

> Desatualizado: o Geemer saiu das salas e o Vídeo 5 já apresenta os inimigos atuais.
> Se for gravar este, aproveite só o HUD, a energia e o moonwalk.

1. **Gancho** — Samus leva dano de um Geemer e pisca.
   "Crateria isn't empty anymore."
2. **HUD (≈30 s)** — "The status bar shows energy, missiles and super missiles."
3. **Energia e dano (≈30 s)** — dano, invulnerabilidade com piscar.
4. **Inimigos (≈90 s)** — um por vez, com o comportamento:
   - Zoomer e Geemer: andam pelas bordas das plataformas.
   - Skree: espera no teto e mergulha.
   - Ripper: voa em linha e é imune ao tiro normal (confirme antes de dizer).
   "All enemies share one fixed pool in memory — no dynamic allocation."
5. **Polimento de animação (≈40 s)** — wall jump sincronizado com o original,
   pouso atirando, moonwalk.
6. **Fecho** — próximo passo do `docs/PLANO.md`.

Cortes:
- **3a** "4 enemies in 60 seconds".
- **3b** "Moonwalk on the Mega Drive" (curto, bom para loop).
- **3c** "The HUD, tile by tile".

### Vídeo 4 (técnico) — "Why the Mega Drive dropped frames when Samus shot"

Bom para a comunidade de homebrew/SGDK.

1. **Gancho** — "Shooting while spin-jumping made the game drop frames. The cause
   was division."
2. **Problema** — "The 68000 has no fast 32-bit divide. Each shot traced the
   cannon with two multiplications and two divisions per step — about 150 of the
   frame's scanlines in one shot."
3. **Medição** — "I time code with the VDP's line counter and count missed
   VBlanks in BlastEm over 300 frames."
4. **Correção** — "Now the trace is incremental, with no division: ~150 → ~35
   lines. The HUD only redraws when its values change."
5. **Resultado** — Landing Site 30 → 2 missed frames, Crateria 16 → 0.
   "Measured in BlastEm NTSC, not yet on real hardware." (manter esta ressalva)
6. **Fecho** — "Dev tips for SGDK in the description."

Cortes:
- **4a** "The Mega Drive hates division" (30 s).
- **4b** "How I measure lag on a Mega Drive".

## Texto base para posts

X / legenda (ajuste por corte):

> Super Metroid on the Mega Drive — [feature]. Fan port in C with SGDK, physics
> measured from the original. Full video: [link]
> #MegaDrive #Genesis #SGDK #homebrew #SuperMetroid

Cuidados:
- Não divulgue nem envie a ROM: o porte usa recursos extraídos do jogo original.
  Mostre só vídeo.
- Mantenha a menção ao uso de IA; parte da comunidade valoriza a transparência.
- Use "fan port" / "porte não oficial".

## Onde divulgar

- YouTube (vídeo + Shorts), TikTok, X: um corte por dia, com link do vídeo longo.
- Reddit: r/SEGAGENESIS, r/megadrive, r/retrogaming, r/Metroid. Leia as regras de
  cada um sobre autopromoção e fan games antes de postar; um post por vídeo longo.
- Discord do SGDK e fórum SpritesMind: o Vídeo 4 (técnico) é o mais adequado.
- Bluesky e Mastodon (hashtags #SGDK #MegaDrive), onde há devs de homebrew.

## Agenda sugerida (por vídeo)

| Dia | Postagem |
|---|---|
| D0 | Vídeo longo no YouTube + post no X com o melhor corte |
| D1–D4 | Um corte por dia em Shorts, TikTok e X |
| D2 | Reddit (um subreddit por dia, sem repetir o mesmo texto) |
| D5 | Comunidades técnicas (se houver conteúdo técnico) |
