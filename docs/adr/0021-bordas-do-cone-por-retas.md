# 0021. As bordas do cone são retas somadas durante o jogo

- Status: Aceito
- Data: 2027-01-01

## Contexto

O recorte da luz na armadura ([ADR 0020](0020-luz-na-armadura.md)) precisa dos limites do cone em cada linha da tela.
Guardá-los prontos para 91 direções ocupava 39.348 bytes, e o cartucho tem pouco espaço livre (B63).

## Decisão

`eye_beam.bin` guarda 99 retas que saem do olho (início e passo em ponto fixo 16.16) e o arco do fim do cone. Cada
direção usa duas retas, e as vizinhas compartilham as mesmas. O jogo soma as retas para a RAM enquanto monta a próxima
direção, com o tempo que sobra depois dos tiles. A lista de peças de cada direção também é montada na RAM, a partir de
2 bytes por peça.

## Alternativas

- Limites prontos por direção: sem cálculo, mas com 39.348 bytes a mais.
- Uma coluna de 1 byte por linha para cada uma das 99 retas: sem soma, com cerca de 12 KB a mais.

## Consequências

O arquivo tem 78.894 bytes, contra 122.994. O jogo usa cerca de 1,4 KB a mais de RAM. O cone troca de desenho cerca de
10% menos vezes em movimento. A borda da luz na armadura pode diferir um pixel da borda do cone.
