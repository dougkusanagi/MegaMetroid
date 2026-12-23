# Defeitos e pendências conhecidas

Uma linha por defeito. Prioridade: **alta** (trava, perde quadro ou quebra o jogo),
**média** (diferença visível do original), **baixa** (detalhe ou cobertura de teste).
Ao corrigir, remova a linha e registre a correção no `CHANGELOG.md` e no `HISTORICO.md`.
Impressões de playtest do usuário também entram aqui.

| # | Prioridade | Defeito | Etapa | Origem |
|---|---|---|---|---|
| B5 | baixa | Oclusão da Samus nas bordas dos túneis: sem captura de validação em Crateria 2, nas portas verticais e em todas as poses | B | `HISTORICO.md`, Fase 7 |
| B6 | baixa | Portas do Landing Site sem sala de destino e a porta no chão da Crateria 4 abrem, mas não levam a lugar nenhum: as salas não existem no porte | Marco B | `HISTORICO.md`, 6.5 |
| B10 | média | Crateria 2 é só uma substituta da `93AA`: tem 5×5 telas e arte de outra região, enquanto a `93AA` real do grafo tem 2×1 telas (512×256 px), uma porta à esquerda e, no mapa salvo, provavelmente fica em `(6912, 256)` px (sala dos canos). Falta recortar e substituir | A | Investigação de 2026-11-06 |
| B12 | baixa | Com o raio de gelo e o míssil selecionado, um inimigo congelado volta à cor normal (continua parado e sólido): o azul vem da PAL3, que o míssil ocupa | 4.4 | Escolha registrada em `HISTORICO.md`, 4.4 |
| B13 | baixa | Cores do gelo e da onda, desenho do tiro carregado, largura da onda e escolha dos sons são do porte; falta referência do original | 4.4 | `HISTORICO.md`, 4.4 |
| B14 | baixa | O alarme sonoro de pouca energia não toca: o canal 2 já leva o giro e as coletas | 8.2 | `HISTORICO.md`, 3.3 |
| B15 | baixa | A tela de título não tem música: a faixa original do título não está no projeto. O fim de jogo não tem a animação da morte da Samus | 8.3 | `HISTORICO.md`, 8.3 |
| B16 | média | A Crateria 3 não tem as quatro Yapping Maws do original (plantas presas ao teto e ao chão que agarram a Samus): faltam a arte e o comportamento | 5.2 | ROM original, população da `92B3` |
| B17 | baixa | O Skree não solta os quatro fragmentos ao enterrar e ao morrer, nem tem os sons do mergulho e do impacto | 5.2 | Disassembly público |
| B18 | baixa | O Ripper sai marrom-rosado em vez de laranja: a PAL1 da `92FD` não tem entrada livre | 5.2 | ADR 0004 |
| B19 | baixa | No fundo da `92FD`, saltar em giro e atirar sem parar entre os Zoomers perde 3 quadros em 300; na área dos Skrees, 1 em 300 | 5.5 | Smoke, cenários 9 e 10 |
