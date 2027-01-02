# Plano ativo — MegaMetroid

Plano enxuto para os agentes: leia este arquivo e o [`BUGS.md`](BUGS.md) antes de
continuar. O registro detalhado de cada etapa (medições, custos, validações) fica em
[`HISTORICO.md`](HISTORICO.md): consulte só a seção da etapa em andamento.

Última revisão: 2027-01-01.

Concluído em 01/01 — A música de Brinstar toca no chip de som e libera 520.704 bytes (B63, em parte; ADR 0022).

Concluído em 01/01 — O jogo ocupa 72.960 bytes a menos, sem mudança visível ou audível (B63, em parte).

Concluído em 01/01 — Os dados da luz do olho caem de 122.994 para 78.894 bytes (B57).

Concluído em 01/01 — A luz do olho clareia apenas a parte da armadura dentro do cone (B57).

Concluído em 01/01 — O cone do olho acompanha o fundo de Brinstar em 91 direções e libera 53.504 bytes no cartucho (B57).

Concluído em 31/12 — Samus entra na nave para salvar e sai dela no jogo novo (B61, em parte).

Concluído em 31/12 — As portas vermelhas têm a cor do original e ficam azuis depois de abertas (ADR 0018).

Concluído em 31/12 — A luz do olho de Brinstar é a própria sala iluminada, pronta na ROM (B57).

Concluído em 31/12 — Os rostos de pedra e o olho de Brinstar reagem a Samus depois da Morph Ball (B57).

Concluído em 31/12 — Modos rápido, direcionado e completo no BlastEm, com verificação da cobertura dos grupos.

Concluído em 31/12 — Capturas pelo protocolo GDB direto e teste de sprites em sessão própria. A pendência do GDB externo opcional está em B60.

Concluído em 31/12 — Abertura completa do título (B32) e menus nas cores do original (ADR 0017).

Concluído em 31/12 — Comando maior no título, melhor contraste nos menus e identificação de espaços vazios.

Concluído em 31/12 — O teste de título e menus captura as oito telas de forma independente.

Concluído em 31/12 — Na seleção de jogos, B tem prioridade sobre a confirmação para proteger os dados gravados.

## Objetivo: o que é um porte decente

Jogabilidade e aparência **o mais semelhantes possível** ao Super Metroid, dentro dos
limites do Mega Drive (64 KB de VRAM e RAM, 80 sprites e 20 por linha, 4 paletas de 16
cores, ROM de até 4 MB sem mapper). Na prática:

- Controle e física iguais aos medidos no original (`tests/reference/super_metroid/`,
  `docs/FISICA.md`). Diferenças só quando o hardware obrigar, registradas.
- Sprites, cenários, HUD e animações iguais ao original na posição, nas cores
  (precisão do VDP) e nos tempos.
- 60 fps sem quadros perdidos nas salas normais, medido no smoke do BlastEm.
- Nenhum travamento ou defeito de prioridade conhecido sem registro no `BUGS.md`.

## Como continuar

Priorize o percurso normal de uma partida nova. Samus já começa sem Morph Ball e sem bombas. As portas de chegada fecham após a travessia. O caminho da nave até a Morph Ball e os primeiros mísseis já existe (2026-12-27). O retorno para buscar as bombas, com a luta contra o Bomb Torizo, entrou em 2026-12-28. Falta validar o percurso contínuo num playtest. Teste o percurso sem conceder equipamentos. Adie ramificações opcionais até que a rota precise delas.

1. Comece pelos defeitos de prioridade **alta** do `BUGS.md`; depois siga a próxima
   tarefa abaixo.
2. Ao concluir: marque aqui, acrescente o relato detalhado em `HISTORICO.md`, atualize
   o `CHANGELOG.md` e feche ou crie as linhas do `BUGS.md` afetadas.
3. Defeito encontrado no caminho e fora do escopo: registre no `BUGS.md` e continue.
4. Ao fechar um marco, peça um playtest ao usuário (15 min, anotado no `BUGS.md`).

## Marco atual: A — Crateria inicial completa

Landing Site, Crateria 2 e as salas a oeste do Landing Site (92B3, Crateria 3,
e 92FD, Crateria 4) jogáveis como no original: inimigos que causam dano, morte
e reinício, drops, portas e HUD fiéis, sem quadros perdidos.

**Próxima tarefa:**

1. **Fechar o marco A:** novo playtest do usuário. O de 2026-12-23 aprovou o som e apontou os inimigos e o fundo das
   cavernas, corrigidos no mesmo dia; as quatro Yapping Maws da Crateria 3 também entraram. Depois, ele apontou o
   céu repetido do Landing Site, corrigido com a nave, os blocos de bomba e as cores (ADR 0006); depois entrou a chuva (B25).

Fora do marco: as tabelas de drop do original seguem provisórias. O item de míssil usa um desenho próprio do porte.

## Etapas pendentes

A câmera da sala 948C já acompanha a passagem pelo piso quebrável (B35). Os passos no chão molhado já levantam respingos no Landing Site e na sala 948C (B38).

Concluídas: fases 0, 1 e 2; 3.1–3.6; 4.1–4.4; 5.1–5.5; 6.0–6.6; 7.1–7.4; 8.1–8.4 (B1); salas 92B3 e 92FD a oeste do Landing Site.
Detalhes em `HISTORICO.md`.

| # | Etapa | Falta | Teste |
|---|-------|-------|-------|
| 8.5 | Release | Testar em console real (cabeçalho, ROM e controles no README prontos) | Hardware real |

## Próximos marcos

- **B — Crateria completa** (em andamento): todas as salas de Crateria, blocos, Morph Ball e bombas,
  mini-mapa, save na nave. As salas são lidas da ROM original (ADR 0005). Já entraram a `95D4`, a `98E2`, a
  `948C` e a `95FF`, com a água (ADR 0010); a `9994` já tem ida e volta pela Crateria 6. O minimapa e a pausa usam os 32 desenhos da grade original de Crateria. A estação revela o mapa e a nave salva o acesso (B44). A `965B` já tem ida e volta pela Crateria 3, tanque, espinhos, blocos e câmera acionada pelo túnel. A Yapping Maw e o Zebbo atacam no oeste. O Zebbo volta após a morte. A sala com água, a estação e a passagem das estátuas têm paletas próprias revisadas. Os respingos do mergulho e as bolhas usam a paleta da sala. O fundo da estação preserva sete tons. Faltam os efeitos da sala e a validação da travessia (B45). A `96BA` (Crateria 11) abre a descida pela porta do piso da Crateria 4; no fundo do poço, a `975C` (Crateria 17) leva à `97B5` (Crateria 18), com o elevador que desce até a `9E9F` (Brinstar 1). Dela se chega à Morph Ball, à `9F11` (Brinstar 2) e aos primeiros mísseis na `A107` (Brinstar 3). As salas vizinhas da Crateria 4 também entraram (Crateria 12 a 16). A Crateria 15 tem a estátua Chozo com as bombas e a luta com o Bomb Torizo (ADR 0013). A tela de título, a escolha entre três jogos, o teste de som, o fim de jogo e a pausa seguem as telas do original (ADR 0014). A ROM pode agora ter até 4 MB, com o save no lugar da metade de cima (ADR 0016); sobram cerca de 0,57 MiB. Brinstar, a luta com o Bomb Torizo e a caverna do elevador têm as músicas do original. A pausa tem as setas e o botão aceso, e o chefe, o clarão inteiro e a baba. **Próximo passo:** a luz da cápsula de salvar (B53). A sala `93FE` fica para quando o percurso exigir. Os inimigos das salas 6 e 7 já entraram, com a arte e os sons do original (falta comparar o comportamento em jogo, B36).
- **C — Brinstar:** primeira área nova, com tanques e o primeiro chefe.

## Riscos

- **ROM:** a compilação já mede a folga antes do alinhamento e preserva a última ROM válida em caso de erro (B40). A música em PCM ocupa ~1,1 MB por faixa; o jogo inteiro exige FM ou PCM a
  meia taxa. A ROM vai até 4 MB, com código e sons abaixo de `$200000` (ADR 0016);
  mais de 4 MB exige mapper SSF.
- **VRAM e paletas:** não há banco de paleta livre (ver `MEMORY.md`); cada sala nova deve
  respeitar as cores reservadas do HUD. Planejar tileset por região.
- **Mapas grandes:** avaliar colisão 16×16 ou RLE.
- **Propriedade intelectual:** projeto de fã; não distribui ROMs. Ver `AGENTS.md`.

## Pronto de uma etapa

Compila sem erros novos; testes do host e smoke do BlastEm passam; `HISTORICO.md`,
`CHANGELOG.md`, `BUGS.md` e, se afetar o uso, `README.md` atualizados; commit e push;
Cópias de teste separadas em `~/Downloads/MegaMetroid-testes/`. ROM padrão rebuildada em `out/rom.bin`.
