# 0020. A luz na armadura é um recorte dos tiles da pose

- Status: Aceito; a forma de guardar as bordas foi substituída por [0021](0021-bordas-do-cone-por-retas.md)
- Data: 2027-01-01

## Contexto

O olho da Brinstar 1 clareava a armadura inteira pela PAL2, mesmo com Samus parcialmente fora do cone. Os rostos da
sala usam a mesma paleta. As quatro paletas estão ocupadas e o VDP não soma amarelo à cena.

## Decisão

O gerador guarda em `eye_beam.bin` os limites horizontais do cone por linha em cada uma das 91 direções. Depois da
atualização dos sprites, o jogo recorta os tiles da pose atual no espaço temporário de DMA e troca os índices dentro
do cone por tons mais claros da própria PAL2. A direção usada é a que está visível, não a que está em montagem.
O cone do cenário ([ADR 0019](0019-luz-do-olho.md)) usa o tempo que sobra no quadro.

## Alternativas

- Clarear a PAL2 inteira, como antes: barato, mas ilumina a parte de Samus fora do cone.
- Modo shadow/highlight: clareia para branco e transforma as cores 14 e 15 da PAL3, usadas nos tiros, em operadores.
- Folha de poses iluminadas: o recorte depende do ângulo e da posição, e a segunda folha ocuparia mais cartucho.

## Consequências

O brilho da armadura é fixo e aproximado: não acompanha a pulsação do cone. O arquivo cresceu 41.784 bytes.
A folga mínima no teste do olho caiu de 26 para 11 linhas, e a simulação aleatória de Brinstar passou de zero para um
quadro perdido em 2.133. O desenho do cone pode levar mais de quatro quadros para trocar de direção.
A tabela de tons vale para a ordem de cores atual da PAL2. Ao mudar essa paleta, refaça a tabela no gerador e no teste.
