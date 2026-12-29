# 0013. O chefe é uma lista de sprites de hardware com as partes fixas na VRAM

- Status: Aceito
- Data: 2026-12-28

## Contexto

O Bomb Torizo da Crateria 15 (`9804`) ocupa cerca de 100 × 100 px e troca de desenho a cada poucos ticks. As quatro
paletas já têm dono (`MEMORY.md`), o quadro tem 64 sprites em H32 e a ROM está perto do limite de 2 MB (B40).

## Decisão

- As partes do chefe (480 tiles) são carregadas uma vez, com a sala, no fim da área de tiles dela. Cada desenho é uma lista
  dessas partes, como no original. Nada vai para a VRAM a cada desenho, salvo os poucos tiles do olho, da barriga e da cabeça.
- `render_torizo` acrescenta esses sprites à tabela depois dos do motor. Samus, tiros e explosões ficam na frente.
- `scripts/build_torizo.py` lê os desenhos, os tempos e as listas de instruções da ROM original e gera
  `src/core/torizo_data.c`. O comportamento fica em `src/core/torizo.c`, testado no host.
- Só as listas viradas para a esquerda são guardadas. A direita é o espelho.
- O corpo usa a PAL0: quatro entradas livres nesta sala (5, 6, 7 e 9) e as que não mudam. Os projéteis usam a PAL2, da Samus.
- Enquanto a porta está trancada, as entradas 9 a 11 da PAL1 ficam cinza.

## Alternativas

- Um sprite do SGDK por desenho: cada desenho novo exigiria enviar centenas de tiles durante o jogo e repetiria partes na ROM.
- Desenhar o chefe num plano: os dois planos já são o cenário e o fundo da sala.
- Trocar a paleta inteira da sala na luta: mudaria também as cores do cenário e da barra.

## Consequências

- O clarão do dano e o escurecimento mudam só as quatro entradas próprias; o resto do corpo mantém a cor.
- Uma sala com esse chefe tem 480 tiles a menos para o cenário.
- Os sprites do chefe não passam pelo motor do SGDK. Um chefe novo pode usar a mesma forma, mas a tabela conta no limite de
  64 por quadro e 16 por linha: nas linhas cheias, some a parte mais distante do corpo.
