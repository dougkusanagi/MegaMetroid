# 0019. O cone do olho compartilha máscaras e trechos da sala

- Status: Aceito
- Data: 2027-01-01

## Contexto

O VDP não soma amarelo à cena. O olho é fixo e a câmera fica em Y = 512 no corredor inferior da Brinstar 1.
O fundo anda a três quartos da velocidade da câmera. Uma mesma direção de mira ocorre em várias posições da câmera.

## Decisão

O gerador guarda em `eye_beam.bin` os recortes de 91 direções, as rochas e oito deslocamentos horizontais de cada
trecho distinto do fundo. O jogo escolhe o deslocamento da câmera no início de cada desenho, monta os tiles
no espaço temporário de DMA do SGDK e troca o banco de VRAM quando termina.

## Alternativas

- Os 46 desenhos completos anteriores associavam uma posição de câmera a cada direção. O fundo saltava durante o pulo.
- Recalcular os pixels pelos mapas a cada desenho excedeu a folga do 68000 no BlastEm.

## Consequências

O jogo usa mais CPU para economizar ROM e VRAM. A câmera e a mira podem avançar enquanto o próximo desenho fica pronto.
O formato interno depende de `AnimationFrame` e `FrameVDPSprite` do SGDK 2.11, com envio manual de tiles.
Ao mudar o SGDK, o enquadramento da sala ou a velocidade do fundo, confira o gerador, o leitor e a captura do pulo.
