# 0012. O save guarda a energia, a munição e o mapa de duas regiões (versão 3)

- Status: Aceito
- Data: 2026-12-27

## Contexto

O elevador da Crateria 18 abriu a primeira sala de Brinstar. Até aqui, o mapa, a exploração e o grafo de salas supunham
uma só região. Além disso, a versão 2 do save ([ADR 0009](0009-save-guarda-o-que-esta-desligado.md)) não guardava a
energia nem a munição do momento: ao continuar, tudo voltava cheio. No original, a estação de salvar não recarrega nada.

## Decisão

- O save passa à versão 3. Ela acrescenta a energia, os mísseis e os super mísseis do momento e 192 bytes com as telas
  visitadas de Brinstar. O registro tem 478 bytes e cabe nos 512 reservados a cada cópia.
- O jogo continua lendo as versões 1 e 2, com energia e munição cheias e Brinstar sem telas visitadas. Só grava a versão 3.
- Só a nave recarrega. A cápsula da Crateria 12 grava o que Samus tem.
- Cada sala do grafo (`rooms/world.json`) declara a sua região (`MM_MAP_*`). Exploração, minimapa e pausa usam a região da
  sala atual. Os contornos das duas regiões ficam em `rooms/area-maps.json`.
- Um elevador é um objeto da sala (`RoomElevator`), com o lugar da plataforma em repouso, o fim do trajeto e a sala de
  destino. No grafo ele é uma ligação como as outras; na sala, não é uma porta.

## Alternativas

- Manter a recarga na cápsula: não mudaria o save, mas tornaria o jogo mais fácil que o original.
- Tratar o elevador como uma porta no piso: a porta tem tampa, moldura e fechadura, e a viagem não tem nenhuma delas.
- Um campo de exploração só, com as regiões somadas: as grades se sobrepõem.

## Consequências

- Uma ROM antiga não lê um save da versão 3 e trata a cópia como inválida.
- Sobram 34 bytes por cópia. Outra região com 192 bytes não cabe: a próxima exige aumentar o espaço entre as cópias ou
  reduzir o que se guarda por região.
- O bit de "mapa revelado" ([ADR 0011](0011-mapa-de-crateria.md)) continua a valer só para Crateria. Brinstar não tem estação no porte.
