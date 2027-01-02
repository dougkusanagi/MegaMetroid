# 0022. Músicas calmas no chip de som

- Status: Aceito
- Data: 2027-01-01

## Contexto

As músicas em PCM ocupavam 1,94 MB, mais da metade da ROM em uso. Cada região nova com uma faixa dessas gasta perto de 550 KB, e a
ROM para em 4 MB ([ADR 0016](0016-rom-de-ate-4-mb-com-o-save-por-cima.md)).

## Decisão

- Uma música pode tocar como sequência no YM2612, pelo XGM2, em vez de gravação. A primeira é a de Brinstar.
- `scripts/build_fm_music.py` lê as notas da sequência original, mede no som dela o nível de cada parcial e dá uma senoide a cada uma.
- A troca é feita faixa a faixa, e cada uma só entra depois que o usuário ouve e aprova. As outras seguem em PCM, conforme o
  [ADR 0008](0008-musica-em-meia-taxa.md).
- Os efeitos sonoros continuam em PCM: o XGM2 não toca efeitos pelo FM nem pelo PSG.

## Alternativas

- Manter tudo em PCM: o cartucho não comporta as regiões que faltam.
- Gravações com taxa menor ou compactadas: o XGM2 só tem 13,3 e 6,65 kHz e não descompacta amostras.
- Cartucho acima de 4 MB: exige troca de banco, com a música sendo lida pelo Z80.

## Consequências

- A faixa de Brinstar cai de 575.744 para 53.248 bytes.
- Cada canal do chip sai em 9 bits, e sons fracos viram chiado. Por isso a faixa toca cerca de 9 dB mais alta do que a gravação, com os
  trechos baixos elevados. O ruído medido fica abaixo do da gravação; o timbre é próximo, não igual.
- O canal PCM 1 fica livre enquanto uma faixa dessas toca.
- O método serve a faixas de poucas vozes. As densas ainda não foram avaliadas.
