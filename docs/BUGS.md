# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B6 | baixa | Portas sem sala de destino (oeste da Crateria 3, cinco portas da Crateria 4, leste da Crateria 6, fundo da Crateria 7 e leste da Crateria 8) abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B20 | média | A sala `93AA` guarda a bomba de força no original. A arma não existe no porte; no pedestal há um tanque de mísseis, e a sala reúne as melhorias provisórias | B | ROM original, itens da `93AA` |
| B23 | baixa | As cores da Yapping Maw na `92B3` são aproximadas (a PAL1 não tem entradas livres) | 5.2 | Disassembly público, ADR 0004 |
| B26 | baixa | Os tons intermediários do céu do Landing Site são misturas de dois pontos, um pouco mais azuis que o original, e nos relâmpagos as faixas escuras acendem pela metade | B | Precisão de cor do VDP |
| B32 | baixa | A abertura do título começa na cena final: faltam os textos em vermelho e os quatro passeios com zoom pelo laboratório (22 s no original) | 8.3 | `$8B:9CE1` a `$8B:9EB3` no disassembly público |
| B36 | baixa | O comportamento do Mellow, do Rio, do Sciser e do Kihunter vem do código do original, mas ainda não foi comparado em jogo com ele | B | Disassembly público |
| B35 | baixa | Na Crateria 7 a câmera segue a Samus pela sala toda. No original, as telas do poço ficam travadas até ela passar pelo bloco; o porte não tem rolagem suave para trocar de zona | B | Grade de rolagem de `8F:94B9` |
| B38 | baixa | Os respingos nos passos em chão molhado só existem na Crateria 8. No original aparecem também no Landing Site com chuva e na `948C` | B | `$90:EDA1` no disassembly público |
| B39 | baixa | Na água da Crateria 8, as linhas claras não passam sobre a rocha e o pilar, e os respingos são esverdeados em vez de cinza | B | ADR 0010; não há cinza neutro livre na PAL2 |
| B41 | média | Nas rampas a Samus é mais rápida que no original: lá, com ela no chão, o deslocamento horizontal cai para 75% nas rampas de 45° (2,06 em vez de 2,75 px/quadro andando), subindo ou descendo. O porte não aplica essa redução | B | `docs/FISICA.md`, "Velocidade nas rampas"; `walk_right` e `run_left` |
| B42 | média | Nas cavernas e na Crateria 6 o fundo fica parado na tela. No original ele anda a 3/4 da câmera; no porte só a Crateria 8 faz isso | B | Captura da `98E2` no Mesen; `render` em `src/game.c` |
| B40 | média | A ROM está perto do limite de 2 MB que o save impõe: sobram cerca de 303 KB. As músicas em PCM são a maior parte | B | ADR 0003 e ADR 0008 |
