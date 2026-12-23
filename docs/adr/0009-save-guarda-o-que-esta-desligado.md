# 0009. O save guarda o equipamento desligado (versão 2)

- Status: Aceito
- Data: 2026-12-23

## Contexto

A tela de equipamento permite desligar cada melhoria, como no original. O save da versão 1
([ADR 0003](0003-formato-do-save.md)) só guardava o que a Samus tem, e tudo voltaria ligado ao continuar.

## Decisão

- O progresso ganha uma palavra com as melhorias desligadas. Um item novo chega ligado.
- O save passa à versão 2: essa palavra fica depois do mapa e antes da soma de verificação, com 2 bytes a mais.
- O jogo continua lendo a versão 1, com tudo ligado. Só grava a versão 2.

## Alternativas

- Não guardar a escolha: mais simples, mas o jogador teria de desligar tudo de novo a cada partida.
- Usar bits livres de outro campo: não mudaria o tamanho, mas misturaria dois significados no mesmo número.
- Recusar a versão 1: apagaria o progresso de quem já joga.

## Consequências

- Uma ROM antiga não lê um save da versão 2 e trata a cópia como inválida.
- `mm_has` responde "tem e está ligado"; `mm_owned` responde só "tem". Um teste do núcleo cobre a leitura da versão 1.
