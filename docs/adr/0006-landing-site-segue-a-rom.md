# 0006. O Landing Site segue a ROM: céu inteiro, nave sólida e blocos de bomba

- Status: Aceito
- Data: 2026-12-23

## Contexto

O céu do Landing Site vinha de uma captura da memória de vídeo do original, com 512 px de altura, repetida na vertical.
O original guarda nela só duas telas por vez e troca as linhas enquanto a câmera anda; o céu tem cinco telas. Com a
repetição, o horizonte aparecia no alto da sala. Uma medição de outubro, com a câmera forçada para o alto, mostrava essa
repetição porque as linhas não tinham sido trocadas, e foi lida como comportamento do original.

A comparação da colisão com os blocos da ROM mostrou outras diferenças: a nave não era sólida, o teto do poço era
aberto e os vinte blocos de bomba não existiam. Quem jogava passava andando por baixo da torre.

## Decisão

- O céu vem dos cinco mapas de tiles da ROM. O jogo troca só as linhas que entram na tela e desloca cada faixa na
  velocidade do original, com uma posição horizontal por linha de tela.
- O mapa do Tiled declara `scrolling_sky` no lugar de `background_scroll_height`, que deixou de existir.
- A nave é sólida, e a escotilha é o ponto de salvar. Um jogo novo começa em cima dela.
- Os blocos de bomba fecham a passagem sob a torre e a saída da caverna superior esquerda.
- O item provisório de bombas saiu da Crateria 2 e foi para a Crateria 4: a leste, ficaria atrás dos blocos.

## Alternativas

- Manter o item na Crateria 2 e a passagem aberta: é mais curto, mas muda o caminho do original.
- Repetir um fundo de 512 px com outro desenho: não reproduz as cinco telas.

## Consequências

- O lado leste só abre com bombas ou com o salto de parede.
- O número do item de bombas no save não mudou; jogos salvos continuam válidos.
- Os tetos inclinados continuam com a colisão do mapa antigo (B24), e falta a chuva (B25).
