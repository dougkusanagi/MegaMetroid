# 0007. Tetos inclinados são tipos de tile da colisão

- Status: Aceito
- Data: 2026-12-23

## Contexto

A colisão só tinha rampas de chão. Os tetos inclinados eram degraus de 8 px (Landing Site, Crateria 3 e 4) ou ficavam
abertos (Crateria 2). Nas quatro salas, todos os tetos inclinados da ROM são diagonais de 45°, que cabem exatamente em
tiles de 8×8. O [ADR 0005](0005-salas-lidas-da-rom-original.md) deixava os tetos sem rampa.

## Decisão

- Dois valores novos na grade: 4 (o teto desce para a direita) e 5 (desce para a esquerda). Os blocos quebráveis passam a
  começar em 6 (`MM_TILE_BLOCK`).
- As posições vêm da ROM (`original-ceilings-<sala>.png`, por `scripts/ceilings.py`), inclusive nas salas cuja colisão
  sai de um mapa em imagem.
- No ar, a diagonal empurra o corpo para baixo e mantém a velocidade lateral. Numa subida, ela para o corpo. É a regra do
  original, lida no disassembly público (`$94:86FE` e `$94:87F4`).
- Os rastejantes seguem o teto inclinado como seguem as rampas, a 3/4 da velocidade.

## Alternativas

- Blocos de 16×16 com a tabela de inclinações do original: cobre as inclinações suaves, mas troca a física já medida.
- Abrir os tiles pela metade: a Samus entraria na rocha.

## Consequências

- Quem toca a diagonal é o canto da caixa, como nas rampas do porte. No original é o centro da Samus; a diferença é de até
  5 px.
- Uma sala com teto de outra inclinação para o extrator com um erro, em vez de ficar errada.
- Os jogos salvos não mudam: a grade não é gravada.
