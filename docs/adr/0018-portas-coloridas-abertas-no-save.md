# 0018. O save guarda as portas coloridas já abertas (versão 5)

- Status: Aceito
- Data: 2026-12-31

## Contexto

No original, uma porta vermelha, verde ou amarela vira azul depois de aberta, e o save guarda isso. No porte, ela pedia
os cinco mísseis a cada visita e tinha o desenho da porta azul.

## Decisão

- `MmProgress` ganha um campo de 16 bits, um por porta colorida. O número de cada porta está em `coloured_doors`
  (`src/game.c`) e nunca é reutilizado nem reordenado, como o dos itens ([ADR 0002](0002-itens-com-numero-fixo.md)).
- O bit liga no tiro que abre a porta. Ele só vai para a memória de bateria quando Samus salva.
- O registro passa à versão 5, com 2 bytes a mais: 484 dos 512 de cada cópia. As versões 1 a 4 continuam a ser lidas, com
  todas as portas coloridas fechadas. O jogo só grava a versão 5.

## Alternativas

- Usar bits livres do campo de itens coletados: não mudaria o save, mas misturaria dois significados num campo de 32 bits
  que os itens do jogo inteiro vão ocupar.
- Um bit para cada porta do jogo, como no original: não exige a tabela, mas gasta 32 bytes, e sobram 28.

## Consequências

- Uma ROM antiga trata um save da versão 5 como inexistente.
- Quem já abriu a porta vermelha num save antigo precisa abri-la mais uma vez.
- Cabem 16 portas coloridas. O porte tem duas.
