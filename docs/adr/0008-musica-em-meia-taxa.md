# 0008. Música em PCM a 6,65 kHz

- Status: Aceito
- Data: 2026-12-23

## Contexto

A ROM tem limite de 2 MB por causa do save ([ADR 0003](0003-formato-do-save.md)). A música tocava em PCM a 13,3 kHz, e a
única faixa ocupava 1,1 MB. A música do título, com 32,7 s, não cabia no espaço que restava.

## Decisão

- Toda música toca na meia taxa do XGM2 (6.650 amostras por segundo, 8 bits). Os efeitos sonoros continuam a 13,3 kHz.
- Os arquivos a 13,3 kHz ficam no repositório como matrizes. `scripts/convert_music.py --half` gera os que vão para a ROM.
- A música do título é gerada do estado do chip de som do original (`scripts/build_title_music.py`).

## Alternativas

- Só a introdução do Landing Site em meia taxa: caberia, mas sobrariam poucos KB para o resto da região.
- ROM acima de 2 MB: exige trocar de banco durante a gravação do save, com a música sendo lida pelo Z80.
- Cortar o trecho repetido da música do título: ela não se repete antes dos 32,7 s.

## Consequências

- A faixa do Landing Site caiu de 1,1 MB para 558 KB. Com a do título, a ROM fica menor do que antes.
- Nas duas partes da faixa do Landing Site, menos de 0,3% da energia ficava acima de 3,3 kHz. A repetição das amostras
  acrescenta um chiado calculado em cerca de −23 dB, acima de 6 kHz. Isso foi medido nos arquivos, não ouvido no console.
- Uma faixa com muito agudo (pratos, por exemplo) perde mais e precisa ser reavaliada.
