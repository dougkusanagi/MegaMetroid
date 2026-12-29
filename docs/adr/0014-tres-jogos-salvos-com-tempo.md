# 0014. Três jogos salvos, com o tempo de jogo (versão 4 do save)

- Status: Aceito
- Data: 2026-12-29

## Contexto

O original abre na tela SAMUS DATA, com três jogos, a energia e o tempo de cada um. O porte tinha um só jogo salvo
([ADR 0003](0003-formato-do-save.md)) e escolhia entre CONTINUAR e NOVO JOGO no título. O save não guardava o tempo.

## Decisão

- A memória de bateria guarda três jogos, a 1.024 bytes um do outro. Cada um mantém as duas cópias de 512 bytes das
  versões anteriores.
- O primeiro jogo (SAMUS A) fica onde as ROMs antigas gravavam. O save que o jogador já tem aparece ali.
- O registro passa à versão 4, com 4 bytes para os segundos jogados: 482 bytes dos 512 de cada cópia. As versões 1 a 3
  continuam a ser lidas, com o tempo em zero. O jogo só grava a versão 4.
- Apagar invalida as duas cópias. Copiar grava com a mesma conferência de um save comum. As duas ações pedem confirmação,
  e a resposta já marcada é NÃO.

## Alternativas

- Manter um jogo e só trocar o desenho da tela: a tela mostraria dois lugares que não funcionam.
- Guardar um índice com o resumo dos três jogos: mais rápido de ler, mas poderia discordar dos saves.

## Consequências

- Uma ROM antiga trata um save da versão 4 como inexistente.
- Os três jogos ocupam 3 KB. Sobram 30 bytes por cópia; outra região com 192 bytes continua sem caber
  ([ADR 0012](0012-save-com-energia-e-duas-regioes.md)). Aumentar a cópia agora também desloca o segundo e o terceiro jogo.
