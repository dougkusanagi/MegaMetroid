# 0011. Acesso ao mapa de Crateria

- Status: Aceito
- Data: 2026-12-26

## Contexto

O terminal revela áreas que Samus ainda não visitou. Preencher os bits de exploração eliminaria essa distinção. Acrescentar um campo ao save exigiria outra versão e leitura dos registros anteriores.

## Decisão

Reservar o bit 15 do campo de 16 bits de habilidades para o mapa de Crateria. O jogo grava esse campo desde a primeira versão. A estação ativa o bit e a nave salva o progresso. As células visitadas continuam no campo de exploração.

## Consequências

Os registros antigos do jogo têm esse bit livre e continuam válidos. O tamanho, a soma de verificação e as posições das duas cópias permanecem iguais. O índice 15 fica reservado e não pode identificar uma melhoria equipável. Esta decisão cobre somente Crateria.
