# 0010. A água fica no fundo e na paleta

- Status: Aceito
- Data: 2026-12-24

## Contexto

No original, a água é uma terceira camada de tiles, somada às cores do cenário e do fundo. O Mega Drive tem só duas
camadas e não soma cores. A Crateria 8 (`95FF`) é a primeira sala com líquido, e outras áreas também têm água, lava e
ácido.

## Decisão

- O mapa Tiled ganha a propriedade `water`: a primeira linha de pixels sob a água. `room_def.water` leva esse valor ao
  desenho e à física (`MmWorld.water`). Zero é uma sala seca.
- O desenho da água vai no fundo da sala. `scripts/build_cave_art.py` soma o padrão da ROM às cores da caverna e guarda
  o resultado, da altura da sala, na PAL1. A rolagem é por linha: a caverna anda a 3/4 da câmera e a água acompanha a
  sala, com a corrente e a ondulação do original.
- Sob a superfície, o preto e o tom mais escuro da rocha ficam transparentes, e a água aparece por eles.
- O resto do cenário muda de cor na linha da superfície: uma interrupção de linha troca a PAL0 pela versão com o tom da
  água. `src/water.c` cuida dessa troca e dos fades enquanto ela está ativa.
- A física usa constantes próprias, medidas no original (`docs/FISICA.md`).

## Alternativas

- Desenhar a água como tiles do cenário: perderia o movimento e cobriria a Samus ou a rocha.
- Usar o modo sombra do VDP: escurece as cores, mas não dá o tom azul.
- Cobrir a tela com sprites, como a chuva: passaria do limite de sprites por linha.

## Consequências

- As linhas claras da água não passam por cima da rocha e do pilar, que só mudam de tom.
- A sala usa a interrupção de linha e gasta cerca de três linhas de CPU por quadro com ela. Outro efeito que precise
  dessa interrupção terá de dividir o uso.
- O nível é fixo. Uma água que sobe ou desce exigirá outro modo de desenhar o fundo.
- A PAL1 de uma sala com água precisa de quatro entradas para as somas. Na `95FF` não há inimigos que as disputem.
- A versão clara da PAL0 é calculada pelo jogo, igual para toda sala. Lava e ácido precisarão de outro tom.
