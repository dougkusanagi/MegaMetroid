# 0002. Itens com número fixo no jogo inteiro

- Status: Aceito
- Data: 2026-12-22

## Contexto

Os itens coletáveis (7.2) e as habilidades (7.3) precisam sobreviver à troca de sala e, depois, ao save em
SRAM (7.4). As salas do porte ainda vão mudar: a Crateria 2 é uma substituta e será trocada.

## Decisão

- Cada item colocado numa sala recebe um número próprio de 0 a 31 (`flag`), único no jogo inteiro e gravado no
  mapa do Tiled. `MmProgress.collected` guarda um bit por número. O exportador recusa números repetidos.
- Cada habilidade é um bit na ordem de `MM_ITEM_*`. Tanques aumentam a capacidade e não viram habilidade.
- Um número nunca é reutilizado nem renumerado, porque o save depende dele. Mover um item mantém o número.
- O jogo novo começa com a Morph Ball, porque a sala dela (Brinstar) ainda não existe no porte, e sem mísseis.

## Alternativas

- Numerar pela posição do item na sala: dispensa a propriedade no mapa, mas inserir um item mudaria o
  significado de um save existente.
- Repetir a numeração do original: exigiria a tabela completa de itens da ROM, que o projeto não mediu.

## Consequências

- Há espaço para 32 itens. O original tem 100; passar desse limite muda o formato do save.
- Começar com a Morph Ball é provisório e deve ser revisto quando Brinstar existir.
