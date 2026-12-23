# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B6 | baixa | Portas do Landing Site sem sala de destino e a porta no chão da Crateria 4 abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B14 | baixa | O alarme sonoro de pouca energia não toca: o canal 2 já leva o giro e as coletas | 8.2 | `HISTORICO.md`, 3.3 |
| B15 | baixa | A tela de título não tem música: a faixa original do título não está no projeto. O fim de jogo não tem a animação da morte da Samus | 8.3 | `HISTORICO.md`, 8.3 |
| B17 | baixa | O Skree não solta os quatro fragmentos ao enterrar e ao morrer, nem tem os sons do mergulho e do impacto | 5.2 | Disassembly público |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B19 | baixa | Quadros perdidos em 300, sempre em salto giratório atirando sem parar: 11 ou 12 entre os Zoomers do fundo da `92FD` (6 ou 7 antes dos tetos inclinados, que mudaram o caminho da Samus e deles), 6 na `92B3` com a Yapping Maw e os Wavers em cena, 1 ou 2 sob os Skrees e 1 entre os Alcoons da `93AA` | 5.5 | Smoke, cenários 7 a 10 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B21 | baixa | As garras presas ao teto da `93AA` são sólidas, mas não ferem a Samus (no original são blocos de espinho) | B | ROM original, blocos da `93AA` |
| B22 | baixa | O Alcoon não tem os sons de sair do chão e de cuspir fogo | 5.2 | Disassembly público |
| B23 | baixa | A Yapping Maw não tem o som do ataque, e as cores dela na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B27 | baixa | A chuva do Landing Site tem um só tom, um pouco mais forte que o original sobre as rochas escuras, e passa atrás da Samus. No original são dois tons somados à imagem | B | `SPRITES.md`, Landing Site |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B28 | média | O jogo não tem pausa nem a tela de mapa e equipamento: START não faz nada durante a partida | B | `src/title.c` é o único código que lê START |
| B29 | média | O míssil e o super míssil não têm explosão (o projétil só some) nem rastro de fumaça | 4.x | `src/game.c`, desenho dos projéteis |
| B30 | baixa | Pegar um item não interrompe o jogo nem toca a fanfarra do original: há só um som curto e o nome na barra | B | `src/game.c`, coleta de itens |
