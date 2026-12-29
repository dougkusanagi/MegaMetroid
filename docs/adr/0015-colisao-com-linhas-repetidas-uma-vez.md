# 0015. A colisão das salas guarda uma vez as linhas repetidas

- Status: Aceito
- Data: 2026-12-29

## Contexto

A ROM está perto do limite de 2 MB do save ([ADR 0003](0003-formato-do-save.md)). Com os menus novos, a ROM de teste passou
desse limite. As grades de colisão, com um byte por tile de 8 px, ocupavam 190.656 bytes, e muitas linhas são iguais ou são
pedaços de outras.

## Decisão

- `scripts/export_rooms.py` grava cada linha diferente uma vez e aproveita o trecho em que uma linha termina como a outra
  começa. Uma tabela por sala (`map_rows`) diz onde cada linha começa.
- `MmWorld` ganha `row_at`, obrigatório: o tile `(x, y)` é `tiles[row_at[y] + x]`. As grades e as tabelas ocupam 86.189 bytes.

## Alternativas

- Comprimir por repetição (RLE): economiza mais, mas a leitura de um tile deixa de ser direta, e a colisão roda dezenas de
  vezes por quadro.
- Blocos de 16 px, como no original: as portas e as tampas do porte usam a grade de 8 px.
- Descompactar a sala na RAM: a maior grade não cabe na heap livre.

## Consequências

- A leitura troca uma multiplicação por uma consulta à tabela. A menor folga do quadro mais pesado foi de 6 para 7 linhas.
- As linhas de uma sala deixam de estar em sequência na memória. Quem percorre a grade precisa usar `row_at`.
- Os testes que inventam uma sala precisam de uma tabela de linhas.
