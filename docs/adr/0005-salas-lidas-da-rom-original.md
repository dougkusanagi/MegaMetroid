# 0005. As salas novas são lidas da ROM original, não de mapas em imagem

- Status: Aceito
- Data: 2026-12-23

## Contexto

As Crateria 3 e 4 foram recortadas de um mapa salvo em imagem, com a colisão deduzida dos pixels. A Crateria 2 usava uma
sala de outra região. O [ADR 0004](0004-rom-original-como-referencia.md) já adotou a ROM original como fonte dos inimigos
e dos fundos. Ela também guarda os blocos de cada sala, com o tipo e a inclinação de cada um.

## Decisão

- `scripts/extract_original_art.py` monta a arte da sala e uma máscara do que é sólido, com as rampas. As duas imagens
  são versionadas, e compilar o jogo não exige a ROM.
- `scripts/build_original_rooms.py` gera a arte na PAL0 e a camada de colisão do mapa do Tiled. A colisão continua em
  tiles de 8×8 com rampas de 45°: um tile é sólido quando mais de 60% dele é sólido.
- A Crateria 2 (`93AA`) é a primeira sala feita assim. As próximas seguem o mesmo caminho.

## Alternativas

- Continuar com o mapa em imagem: não diz o que é sólido nem quais blocos quebram, e exige ajuste manual.
- Usar os blocos de 16×16 e as inclinações do original na colisão do jogo: seria mais fiel nas rampas suaves, mas
  troca a física já medida e testada. Fica em aberto para quando uma sala precisar.

## Consequências

- As rampas de 45° ficam exatas. As mais suaves viram degraus com rampas curtas.
- Tetos inclinados não têm rampa: o tile meio cheio fica aberto.
- O extrator ainda não trata salas com mais de um estado, blocos de extensão nem camada de fundo própria; ele para com
  erro nesses casos.
- As Crateria 3 e 4 seguem com a arte e a colisão do mapa em imagem até serem refeitas.
