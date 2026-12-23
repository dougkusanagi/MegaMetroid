# 0004. A ROM original é a referência de inimigos e fundos, e cada caverna tem sua PAL1

- Status: Aceito
- Data: 2026-12-23

## Contexto

Os inimigos das primeiras salas foram escolhidos e posicionados sem consultar o original, e o fundo das cavernas era
uma arte recolorida. No playtest de 2026-12-23, o usuário apontou o monstro errado no teto, a falta de inimigos e o
fundo cinza, e pediu mais fidelidade. A ROM original lida na máquina de desenvolvimento responde às três questões.
Todas as salas repetiam a PAL1 do Landing Site, porque as portas e os inimigos eram desenhados com ela.

## Decisão

- População, posição, orientação e direção dos inimigos vêm dos dados da sala na ROM original. Uma sala sem inimigos no
  original fica sem inimigos.
- Os quadros dos inimigos e os fundos das cavernas são montados a partir da ROM por
  `scripts/extract_original_art.py`. As saídas são versionadas: compilar o jogo não exige a ROM, que não é
  distribuída.
- O comportamento segue o disassembly público. Quando um valor não foi medido no emulador, o código diz isso.
- Cada caverna tem sua PAL1. As entradas 0, 1, 3 e 9 a 14 são fixas, porque as portas as usam; 2, 4, 5, 6, 7, 8 e 15
  pertencem à sala e são gastas nos inimigos dela. `scripts/build_cave_art.py` guarda essas escolhas.
- O mapa do Tiled ganhou as propriedades `back` e `direction` nos inimigos, com os números do original.
- Só os inimigos na tela têm sprite.

## Alternativas

- Manter a PAL1 única: as salas dividiriam as cores, mas o Skree perderia o verde e o rosa, e o fundo, o azul-petróleo.
- Usar as folhas de `enemies-original-sgdk`: as cores são as mesmas, mas falta a posição de cada quadro em relação ao
  inimigo, e uma delas já tinha sido confundida com a do Skree.
- Um sprite por inimigo durante toda a sala, como antes: os 16 inimigos da `92FD` não cabem na VRAM de sprites.

## Consequências

- Um inimigo só pode aparecer numa sala cuja PAL1 tenha as cores dele. Uma sala nova precisa de uma paleta em
  `build_cave_art.py`.
- A paleta do raio de gelo espelha a PAL1 do Landing Site; nas cavernas o congelado sai azul, com tons aproximados.
- O marrom do Ripper não coube na paleta da `92FD` e sai rosado.
