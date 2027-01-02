# Histórico das etapas — MegaMetroid

> Registro detalhado das etapas até 04/11/2026, movido do antigo `docs/PLANO.md`.
> Consulte só a seção da etapa em que estiver trabalhando. O plano ativo, enxuto,
> está em [`PLANO.md`](PLANO.md); os defeitos abertos, em [`BUGS.md`](BUGS.md).

## 01/01/2027 — Menos cartucho para a luz do olho (B57)

A luz na armadura tinha levado os dados do efeito de 81.210 para 122.994 bytes. Quase tudo eram as bordas do cone,
guardadas linha a linha em 91 direções. Cada borda é uma reta que sai do olho, e direções vizinhas usam as mesmas
retas: bastam 99, com 10 bytes cada. O jogo soma a reta linha a linha enquanto monta a direção seguinte. A lista de
peças de cada direção também passou de 6 para 2 bytes por peça e é montada na RAM. O arquivo ficou com 78.894 bytes.
([ADR 0021](adr/0021-bordas-do-cone-por-retas.md)).

A primeira versão calculava as bordas antes de enviar o cone e atrasava a mira: a captura do pulo reprovou, porque o
cone não alcançava mais Samus. As bordas passaram a usar o tempo que sobra depois dos tiles, com o laço em assembly.
O teste do olho agora conta as trocas de desenho (`WATCHERS_DRAWINGS`): 53 em 420 quadros, contra 59 na versão com as
bordas prontas. A folga mínima foi de 12 linhas, contra 13 na mesma máquina, e o pico de DMA, 2.432 bytes.
O gerador confere que cada linha das retas difere no máximo um pixel do cone desenhado.

## 01/01/2027 — Iluminação parcial da armadura em Brinstar (B57)

O gerador guarda os limites horizontais do cone por linha e direção. O jogo usa a direção visível.
Após a atualização dos sprites, recorta os tiles da pose atual no buffer temporário de DMA. Preserva os pixels
transparentes e os índices fora do feixe. Dentro dele, uma tabela converte dois pixels por consulta para tons da
própria paleta. O recorte dispensa sprites extras e uma segunda folha de animações.

A armadura usa um brilho fixo aproximado quando a luz abre e volta às cores normais no início do apagamento.
A montagem da próxima direção recebe o tempo restante do quadro. Isso pode atrasar a mira em movimentos rápidos.
O limite de quatro transferências do desenho anterior deixou de ser garantido.

A primeira versão em C perdeu 259 quadros no teste do olho. A rotina do 68000 reduziu a perda para nove.
Com o envio do cenário ajustado à linha de varredura, o teste de 420 quadros terminou sem perdas.
A simulação aleatória de Brinstar ainda perdeu quatro quadros. O gerador passou a guardar os deslocamentos
das bordas em bytes, prontos para consultar a tabela de máscaras. Quando a pose, a posição relativa e o ângulo
se repetem, o jogo reaproveita a armadura da VRAM. A simulação perdeu dois quadros em 2.133. Por fim, num quadro
que já passou da linha 160 com a mesma pose, a borda da luz na armadura espera o quadro seguinte, e a perda caiu para
um, dentro do limite de três do projeto. Antes da iluminação parcial eram zero. Adiar também as trocas de pose depois
da linha 190 não reduziu essa perda e foi descartado. No teste do olho, a folga mínima ficou em 11 linhas
e o pico de DMA em 2.400 bytes. O recurso passou de 81.210 para 122.994 bytes.

[Antes e depois na ROM](screenshots/brinstar-olho/armadura.webp). O teste usa o feixe da PAL1 atrás da
armadura e os pixels da pose original. As duas medições cobrem situações específicas da Power Suit.

## 01/01/2027 — O fundo dentro do cone do olho acompanha a câmera (B57)

O fundo da Brinstar 1 anda a 3/4 da velocidade da câmera. Os desenhos antigos usavam a posição estimada para
Samus em pé. Num salto vertical com a câmera em (962, 512), o fundo dentro da luz ficava 23 pixels à direita.
Dos 4.815 pixels visíveis da luz medidos nessa cena, 2.471 mostravam a cor errada.

O novo gerador separa a forma do cone da textura da sala. O corredor fixa a câmera em Y = 512. Basta selecionar
o trecho horizontal da caverna e um dos oito deslocamentos dentro do tile. As 91 direções de 40 a 130 compartilham
as máscaras de quatro linhas, os trechos do fundo e as rochas. O 68000 monta de 1 a 39 tiles por transferência no
buffer de DMA do SGDK, em até quatro transferências por desenho. A tentativa anterior de consultar os mapas pixel
a pixel perdia quadros. [Decisão e limites do formato](adr/0019-luz-do-olho.md).

| Medida na mesma máquina | Antes | Depois |
|---|---:|---:|
| Direções disponíveis | 46 | 91 |
| ROM padrão antes do alinhamento, em bytes | 3.721.472 | 3.667.968 |
| Arquivo alinhado, em bytes | 3.801.088 | 3.670.016 |
| Tiles reservados na VRAM | 320 | 306 |
| Pico de DMA da cena, em bytes | 2.192 | 2.144 |
| Folga mínima de CPU, em linhas de varredura | 77 | 26 |
| Quadros perdidos nos 420 do teste do olho | 0 | 0 |

O recurso ocupa 81.210 bytes. A economia líquida no cartucho é de 53.504 bytes. O alinhamento de 128 KiB explica
a redução maior do arquivo. A posição da câmera e o ângulo ficam fixos durante a montagem. Em movimento lateral,
o fundo ainda pode atrasar até a troca. A roupa clareia por inteiro e os rostos e tiros continuam sem a soma de luz.

O teste de salto lê os dois planos e os sprites do VDP no BlastEm. Os 4.476 pixels de luz medidos coincidiram com
o cenário na nova captura. A contagem ignora a área da pupila e os sprites à frente da luz. O teste falhou na versão
anterior. Uma verificação local adicional decodificou as 91 direções nas 256 posições horizontais do fundo e comparou
os 23.296 resultados com o recorte geométrico dos mapas. Essa comparação verifica os dados do porte.
[Antes e depois no salto e perto do chão](screenshots/brinstar-olho/cone-em-movimento.webp).

A suíte do host e os 20 grupos do BlastEm passaram com 77 capturas. Fora da cena do olho, as simulações aleatórias
0 e 2 e o Bomb Torizo registraram um quadro perdido cada. A luta também registrou essa perda na medição anterior.

## 31/12/2026 — Ritmo da abertura

**Música.** O estado do chip de som usado para gerar a música era o do quadro 600 do original, tido como o começo dela. Medido no
Mesen, o pedido da música é do quadro 370 e a primeira nota, do 374; a primeira letra aparece no 408. O novo estado, do quadro
372, fica em `title-start.spc.gz`. O antigo continua em uso para os sons. O porte toca a música 36 quadros antes da primeira
letra. A parte quieta sobe de 4 a 12 vezes, mais onde é mais baixa (adaptação: o começo sumiria em 8 bits), e passou de 132 para
163 KB. A virada era cortada 0,9 s cedo demais; agora coincide com o letreiro.

**Recuo.** O incômodo não vinha de quadros perdidos: eram 55 telas, uma a cada 7 quadros. Agora são 74, a cada 4 quadros no
começo, quando a imagem muda mais, depois 5 e 6. Para caber no tempo, a montagem dos tiles e do mapa passou para assembly, e o
mapa vai inteiro num quadro. Os tiles são guardados coluna por coluna, o que poupa linhas repetidas. Custo: 75 KB. No original, a
escala muda a cada 2 quadros; chegar lá custaria bem mais espaço (a cada 4 quadros do começo ao fim, cerca de 180 KB a mais).

## 31/12/2026 — Entrar e sair da nave (B61)

**Origem.** Funções `A942` a `ABA5` do banco `A2`, pelo disassembly público. A escotilha leva 144 quadros para abrir ou fechar. Samus
desce 48 px a 2 px por quadro. Dentro, a nave repõe 2 unidades por quadro de energia e de cada munição, grava, e Samus
sobe. Num jogo novo ela sobe a 1 px por quadro, e o jogo grava sem aviso quando a escotilha fecha.

**Porte.** `src/core/ship.c` tem os tempos. A nave faz parte do plano A: durante a cena, as células em volta da escotilha ganham prioridade e
cobrem Samus. A escotilha é um sprite de 32×8 com o que cada um dos dez desenhos acrescenta, na PAL0. CONTINUAR também começa com Samus de frente.

**Diferenças.** O original pergunta se o jogador quer salvar; o porte salva sempre. Falta a descida da nave no começo do jogo, e ela não
flutua parada. As luzes da nave não piscam. O vermelho escuro da escotilha é o mais próximo da PAL0.

**Validação.** Núcleo e 20 grupos no BlastEm. Entrar com 60 de energia e sem mísseis leva 645 quadros; o jogo novo, 336. Nenhum quadro perdido,
fora a gravação na SRAM, com a imagem parada. No quadro mais pesado do jogo (Crateria 4) a folga foi de 4 para 3 linhas. O som não foi ouvido. [Capturas](screenshots/portas-e-nave/nave.webp).

## 31/12/2026 — Portas vermelhas (B62)

**Causa.** O desenho da porta era sempre o azul, e nada guardava que ela tinha sido aberta.

**Porte.** A tampa tem os três rosas do original. Na Brinstar 2, a porta vermelha divide a tela com uma azul e usa as entradas 6 a 8 da PAL1, sem
uso ali. Na Crateria 14 os Mellows ocupam essas entradas, mas as duas portas estão a 736 px: as entradas 9 a 11 trocam de cor quando a
vermelha está na tela. Oito pixels dos Mellows mudam de tom junto. Cada míssil que não abre a porta a faz piscar três vezes em azul
(3 quadros azul, 4 vermelho), como no original. Depois de aberta, ela é azul na visita seguinte e abre com qualquer tiro (ADR 0018).

**Validação.** No BlastEm: o tiro comum não conta, cinco mísseis abrem, e depois um tiro comum abre. As cores foram lidas da CRAM nas duas salas.
[Capturas](screenshots/portas-e-nave/portas-vermelhas.webp).

## 31/12/2026 — A luz do olho é a própria sala iluminada (B57)

**Ideia.** O original soma (16, 16, 0) à imagem e o VDP não soma cores. Mas o olho é fixo: a sala dentro do cone pode vir pronta da
ROM, já nas cores somadas. O lugar tem só sete cores depois da soma, e elas cabem nas entradas 3, 7, 8 e 11–14 da PAL1, das portas e
da plataforma, que nunca aparecem junto. A CPU não calcula pixels.

**Desenho.** `scripts/build_watchers.py` compõe o cenário sobre o fundo em 46 direções (40 a 130, de 2 em 2), até 240 px. À esquerda
do olho só há rocha, então as outras direções não ocorrem. Os pulsos, a abertura e o apagar são 12 cores por DMA; sem luz, as
cores iluminadas são iguais às da sala, e por isso o cone aparece e some aos poucos. A roupa de Samus recebe a mesma soma, menos
os vermelhos, que o brilho dos rostos divide com ela.

**VRAM e DMA.** O maior desenho tem 157 tiles, e a área dos sprites não os comportava. A sala usa 67 dos 945 tiles do cenário: dois
desenhos ficam no fim dessa área, um na tela e outro a caminho, 40 tiles por quadro. A troca acontece quando o desenho está completo.

**Custo na ROM.** Os desenhos ocupam 137 KB, 75 KB a mais que o cone de pontos. A música soma cerca de 1,8 MB, mais que qualquer outro recurso. Dobrar as
direções custaria outros 137 KB para um efeito de uma só sala, e por isso ficaram em 46.

**Limites.** O fundo anda a 3/4 da sala e foi desenhado para Samus em pé no fim do cone; num pulo ele desloca alguns pixels dentro
da luz (cerca de 17 num pulo alto a 60 px do olho, por cálculo). Samus fica clara por inteiro, e os rostos e os tiros não clareiam.
O bloco quebrável de (1216, 704) fica fora da luz.

**Validação.** Na cena capturada, os 3.431 pixels visíveis do cone, sem Samus nem os rostos, são iguais à soma (4, 4, 0) nos níveis
do VDP, no cenário e no fundo. No teste de 420 quadros: nenhum perdido, 80 linhas de folga no pior (eram 88) e 2.192 bytes de DMA no
máximo (eram 3.225). O alvo é a soma calculada, não uma captura do original. [Antes e depois](screenshots/brinstar-olho/luz-do-olho.webp).

## 31/12/2026 — Rostos de pedra e olho de Brinstar (B57)

**Origem.** Código e dados dos objetos `EA7F` e `E6BF` (banco `A8`) e do feixe (banco `88`), pelo disassembly público e pela ROM.
Depois da Morph Ball, todos os rostos brilham em vermelho, em quatro tons, um passo a cada 16 quadros. Só os quatro da `9E9F`
viram, uma vez, quando Samus chega a menos de 64 px do lado certo: 48 quadros parados, 16 no meio da volta. Os da `9F11` e da `9A44`
nunca viram, ao contrário do que o `BUGS.md` dizia. O olho acorda a menos de 128 px, abre em 32 quadros, segue Samus em 16
direções e a perde a 176 px na horizontal ou 128 na vertical. O feixe oscila de amarelo a laranja a cada 16 quadros e apaga em 16.

**Porte.** `src/core/watcher.c` tem as regras e os tempos. Na `9E9F` os rostos e o olho saíram do cenário e viraram sprites; nas
outras salas só o brilho é um sprite. O brilho usa os vermelhos da roupa (PAL2) e a pupila, a entrada 6 da PAL1. O olho fechado
estava virado para a parede; agora olha para a sala, como no original. O zumbido do feixe repete no canal dos tiros e volta depois deles.

**Luz.** A primeira versão era um cone de pontos amarelos com 158 px, substituída no mesmo dia (seção acima).

**Validação.** Núcleo e 20 grupos no BlastEm. No teste do olho, 420 quadros com corrida, pulos e tiros: nenhum perdido, 88 linhas de
folga no pior e 3.225 bytes de DMA no máximo. As duas perdas de um quadro nas simulações aleatórias já existiam no commit anterior, medido com os mesmos
grupos. A folga caiu de 5 para 4 linhas no fundo da Crateria 4 e de 13 para 8 no perfil 21, em salas sem rostos; a causa não foi isolada. O som não foi ouvido e o comportamento
não foi comparado em jogo com o original. [Capturas](screenshots/brinstar-olho/antes-e-depois-da-morph-ball.webp).

## 31/12/2026 — Tempo dos testes e cobertura

O modo rápido cobre personagem, combate e movimento. O direcionado une grupos por arquivo e volta ao completo em caso de dúvida. O completo lê as 70 cenas. O teste do núcleo confere a correspondência dos grupos com a ROM, os 32 perfis e as quatro simulações. A travessia de Brinstar já reinicializava o jogo, por isso a simulação aleatória anterior passou para outra sessão. As quatro simulações mantiveram 3546, 4266, 4971 e 2133 quadros.

O cliente envia a confirmação GDB junto do pedido seguinte. Reduzir apenas a janela oculta deixou quatro grupos acima de 120 s sob carga. Com 320 × 240 e OpenGL da janela desligado, esses quatro passaram em sessões de 16 a 42 s. O VDP continuou ativo. Os cabeçalhos das 70 cenas coincidiram. A VRAM bruta mudou nas nove cenas de Brinstar, mas os 69 PNGs ficaram idênticos (duas vistas usam o mesmo nome de saída).

O núcleo passou. O modo rápido levou 17,9 s com dois emuladores e o completo 97,6 s com três, em 20 sessões. O tempo do smoke informado pelo script exclui a reconstrução posterior dos PNGs. A carga e o paralelismo variaram em relação à medição anterior de 317,3 s.

## 31/12/2026 — Testes sob carga (B60)

O grupo 64 excedeu 120 s nos dois clientes. O BlastEm continuava consumindo CPU após a seleção do grupo. A varredura de sprites (120 quadros por sala) passou para o grupo 262144. A divisão sozinha não bastou sob saturação. O GDB externo também falhou antes da seleção com `Invalid hex digit 111`. O modo de benchmark encerrou a conexão e o driver de vídeo dummy não respondeu. Mantivemos a renderização do VDP.

O cliente direto agora espera a conexão dentro do prazo da sessão, sem abandonar uma tentativa pendente após 100 ms. Ele lê o cabeçalho de cada cena e confere os oito blocos da VRAM em ordem. Leituras de 512 bytes falharam. Com 128 bytes, uma sessão terminou por tempo após oito cenas. Com até 240 bytes, cada bloco de 8 KiB requer 35 leituras em vez de 64.

Núcleo aprovado. As 70 cenas passaram em 87,6 s nos quatro grupos de captura e novamente na suíte completa de 19 grupos em 317,3 s, com dois emuladores e limite de 120 s por sessão. Grupos 1, 64, 65536 e 262144 em 10, 55, 111 e 51 s. Máximos de 44 sprites por quadro e 10 por linha, mínimo de 71 tiles livres. Com GDB externo explícito, 1, 64 e 65536 passaram em 7, 25 e 51 s. Essa rodada não explica o erro intermitente da negociação externa.

## 31/12/2026 — Abertura completa do título

**Origem.** `scripts/sm_opening_reference.lua` lê no Mesen, a cada quadro, a escala, a posição e as cores da imagem. Os três
passeios usam as escalas 72 e 96 (de 256) e andam 1,5 px por quadro; o recuo vai de 67 a 256, um ponto a cada 2 quadros. No
primeiro e no terceiro, o original tira o vermelho e o verde. No recuo, ele soma a cada linha um degradê que muda com a escala.

**Porte.** Os tempos dos textos e dos passeios são os do original ([ADR 0017](adr/0017-abertura-com-telas-prontas.md)). As telas dos
computadores piscam a cada quadro nos passeios. O letreiro entra cerca de meio segundo depois da virada da música.

**Adaptações.**

- Os textos são do porte: 2026, PROJETO DE FÃ, APRESENTA e MEGA METROID. As letras saem a cada 6 quadros (8 a 9 no original), por serem mais.
- O recuo mostra uma tela a cada 7 quadros, sem pontilhado, e usa a cor média das telas dos computadores.
- A parte quieta da música toca 4 vezes mais alta, para ficar acima do ruído de 8 bits.
- O logotipo da empresa e a linha de direitos continuam de fora.

**Menus.** A entrega anterior escureceu o planeta e a conversão cortava as cores para baixo; ele ficou esverdeado e perdeu a
sombra. Agora as cores são as do original, arredondadas. As letras têm sombra e continuam legíveis sobre ele.

**Testes.** O grupo dos menus roda a abertura inteira (1.452 quadros, nenhum perdido nos trechos com imagem), captura seis momentos
e confere o botão que a pula. A suíte local e os 18 grupos passaram; os percursos ao acaso tiveram dois quadros isolados e a luta com
o Torizo, um, como em execuções anteriores. O som não foi ouvido, e a ROM não foi testada num console.

## 31/12/2026 — Leitura do título e dos menus

O comando do título ocupa duas linhas com a fonte grande já carregada. A ROM confere as duas linhas visíveis e apagadas durante o piscar, além do aviso de fã. Na seleção, a coluna de tempo só aparece nos arquivos usados. Durante as operações, o espaço livre não oferece começar uma partida.

As áreas claras do planeta coincidiam com os dados do segundo jogo, os nomes do teste de som e as opções de fim de jogo. Reduzimos a intensidade das sete cores do planeta na paleta do Mega Drive, preservando as estrelas, as letras e os sprites. A comparação de capturas em [titulo-menus](screenshots/titulo-menus/) cobre as seis telas alteradas. Mapa e equipamento permaneceram idênticos. A abertura completa continua pendente (B32).

## 31/12/2026 — Teste independente dos menus

Com a CPU em 100%, três sessões do GDB externo ficaram sem resultado. Em uma delas o BlastEm estava em espera e o GDB consumia CPU. O teste comum agora usa o protocolo GDB direto e lê as métricas em blocos. As capturas continuam com o GDB externo. O B60 segue aberto porque a causa das paradas ainda não foi isolada.

O gerador do título mantém as distâncias entre cores durante a redução de paleta. A comparação com os arquivos versionados passou. Os cabeçalhos das referências preservam a data quando o conteúdo é igual. A build confere os hashes antes de repetir a ligação. Duas compilações de teste sem mudanças levaram 15,4 s antes e 1,4 s depois nesta máquina.

O modo de benchmark interno do BlastEm encerrou antes de conectar ao GDB. Mantivemos o VDP ativo e corrigimos a saída do SDL no Windows, que gravava áudio num arquivo chamado `0`. O log passou a indicar `nul`. Os grupos mais longos começam primeiro e o GDB consulta apenas os perfis e percursos aleatórios do grupo em execução. Com `--menus --capture-scenes`, o teste reconstrói oito telas diretamente da ROM sem depender das capturas de salas.

## 31/12/2026 — Cancelamento na seleção de jogos

Com SIM selecionado, o menu aceitava a confirmação mesmo quando B chegava no mesmo quadro.
Agora ele processa B primeiro. O teste da ROM combina B com START na cópia e B com C na exclusão,
confere a posição do cursor e relê a energia de cada jogo na SRAM antes de testar as operações normais.

## 29/12/2026 — Cores do elevador, setas do mapa e efeitos do Bomb Torizo

**Elevador.** No original, a plataforma usa a paleta 5 dos sprites (`$9A:81A0`): lilás, amarelo, ouro e marrom. O porte a desenhava
na PAL2, a do traje, e por isso as cores estavam erradas e mudavam com o traje. Ela passou para a PAL1. As duas salas com
elevador deixam as entradas 7 e 8 livres. Faltava uma cor: a entrada 8 é marrom no primeiro desenho e lilás no segundo, trocada
no mesmo VBlank do desenho. Os poucos pixels marrons do segundo usam o marrom das portas.

**Pausa.** Setas e botão aceso vêm das listas `$82:B9A0`, `$82:C10C` e `$82:C569`. As setas vão do preto ao amarelo e voltam em
54 quadros. O botão acende por 5 quadros, e a tela só troca depois disso; o START fica aceso até a tela escurecer. As letras
B e A são do porte. Da pausa falta só a caixa RESERVA (B59).

**Bomb Torizo.**

- O clarão do dano desenha o corpo com a PAL3, a dos tiros, toda branca nesse quadro. Isso retira o limite do clarão anotado no ADR 0013. Um tiro no ar também pisca em branco.
- A baba (`$86:A969`) cai com 1/16 de chance por tick quando a barriga está aberta. Ao abrir, ela solta seis pingos (`$86:A95B`).
- A poeira do pouso (`$86:AFE5`) sai a 24 px do centro e sobe 4 px a cada desenho.
- São 16 prêmios. O porte guarda 8 por vez; os outros aparecem quando um deles some.
- Não entraram os pingos soltos no começo de alguns ataques. O limite de sprites por linha continua (B58): 7 de 300 amostras
  passaram de 16 (eram 4), por causa dos pingos.

**Barra de status.** Um quadro se perdeu na Crateria 14, com doze Mellows. A barra esperava até 8 quadros por um mais leve e então
era desenhada mesmo sem caber. Agora, depois de 8 quadros, ela aceita um quadro um pouco mais cheio, e só é forçada depois de 30.

**Testes.** O smoke confere a paleta da plataforma na ida e na volta, as cores e as posições das setas e do botão, o clarão e a baba.
O teste do host cobre a baba, a poeira e os prêmios. Os 18 grupos passaram na mesma
rodada da ROM final. Em três rodadas anteriores dela, com a CPU perto de 100%, ao menos um grupo ficou sem resultado (B60). Capturas:
`docs/capturas/2026-12-29-{plataforma-do-elevador,pausa-setas-e-botao,torizo-antes-e-depois}.png`.

## 29/12/2026 — ROM de até 4 MB e as músicas das salas

Fecha o B40 e o B56.

**ROM.** O limite de 2 MB vinha do save, que fica em `$200000`. O registro `$A130F1` troca a metade de cima da ROM pelo save só
durante a gravação e a leitura ([ADR 0016](adr/0016-rom-de-ate-4-mb-com-o-save-por-cima.md)). O script de ligação do projeto põe
código e sons embaixo, e a ligação falha se eles não couberem. A ROM tem 2,99 MB; sobram 1,2 MB, e 472 KB na faixa de baixo.

**Músicas.** Os estados das salas da ROM original dizem o conjunto e a faixa de cada uma:

| Sala | Original | Porte |
|------|----------|-------|
| `9E9F` (Brinstar 1) | conjunto 6, faixa 7 | Brinstar; as duas salas seguintes mantêm a faixa |
| `9804` (Crateria 15) | conjunto 24h, faixa 3 | Caverna, antes e depois da luta |
| `9804`, com as bombas | faixa 6 (`$84:D3C7`) | Chefe, depois da fanfarra do item, até o fim da explosão |
| `97B5` (Crateria 18), com Morph Ball e mísseis | faixa 3 | Caverna |
| Demais | conjunto 6, faixa 5 | Crateria |

`scripts/build_game_music.py` toca as faixas com o programa de som do original e mede a repetição no próprio som: 66,555 s em
Brinstar, 23,538 s na luta e 20,689 s na caverna. A mesma técnica, aplicada à faixa de Crateria, bate com a gravação já usada no
porte (correlação de 0,989 entre os volumes, em trechos de 0,1 s).

**Adaptações.** A caverna toca ao dobro do volume relativo do original, para ficar acima do ruído de 8 bits. A música que o original
usa na Crateria depois que Zebes acorda (conjunto 9, faixa 5) não entrou, porque esse estado não existe no porte (B55).

**Testes.** O smoke confere a faixa em cada fase da luta, na descida e na subida do elevador, e que a música das salas de gravação
fica abaixo de `$200000`. Na primeira execução, com a
CPU em 100% por outros programas, três dos 18 grupos passaram do limite de 400 s; na segunda, sobre a mesma ROM, os 18 passaram (o
mais lento levou 311 s). A menor folga do quadro mais pesado foi de 7 para 6 linhas, sem quadro perdido. O som não foi ouvido em jogo nem a ROM testada num console.

## 29/12/2026 — Título, menus e pausa no estilo do original

O título abria um menu de texto sobre a cena, e as outras telas eram texto branco sobre preto. Fecha o B51.

**Origem.** Os desenhos, a paleta e as posições vêm da ROM original (`$8E:8000`, `$8E:DC00`, `$8E:E400`, `$B6:8000`,
`$B6:C000`), lidos por `scripts/build_menu.py` e `scripts/build_pause.py`. Os tempos do cursor, do capacete e dos colchetes do
mapa foram medidos no Mesen: o míssil troca de desenho a cada 8 quadros; o capacete vira em 4 e 12 quadros, e o visor brilha a
partir do 20º, em 5 passos de 8; os colchetes abrem 2, 1, 0 e 1 px, por 8, 4, 8 e 4 quadros.

**Título e menus.** O título mostra só a cena, o letreiro e APERTE START piscando. Depois vem DADOS DA SAMUS, com três
jogos ([ADR 0014](adr/0014-tres-jogos-salvos-com-tempo.md)). O teste de som e o fim de jogo usam a mesma moldura, o mesmo
fundo e o mesmo cursor. A música do título continua na tela seguinte. Os textos têm acentos, desenhados pelo porte.

**Pausa.** O equipamento ganhou a moldura e a grade de fundo, e as caixas voltaram às posições do original. O mapa tem os
colchetes, que são sprites, e o ícone da nave. A lista de sprites da sala é guardada e volta ao sair.

**Adaptações.**

- Os nomes em português usam letras estreitas desenhadas para o porte. Os botões mostram **B**, **A** e START no lugar de L e R.
- O botão TIRA/LIGA e a linha com o nome do item não existem no original. As diferenças restantes estão no B59.
- O original oferece SAIR na escolha do jogo; o porte tem COPIAR, APAGAR, TESTE DE SOM e TÍTULO.

**ROM.** Os menus levaram a ROM de teste além dos 2 MB. A colisão guarda agora cada linha repetida uma vez
([ADR 0015](adr/0015-colisao-com-linhas-repetidas-uma-vez.md)): de 190.656 para 86.189 bytes. Sobram 151.740 bytes (eram
64.688). A menor folga do quadro mais pesado foi de 6 para 7 linhas.

**Testes.** O grupo novo do smoke (131072) grava, copia e apaga jogos, confere os três lugares e captura as oito telas. Os 18
grupos passaram na mesma ROM de teste, em duas execuções: 16 na primeira; na segunda, os outros dois e os demais de captura.
Com a CPU em 100% por outros programas, várias tentativas perderam a conexão com o depurador. O smoke ganhou `--jobs`, encerra
o emulador mesmo quando ele demora e, numa exceção do 68000, para na hora e mostra a pilha. A gravação não foi testada num
console. Capturas: `docs/capturas/2026-12-29-{titulo-e-menus-antes-e-depois,dados-da-samus,pausa-antes-e-depois}.png`.

## 28/12/2026 — Estátua Chozo e Bomb Torizo na Crateria 15

Fecha o B54. A sala `9804` tem agora a estátua com as bombas na mão. Ao pegá-las, a porta tranca, a estátua se desfaz e o
Torizo luta.

**Origem.** Desenhos, tempos, posições e ataques vêm do código e das listas do banco `AA` da ROM original, lidos por
`scripts/build_torizo.py`. Não houve comparação em jogo com o original, quadro a quadro. São 800 de vida: abaixo de 350 a
barriga abre, e abaixo de 100 ele perde a cabeça e só corre e usa a garra. O contato e as esferas tiram 8, e as ondas, 10. A
estrutura está no [ADR 0013](adr/0013-chefe-montado-por-partes.md).

**Adaptações ao Mega Drive e ao porte.**

- Virado para a direita, o Torizo é o espelho do desenho da esquerda. O original tem listas próprias.
- O corpo tem quatro cores próprias na PAL0 e divide as outras com a sala. O clarão do dano não pinta o corpo inteiro.
- A morte solta 8 prêmios, o limite do porte, em vez de 16.
- A poeira usa a fumaça do porte. Faltam a baba e os pingos. A música do chefe não entrou, por falta de espaço (B56 e B40).

**Desempenho.** Em 2.400 quadros de luta: 1 quadro perdido e 3 no limite. O pior quadro tem 64 sprites. Em 4 de 300 amostras
uma linha passou de 16 sprites (até 19), e a parte mais distante do corpo perdeu essas linhas (B58).

**ROM.** Sobram 64.688 bytes (eram 118.460). `torizo.c` e o código do smoke são compilados com `-Os`.

**Defeitos do próprio smoke.** Dois grupos falharam depois dessa mudança, sem relação com o chefe. No primeiro, os vetores
estáticos do teste deixavam 6.404 bytes seguidos na heap, e descompactar o fundo do Landing Site pede 6.944. Três testes
agora dividem um vetor, o que devolve 4 KB. A ROM de jogo tinha 18,8 KB de heap a mais que a de teste, por isso não era afetada. No segundo, o teste lia
a barra num quadro em que o jogo a adia de propósito; agora ele espera.

**Testes.** O grupo novo do smoke (65536) pega as bombas, espera a estátua cair e confere todos os ataques, as fases, a porta, a
morte, os prêmios e a volta à sala. Durante a luta, ele repõe a vida do Torizo e ajusta as fases. O percurso contínuo com os
mísseis de Brinstar não foi testado. Capturas: `docs/capturas/2026-12-28-{bombas-antes-e-depois,bomb-torizo}.png`.

## 27/12/2026 — Elevador e primeiras salas de Brinstar

**Elevador (fecha a primeira parte do B53).** A ROM original define 1,5 px por tick, os pés 2 px dentro da plataforma, Samus
no centro dela e de frente (poses `00` e `9B`). A plataforma alterna dois desenhos a cada 2 ticks, feitos com os tiles `6C` a
`6E` do conjunto comum. O trajeto na Brinstar 1 tem 682 px e leva 455 ticks. Durante a viagem, a física, as armas e a
entrada ficam paradas; a câmera segue o poço da plataforma, e a sala troca quando Samus sai da imagem. O som é o `0x0B` da
biblioteca 3, em laço de 0,38 s. O fim do laço no original usa o `0x25`, que só o interrompe; aqui o canal para.
O teste mostrou que **↓** preso agachava Samus por baixo da pose de frente; agora ela só sai da pose com um novo botão.

**Salas.** `9E9F`, `9F11` e `A107`, extraídas como as de Crateria (ADR 0005), com o fundo do tileset 6. Os rostos de pedra
(`EA7F`) e o olho (`E6BF`) são desenhados no cenário, assim como os seis da `9A44`. Limites: no original o olho segue Samus e
emite um feixe depois da Morph Ball, e os rostos viram para ela. Nada disso existe no porte. A `9F64`, atrás da porta
vermelha da Brinstar 2, está no grafo, mas ainda não é uma sala jogável.

**Mapas e save.** Ver ADR 0012. A folha do HUD tem 40 contornos (eram 32).

**Música.** O original troca para a faixa 7 do conjunto 6 na `9E9F`: um ambiente esparso que se repete a cada 66,56 s, ou
442 KB em meia taxa. A folga da ROM é de 118.460 bytes, então a faixa não entrou (B56).

**ROM e testes.** As imagens repetidas das salas saíram (152.464 → 206.860 bytes livres, antes das salas novas). As
verificações em Python rodam em até seis processos (24 s → 12 s) e o smoke começa pelos grupos mais longos. O grupo novo do
smoke desce de elevador, pega a Morph Ball num pulo, atravessa as quatro camadas de blocos, passa de bola sob a parede, pega
os mísseis e volta. Entre os trechos ele reposiciona Samus. O percurso contínuo desde a nave não foi testado.
Capturas: `docs/capturas/2026-12-27-{brinstar,elevador-antes-e-depois}.png`.

## 27/12/2026 — Teste de som, giro, rampas e item de míssil

Quatro pontos do playtest de 27/12.

**Giro.** O salto girando parecia lento, com suspeita de quadros perdidos. Oito cenários novos (corrida com salto girando em seis salas, e os giros com salto espacial e ataque giratório no Landing Site) não perderam nenhum quadro; o pior deixa cerca de 20 linhas livres. A causa era a animação: a folha usa 5 ticks por desenho, e `walk_spin.csv.gz` mede 4 no primeiro e depois 3 e 2 alternados (mais 3 cada um na água, já aplicados). A volta caiu de 40 para 20 ticks. `spin_pace` confere o ritmo na ROM. O primeiro desenho dos giros com melhorias também passou de 5 para 4, por analogia, sem medição.

**Rampas.** Ao encostar numa subida, o Zoomer subia um pixel e avançava um pixel inteiro, em vez de completar o passo. Para a direita, a fração perdida compensava; para a esquerda, ele andava 1 px por tick, o dobro. Além disso, a redução para 3/4 da velocidade nas rampas nunca valia, porque o teste olhava um tile onde o corpo não encosta. Agora são 0,375 px por tick na horizontal nos oito casos (chão e teto, subida e descida, dois sentidos). O teste do núcleo falha sem a correção.

**Item de míssil.** Os dois desenhos usavam a PAL0 e a PAL2, e a cor inteira pulava a cada 5 ticks. `scripts/build_missile_drop.py` desenha uma peça própria do porte, com quatro desenhos de mesma silhueta na PAL2. `extract_original_art.py` a preserva ao regerar a folha.

**Teste de som.** `src/soundtest.c`, aberto pelo título. Música no canal 1 e efeitos no canal 2, para ouvir os dois juntos. A música de Crateria toca a abertura e entra no trecho que se repete, como no jogo.

## 27/12/2026 — Sete salas a partir da Crateria 4

O playtest notou que as portas da Crateria 4 não levavam a lugar nenhum. A do piso já levava à Crateria 11; outras quatro não tinham sala. Entraram as quatro salas vizinhas (`93D5`, `9A44`, `9879`, `990D`), a sala das bombas (`9804`) e as duas depois do grande poço (`975C`, `97B5`). Tudo sai da ROM pelo mesmo caminho da Crateria 11, no estado de uma partida nova.

**Alcance.** Conferido pela colisão exportada: sem a bola, a Samus alcança as Crateria 11, 13, 17 e 18. A 12 e a 14 exigem a bola, e a 16, bombas, como no original. A Morph Ball fica em Brinstar, que ainda não existe (B47). Por isso há uma ROM de teste com os itens (`-Define '-DMM_TEST_ITEMS=1' -Name com-itens`). O smoke compilado com essa opção reprova só a verificação que exige começar sem a bola.

**Estação de salvar.** ↓ dentro da cápsula grava o jogo, e CONTINUAR volta a ela. O número da estação já existia no save; o formato não mudou. O porte também recarrega energia e munição, como na nave; no original, a estação só salva. Faltam os efeitos da cápsula (B53).

**Elevador.** A plataforma está no lugar, parada, e o jogo mostra `ELEVADOR EM CONSTRUCAO`.

**Desempenho.** Doze Mellows na Crateria 14 perdiam de 18 a 23 quadros em 300. Cada um enviava os próprios desenhos à VRAM e fazia uma multiplicação de 32 bits por eixo. Agora os 16 tiles são carregados uma vez, junto com a sala, e o círculo do voo vem de uma tabela. Nenhum quadro se perde. Sobram 9 linhas no pior quadro da Crateria 14, 8 na 16 e 92 na 17.

**Cores.** Faltam entradas nas duas paletas da sala. Os tons próximos foram unidos, e as lâmpadas vermelhas usam o rosa da barra de status. As portas cinza das salas `9804` e `975C` são azuis.

O smoke atravessa cada porta nova na ida e na volta, salva na estação, confere o elevador e a câmera do fosso, e joga ao acaso em todas as salas. [Comparação](capturas/crateria-12-a-18.png). As lacunas estão em B53 a B55.

## 26/12/2026 — Crateria 11, o grande poço

Sala `96BA`: 768×2304 px, ligada à `92FD` pela porta do piso. Arte, colisão e fundo (`B905`) saem da ROM por `extract_original_art.py`, que agora aceita salas com mais de um estado.

**Estado escolhido.** A sala muda conforme o progresso. O porte usa o estado padrão (`96D1`), o de uma partida nova: tijolo marrom, sem inimigos perigosos. Ficam de fora os dez insetos decorativos (`D87F`), o estado depois que Zebes acorda (`96EB`, azulado, com onze Piratas do Espaço) e o da fuga (`9705`). Estão no B52.

**Portas verticais.** Eram a lacuna do exportador: só havia ponto de chegada para portas laterais. Quem cai aparece saindo da tampa do teto; quem sobe chega de pé sobre a tampa do piso, que se fecha. O corpo inteiro (velocidade, pose, bola) atravessa, e a posição horizontal dentro da abertura é mantida.

**Câmera.** No poço ela fica presa à coluna central, como no original. As alcovas do alto à direita, da direita na oitava tela e da esquerda na última liberam a vista quando a Samus entra nelas. O original usa gatilhos no chão; o porte usa zonas de posição.

**Cores.** O tijolo mantém quatro tons. Os trilhos cinza mais claros e a moldura da porta usam os lilases da barra de status; as seis lâmpadas vermelhas do corredor oeste usam o rosa dela, porque faltam entradas na PAL0. O fundo usa azuis um pouco mais claros que os do original: na precisão do VDP, os originais virariam preto.

**Portas.** No original, a porta do alto à direita e a da esquerda são cinza e a da oitava tela é amarela (bomba de força). O porte não tem essas cores: são azuis e, sem sala de destino, só mostram o aviso (B6).

Medido no BlastEm: descer o poço pulando e atirando deixa 86 linhas livres no pior quadro; o jogador aleatório não perdeu quadros. O smoke cobre a descida, a volta, a parede quebrada por bomba, a câmera na alcova e o fundo do poço. Comparação em `docs/capturas/crateria-11.png`.

## 26/12/2026 — Câmera sem trancos e Zoomer sem piscar

O playtest ainda achou o jogo travado, mas os 20 cenários fixos não perdiam quadros. Um jogador aleatório, com cerca de 2.400 quadros em cada sala, perdeu 16 em 23.700 e mostrou onde.

**Câmera.** O Landing Site trava a vista nas telas das duas portas da esquerda. Ao entrar nessas faixas, a câmera pulava até 176 px na vertical, os dois planos eram redesenhados por inteiro e quatro quadros se passavam. `mm_camera_ease` agora limita os dois eixos a 8 px por tick em mudanças de até uma tela; antes, só o horizontal e até 64 px. A regra própria da Crateria 7 saiu, porque a geral a cobre.

**Outros picos.** Um sprite novo de inimigo por quadro. A barra de energia e o minimapa esperam até 8 quadros quando o quadro já está tarde. O traçado do canhão não testa mais o espaço que o corpo da Samus ocupa, que está sempre livre.

Três sequências aleatórias diferentes depois disso: 5, 5 e 8 quadros isolados em cerca de 23.700 cada, nunca dois seguidos. Quase todos têm a Samus subindo rampas ou caindo na diagonal entre vários inimigos. O smoke ganhou dois grupos com esse jogador (`RANDOM_*`), que reprovam se um quadro atrasar mais de um VBlank ou se mais de três se perderem.

**Zoomer.** Ao descer uma rampa, o passo ao longo dela afasta a caixa da superfície mais do que o empurrão recupera. O núcleo concluía que o chão tinha acabado, virava o bicho para a parede e o trazia de volta no tick seguinte, em ciclos de 3 a 4 ticks, com saltos de 8 px no desenho. Agora um segundo empurrão procura a superfície antes de virar, e o deslocamento do desenho muda no máximo 1 px por tick. O teste do núcleo percorre rampas e quinas reais da `92FD` por 24.000 ticks e reprova voltas seguidas entre chão e parede. [Comparação](capturas/zoomer-rampa-sem-piscar.png).

## 26/12/2026 — Desempenho no poço oeste

O playtest achou o jogo lento. Havia duas causas. Os testes abriam oito emuladores com prioridade normal na mesma máquina; agora usam no máximo metade dos processadores, até seis, com prioridade reduzida. E o fundo da `92FD` perdia quadros de verdade: a sala não tinha cenário de desempenho. O smoke ganhou nove cenários (11 a 19), que cobrem as salas 92FD em diante.

No cenário 11 (pulos e tiros entre os Zoomers), 300 quadros perdiam 10. Agora nenhum se perde e sobram 6 linhas no pior. O que mudou:

- As tampas de porta longe da tela saem da lista de sólidos, percorrida em cada teste de colisão.
- Inimigos adormecidos a 48 px ou mais da tela são verificados a cada 4 ticks. Contato e tiros percorrem só os acordados.
- O rastejante guarda o trecho plano que já verificou e só soma a velocidade enquanto está nele.
- A linha do mapa é carregada por código próprio, no lugar do carregador do SGDK, e a moldura das portas só é aplicada nas linhas que a cruzam. O custo caiu de cerca de 37 para 22 linhas de varredura.
- O HUD e o minimapa esperam um quadro quando entra uma linha nova do mapa.
- O tiro reto acha o ponto de impacto por bisseção. O teste do núcleo confere que o resultado é igual ao da varredura pixel a pixel.
- Os sprites ficam sem compressão na ROM: nada é descompactado durante o jogo.

**Zoomer (B49).** A caixa de colisão encosta na rampa por um canto; o original apoia o meio do corpo. O porte mede a distância entre a caixa e a superfície sob o meio e desloca o desenho e a área de contato. Vale para pisos e tetos. A física do movimento não mudou. [Comparação](capturas/zoomer-diagonal.png).

**Rocha escura.** Adaptação deliberada, a pedido do usuário: os quatro tons mais escuros do SNES somem no VDP. O gerador agora os leva a azul-marinho, ardósia (dois tons) e rosado, cores que a PAL0 já tinha. [Comparação](capturas/rocha-escura-azul.png).

**Dicas.** Saíram `ATIRE PARA ABRIR` e o texto da nave. Ficaram os nomes dos itens, os avisos de jogo salvo e o de sala em construção.

## 26/12/2026 — Rocha escura do Landing Site

B50 resolvido. A rocha diante do céu usa cinco tons na referência do SNES: preto, (0,0,8), (8,8,16), (24,24,32) e (32,32,40). O corte para três bits juntava os três primeiros no preto e deixava o quarto em azul puro. O gerador agora leva (8,8,16) ao azul escuro, (24,24,32) ao cinza e (32,32,40) ao cinza azulado, entradas 5, 7 e 9 que a PAL0 já tinha. O tom (0,0,8) continua preto: o próximo nível do VDP é bem mais claro e pintaria o interior de azul. As cores ficam um pouco mais claras e saturadas que as do SNES.

Só os 21.345 pixels desses três tons mudaram, com 5 tiles a mais. A suíte local, que agora confere os três tons, e as oito sessões do BlastEm passaram. [Comparação](capturas/rocha-escura-landing.png).

## 26/12/2026 — ROM para jogar

O build separa as cópias de teste em `Downloads/MegaMetroid-testes` e verifica o símbolo `mm_smoke_finish` antes de copiar a ROM padrão. Após compilar os dois alvos, os hashes das cópias coincidiram com os respectivos arquivos de saída.

## 26/12/2026 — Fechamento das portas

A tampa da entrada espera a caixa de colisão de Samus sair antes de bloquear a volta. O fechamento usa a abertura invertida por 18 quadros, aproximação ainda sem cronometragem no SNES. [Capturas durante o fechamento](capturas/fechamento-portas.png). A primeira implementação perdeu um quadro no cenário de desempenho 8. Verificar a chegada uma vez por atualização e pular portas fechadas deixou duas linhas de folga. A suíte local e os oito grupos do BlastEm passaram. O grupo de travessias excedeu o tempo com duas sessões simultâneas e passou isolado em 28 segundos com a mesma ROM.

## 26/12/2026 — Mapa de Crateria

O minimapa e a pausa usam a grade em B5:9000, em duas páginas de 32 colunas, com a primeira linha de margem antes das coordenadas das salas. O desenho das células vem de B6:8000 com as inversões de cada entrada. Há 32 formas distintas além do vazio. O índice da tela visitada continua igual no save. As versões azul e rosa gastam mais 30 tiles no total.

Para reproduzir os dados, rode `scripts/build_pause.py` com a ROM, depois `scripts/build_hud.py` e `scripts/export_rooms.py`. [Comparação](capturas/mapa-original.png). Ainda falta conferir os ícones sobrepostos e a página de equipamento (B51).

## 26/12/2026 — Partida nova e distribuição local

A partida nova começa sem habilidades. Removemos a bomba provisória de 92FD e mantivemos os equipamentos de saves anteriores. Os testes que exercitam a Morph Ball agora fornecem o equipamento explicitamente. A suíte local e oito sessões do BlastEm passaram. A rota até Brinstar ainda está incompleta.

O build copia a ROM para Downloads após a compilação. A versão jogável, o teste e as variantes têm nomes distintos. Conferimos o conteúdo com SHA-256.

## 26/12/2026 — Mergulho em Crateria 8

Os [respingos e as bolhas](capturas/agua-efeitos.png) usam a PAL1. Os cinzas 4 e 8 são compartilhados com pontos da rocha seca e da água profunda, que perderam um pouco de azul. A entrada 14 da moldura dá um brilho levemente rosado. A referência do Mesen mostra três cinzas neutros. As novas cenas conferem os índices dos sprites e as cores na memória do VDP. As linhas sobre a rocha continuam pendentes (B39).

## 26/12/2026 — Fundo da estação do mapa

A parede de 9994 tinha sete tons na origem e quatro na conversão. Como não há inimigos, as entradas 6, 7 e 8 da PAL1 ficam disponíveis para a parede. O amarelo do painel e as cores das portas permanecem reservados. Descartamos a primeira conversão por produzir faixas azuis. A atual preserva os sete níveis com tons mais claros e saturados que os do SNES. O gerador confere a quantidade de cores distintas. [Comparação no BlastEm](capturas/fundo-crateria-9.png) antes e após usar a estação. Suíte local e oito sessões passaram.

## 26/12/2026 — Pilar da sala com água

B46 resolvido. O [pilar em 95FF](capturas/cores-crateria-8.png) usa os quatro níveis de roxo da passagem das estátuas. A sombra azul compartilha o roxo mais escuro e o cinza da pedra usa o azul acinzentado. A perda de contraste medida pelo método abaixo caiu de 2,5% para 0,9%. O teste da ROM agora captura o pilar. A suíte local e oito sessões no BlastEm passaram. Os efeitos da água continuam pendentes (B39).

## 26/12/2026 — Contraste das salas de Crateria

A [estação do mapa](capturas/cores-crateria-9.png) preserva os sete tons da pedra. A [passagem das estátuas](capturas/cores-crateria-10.png) deixou de usar a paleta do poço. O metal usa quatro roxos, o dourado voltou e dois tons de bronze compartilham uma cor. O gerador verifica os níveis do VDP depois da conversão.

Contamos pares horizontais e verticais opacos no primeiro plano, excluindo portas e transparências. Entre pares distintos após arredondar cada canal original para o nível mais próximo de 0 a 7, a parcela que ficou da mesma cor caiu de 17,1% para 0,3% em 9994 e de 6% para zero em 965B. A medida não avalia matiz, fundo ou sprites. Em 95FF restam 2,5% (B46). Suíte local e oito sessões no BlastEm passaram.

## 26/12/2026 — Retorno do Zebbo

O bit 4000 da população leva ao marcador DAFF em A0:A3E0. A rotina 86:EF9F guarda a origem, e a lista 86:ECA3 espera 64 quadros antes de 86:EF10 chamar 86:F264. O porte associa o inimigo à explosão e ao item, se houver. O teste no BlastEm cobre morte sem item, coleta e expiração. A primeira medição perdeu dois quadros na Crateria 4. Reutilizar as colisões das portas até a próxima abertura recuperou quatro linhas de folga. Suíte local e oito sessões aprovadas.

## 26/12/2026 — Zebbo da Crateria 10

A população A1:89F2 posiciona o Zebbo no centro (136,184). O cabeçalho A0:F1D3 fornece energia 30, dano 20 e a caixa de 16 por 16. As listas B3:8A1D e B3:8A31 fornecem os seis desenhos. A paleta compartilhada aproxima os verdes com os tons disponíveis na caverna. A tabela de itens vem de B4:F254, com a chance de bomba de força transferida para a ausência de item.

Pela rotina B3:8890, o inimigo sobe, vira na altura de Samus e segue dois pixels por quadro. A subida foi arredondada para um pixel por quadro. Ao sair pela lateral, volta ao ponto inicial e espera 48 quadros. Quando morre, só retorna ao recarregar a sala. Falta verificar esse caso no original.

O núcleo testa a fronteira de 64 pixels, o voo, o intervalo e o relançamento para o outro lado. O BlastEm confirma a subida junto à planta. [Comparação](capturas/zebbo.png). A suíte local e as oito sessões passaram.

## 26/12/2026 — Yapping Maw na Crateria 10

A população em A1:89F2 contém uma Yapping Maw (E7BF) no centro (136,56), com parâmetros 112 e 0, iguais aos das plantas de teto da Crateria 3. O mapa usa o canto (120,40). O outro objeto é um Zebbo (F1D3), ainda pendente.

O teste entra diretamente no oeste, aproxima Samus e verifica o estado de ataque, a cabeça e os sprites dos segmentos após 18 quadros. [Captura do BlastEm](capturas/planta-crateria-10.png). Suíte local, oito sessões e 20 cenas aprovadas. A travessia de ponta a ponta não faz parte deste teste.

## 26/12/2026 — Câmera da estátua (965B)

A grade em 8F:9686 bloqueia a quinta tela. O objeto em 8F:825E libera essa tela pelo comando de 8F:968C quando Samus passa no bloco (84,12). A liberação dura até sair da sala. O porte verifica a posição dos pés e usa o deslizamento de até oito pixels por quadro.

[Captura antes e depois](capturas/camera-estatua.png). A câmera ficou em x = 1280 em vez de 1252. O teste usa a bola, explode dois blocos, verifica o pouso a 208 pixels e entra no túnel pela direita. A medição em quadro fixo pegava a bola ainda no ar. A suíte local e as oito sessões do BlastEm passaram. A travessia do restante da sala continua pendente.

## 26/12/2026 — Entrada da Crateria 10 (965B)

O estado 9668 fornece a arte, a colisão e os tetos das seis telas. A sala usa o mesmo fundo B899 da Crateria 3. O tanque fica em (1328,128). Os 28 blocos de espinhos formam nove grupos contíguos em ROM. O exportador aceitava oito, sem limite correspondente no jogo. Os 14 blocos destrutíveis usam as classes de tiro e bomba do porte. Pendências em B45.

O teste de vídeo abre a porta oeste, entra, verifica o tanque carregado e volta. [Capturas da travessia](capturas/crateria-10.png). O ponto inicial de teste foi corrigido para o piso elevado. O vetor de medições passou a reservar espaço para todas as salas. A primeira medição perdeu um quadro na Crateria 4. Testar o congelamento antes da atividade do inimigo na colisão recuperou duas linhas de folga. Suíte local e oito sessões do BlastEm aprovadas, com 18 cenas.

## 26/12/2026 — Terminal de Crateria (B44)

Caminhar contra o terminal em pé libera o mapa. O minimapa e a pausa usam 17 tiles adicionais para as áreas azuis. A exploração continua separada, em rosa. O desenho segue a grade de salas já cadastrada, inclusive onde ainda não há passagem jogável. A mensagem e o som usam recursos do porte. A sequência animada do SNES não foi reproduzida.

A suíte local verificou células desconhecidas, reveladas e visitadas. O BlastEm verificou a caminhada pela esquerda, a gravação na nave, a leitura da SRAM, a continuação e o início sem mapa. [Terminal](capturas/mapa-terminal.png) e [pausa](capturas/mapa-region.png). Persistência no [ADR 0011](adr/0011-mapa-de-crateria.md).

## 26/12/2026 — Sala do mapa (9994)

A Crateria 9 liga a porta leste da 98E2 à sala de uma tela da estação do mapa. A segunda camada começa depois dos blocos e dos bytes BTS nos dados descomprimidos do estado 99A1. O extrator preserva os pixels das duas camadas. A conversão para o Mega Drive agrupa tons para reservar as cores do HUD e da porta. Falta ativar o terminal (B44).

O teste abre a porta, atravessa, verifica a sala carregada e retorna. [Capturas da travessia](capturas/crateria-9.png). Suíte local, 31 arquivos gerados, oito sessões do BlastEm e 14 cenas aprovadas.

## 26/12/2026 — Câmera do poço da Crateria 7 (B35)

A grade de 8F:94B9 libera o corredor superior e o fundo central. Os objetos em 8F:81FE trocam as telas 1 e 4 com as listas de 94C2 e 94C7. O porte usa os pés da personagem nas linhas 15 e 12 dos blocos de 16 pixels, conserva o estado entre elas e reconhece entradas diretas no corredor e no fundo. O deslizamento de até 8 pixels por quadro segue o padrão do porte. O tempo exato da troca não foi comparado quadro a quadro com o SNES.

[Captura do BlastEm](capturas/camera-poco.png). Sobre o piso intacto, a posição vertical da câmera passou de 76 para 0. O teste quebra o bloco com o tiro, verifica o deslocamento na queda, a chegada à plataforma e as portas. Suíte local e oito sessões do BlastEm aprovadas.

## 26/12/2026 — Passos na chuva (B38)

Os quadros 3 e 8 da caminhada usam o par de respingos da margem também no Landing Site com chuva e na sala 948C. O teste do BlastEm confere os dois sprites na nave, a presença na Crateria 7 e a ausência na 6. [Comparação na nave](capturas/passos-chuva.png).

A leitura de vídeo agora aceita PAL1 só no centro piscante do minimapa. A captura da porta recua seis pixels para evitar a transição e verifica a ordem dos sprites sob a chuva. As 11 cenas passaram, assim como a suíte local e as oito sessões do BlastEm.

## 26/12/2026 — Limite da ROM (B40)

A imagem padrão usa 1.787.320 bytes antes do alinhamento e 1.835.008 depois. A margem até a SRAM é de 309.832 bytes. O limite continua em 2 MiB. A compilação agora valida uma cópia temporária antes de substituir a ROM. Uma falha induzida no alinhamento manteve o SHA-256 anterior e não deixou arquivo temporário. A suíte local e as oito sessões do BlastEm passaram sem perda de quadros.

Título original: Plano de portabilidade: Super Metroid → Mega Drive (MegaMetroid)

Plano para continuar o port de Super Metroid para Mega Drive / Genesis usando o [SGDK](https://github.com/Stephane-D/SGDK).
Cada etapa é pequena, testável no emulador e termina em **commit + push** (ver `AGENTS.md`).

Última revisão: 2026-11-02.

> **Nota (revisão da refatoração `codex/refactor-game-core`)**: o código dessa branch foi incorporado a esta. Avaliação: o núcleo (`src/core/`) é C portátil sem SGDK, em ponto fixo Q24.8, com colisão varrida por pixel, pool estático de projéteis, `src/game.c` como única camada SGDK e testes de regressão em `tests/` (`scripts/test.ps1`, exige MSVC/gcc/clang no host). Isso adianta as etapas 0.3, 0.4, 1.1, 1.2, 2.4, 4.1 e 4.2 e a câmera por zonas. As etapas ✅ acima foram validadas por compilação; o teste de comportamento no emulador ainda deve ser repetido a cada etapa. Não vale aproveitar: `dev` (versão anterior da mesma refatoração, com `player.c`/`physics.c` maiores), `0.54` (reescrita abandonada com arquivos vazios) e as cópias `better-org` / `working-v-col`.

## 1. Estado atual

**Já funciona**
- Cenário de Crateria (fg + bg) como `MAP` do SGDK, com scroll de câmera seguindo a Samus (`updateCamera`).
- Sprite da Samus (5x6 tiles) com animações parada / andando / pulando e flip horizontal.
- Colisão com tiles 8x8 (AABB horizontal + vertical) nas salas de Crateria 1 (288x156) e 2 (160x160).
- Rampas com tile 2 para a direita e tile 3 para a esquerda, incluindo subida e descida.
- Pulo (botão C) com gravidade e SFX PCM via XGM.
- Duas salas têm `room_def`; Crateria 1 é a inicial e ambas carregam pelo mesmo caminho de `game_init`.

**Limitações / dívida técnica atual**
- A ROM normal começa em Crateria 1. A porta leste leva à Crateria 2 e a oeste da Crateria 2
  volta; as demais portas do Landing Site ainda não têm sala de destino (6.5/6.6).
- As portas azuis abrem com um tiro, vermelhas com cinco mísseis (ou um super) e verdes só com
  super, com a tampa animada nos cinco quadros originais (6.6.3). Mísseis e supers já são
  selecionáveis por START desde a 4.3; o contador na HUD entra na 7.1.
- Zoomer, Skree, Ripper e Geemer têm arte, animação e spawn em sala (5.2); o Geemer anda em
  chão, paredes e teto (B3).
- A exportação de mapa e colisão ainda não é automática (6.2); mapas maiores pedem avaliação de RAM, ROM e streaming (6.4).
- A nave segue decorativa, sem plataforma, save/recarga ou escotilha interativa (fases 6/7).

## 2. Princípios

1. **Orçamento do hardware**: 64 KB de VRAM, 64 KB de RAM, 80 sprites (20 por scanline), 4 paletas de 16 cores, ROM até 4 MB sem mapper. Toda feature registra seu custo (tiles de VRAM, RAM, ciclos por frame).
2. **Fidelidade pragmática**: física e comportamento inspirados no Super Metroid, adaptados ao Mega Drive (tiles 8x8, 60 fps NTSC).
3. **Dados fora do código**: salas, colisão, inimigos e itens vêm de exportações em `res/` / `tools/`, não de arrays gigantes editados à mão.
4. **Incremental**: cada etapa deixa o ROM rodando.
5. **Commit + push a cada etapa testada e funcionando** (regra do `AGENTS.md`).

## 3. Roteiro por etapas

**Teste** = como validar (emulador, por exemplo BlastEm ou Gens KMod; `KLog` para debug).

### Fase 0 — Base e higiene

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 0.1 ✅ | Ambiente de build documentado | `docs/BUILD.md`: `GDK`, comando de build (`make -f %GDK%\makefile.gen`), emulador usado | `out/rom.bin` gerado a partir de clone limpo |
| 0.2 ✅ | `.gitignore` e limpeza | Ignorar `out/`, `git rm -r --cached out`; remover `src/better-org` e `src/working-v-col` | Build gera `rom.bin`; `git status` limpo após build |
| 0.3 ✅ | Corrigir bugs conhecidos | `stopSoundJump` (recursão), `control` movido para `.c` + `extern`, warnings | Build sem warnings; som de pulo toca e para |
| 0.4 ✅ | Usar `level_def` de verdade | Colisão lida pelo `level_def` (`game_init` aponta `MmWorld` para `level->map_collision`); `src/map.c` ficou só com `level_get` | Colisão igual à atual em Crateria 1 |
| 0.5 ✅ | Smoke visível no monitor secundário | Janela sem ativação; `--hidden` e fallback oculto | `SMOKE PASS` via GDB no `DISPLAY2` |

**0.5 Smoke visível no monitor secundário** ✅ (2026-10-18). BlastEm é
posicionado no monitor secundário sem ativação. `--hidden` força a execução
oculta; sem monitor secundário o teste permanece oculto. Validado no
`DISPLAY2` com `SMOKE PASS` via GDB.

### Fase 1 — Refatoração do núcleo

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 1.1 ✅ | Dividir `main.c` | `player.c`, `camera.c`, `collision.c`, `input.c`, `level.c` + headers em `inc/` | Comportamento idêntico no trecho inicial |
| 1.2 ✅ | Input por polling | `JOY_readJoypad` por frame (pressionado / segurado / solto), sem estado em `handleInput` | Andar, pular e soltar direção sem "travar" |
| 1.3 ✅ | Loop e tempo fixos | Loop único (`update` → `draw` → `SYS_doVBlankProcess`) e contador de frames | 60 fps estáveis |
| 1.4 ✅ | Debug overlay | Posição, velocidade, `is_on_floor`, tile sob os pés (ligado por `#define`) | Valores coerentes ao andar |

### Fase 2 — Movimento da Samus

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 2.1 ✅ | Máquina de estados | Parada, andando, pulando, caindo, agachada, bola, spin | Transições corretas em log |
| 2.2 ✅ | Física tabelada | Gravidade/aceleração/velocidades em subpixel (`fix16`); medidas em `docs/FISICA.md` | Altura e alcance do pulo medidos |
| 2.3 ✅ | Pulo variável | Soltar o botão corta o pulo; coyote time curto | Pulo curto vs. longo |
| 2.4 ✅ | Remover voo por d-pad | ↑/↓ passam a mirar / agachar | Samus não "voa" mais |
| 2.5 ✅ | Rampas robustas | Altura por coluna (45°, depois 22,5°); subir/descer sem quicar | Percorrer todas as rampas de Crateria 1 sem travar ou flutuar |
| 2.6 ✅ | Agachar e bola | Hitbox menor, animações, passagens estreitas | Entrar em túnel de 1 tile |
| 2.7 ✅ | Spin jump / wall jump | Pulo giratório; wall jump depois | Subir poço com wall jump |
| 2.8 ✅ | Física medida no original | Correções 2.8.1–2.8.5 entregues; limites de fidelidade em `docs/FISICA.md` | Valores do original fixados em `tests/core_test.c` |

**2.8.1 Pulo e gravidade** ✅. Saída 4,875 px/tick, gravidade 0,109375, queda até 5,03, como no
original: o pulo parado sobe 111 px e fica 92 ticks fora do chão. A saída fica 2 ticks parada (1 no
giro), soltar C zera a subida na hora e o ápice tem um tick em 0. Sem coyote time (o original não
pula depois de sair da borda). `mm_move` deixou de arredondar `y` quando a velocidade vertical é 0.
Teste: `physics()`, `variable_jump()` e `ledge_jump()` em `tests/core_test.c`; o smoke da ROM segura
C nos pulos e passa no BlastEm.

**2.8.2 Velocidades horizontais** ✅. Caminhada acelera 0,1875 por tick até 2,75 (11 ticks), soltar o
direcional desliza a 0,5 por tick, virar leva 7 ticks (com o empurrão de 1 px do original), a corrida
soma 1/16 por tick (+2 em 32 ticks), o ar tem 1,25 (pulo), 1,375 (giro) e 1,0/1,75 (queda), inverter
no ar freia e treme como no original, a bola rola a 3,25 e o pulo de parede deixa o direcional livre.
Só gira quem já se movia ao pular (também no deslize). Teste: `movement()`, `air_steering()` e os
demais em `tests/core_test.c`, com as sequências px a px medidas no Mesen (`scripts/sm_reference.lua`);
o smoke da ROM passa no BlastEm.

**2.8.3 Agachar, bola e pousos** ✅. As ações já existiam; esta etapa corrige a
fidelidade ao original, medida no Mesen: agachada permanece após soltar ↓,
independentemente da duração. ↑ ou C desfaz a bola sem impulso de pulo; no chão
termina agachada, e um novo ↑ levanta. A expansão respeita o espaço para agachar,
sem exigir que caiba em pé, e não permite pular agachada para dentro de um teto.
Transições: abaixar/levantar 3 ticks, morfar/desmorfar 6 (3 por quadro).
Pousos: normal 7 (5+2 por quadro), giro 1. Testes de referência no núcleo, nos
dois lados e sob teto baixo; teste da ROM no BlastEm pela API GDB. Medições e
limites restantes em `docs/FISICA.md`; hitboxes originais ficam para 2.8.4.

**2.8.4 Hitboxes** ✅. Perfil de colisão da Samus baseado nos raios arquivados:
10×42 em pé, 10×38 no pulo/queda, 10×24 no giro, 10×32 agachada, 10×14 em bola
e 10×20 mirando diretamente para baixo no ar. Pés são preservados no chão e
o centro nas mudanças aéreas, com deslocamento de 9 px ao morfar no ar observado
na referência. Expansões bloqueadas mantêm a caixa anterior até haver espaço;
pousos sob teto tentam a caixa agachada. A desmorfagem usa 10×32 durante sua
transição, antes de voltar à caixa do estado seguinte. `mm_samus_init` ativa o
perfil no jogo; caixas personalizadas continuam disponíveis para testes genéricos.
Teste: expectativas geradas das capturas versionadas, dois lados, passagens,
expansões bloqueadas, 72 superfícies de rampa e 80 mil ticks nos mapas reais;
ROM confere as seis dimensões pelo BlastEm via API. Sem nova execução do Mesen.
Limites dos quadros transitórios e custo em `docs/FISICA.md`.

**2.8.5 Feixe ✅ (2026-10-18).** Power Beam começa a 4 px/tick nos eixos
cardinais e 683/256 px por eixo na diagonal. Acelera 1/16 por eixo ativo antes
do movimento, inclusive no quadro do disparo (primeiro avanço: 4,0625 px ou
699/256 px por eixo). Mantidos os intervalos 15/25, três slots e impactos por
varredura. Seis novas capturas originais arquivadas; testes comparam trajetórias
e velocidades contra RAM salva e verificam direções, cadência e paredes finas.
ROM validada no BlastEm via API. Componentes herdadas do movimento da Samus
e da câmera do original ainda não são reproduzidas; detalhes em `docs/FISICA.md`.

### Fase 3 — Sprites e animação

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 3.1 ✅ | Pipeline de sprite | Pranchas originais → PNG indexado → `.res` (`scripts/extract_*.py`), convenções em `docs/SPRITES.md`. Extração feita e todos os `.res` compilam no `rescomp`; a Samus carrega no jogo desde a 3.2.1 | Sprite novo carrega seguindo o doc |
| 3.2 ✅ | Animações atuais com os sprites originais | Folha Dread substituída pelas poses de `res/images/samus-original-sgdk/poses`. Sub-etapas 3.2.1–3.2.7 concluídas, com commits próprios | Ver a tabela da 3.2 |
| 3.3 | Animações completas | Virar, mirar (cima/baixo/diagonal), agachar, bola, spin | Todas visíveis em sequência |
| 3.4 ✅ | Hitbox por estado | Perfil original por estado, entregue na 2.8.4 | Trocas junto a pisos, tetos e paredes sem penetrar tiles |
| 3.5 | Orçamento de VRAM | Alocação automática de VRAM / streaming de tiles do sprite | `SPR_showVRAMUsage` dentro do orçamento |
| 3.6 | Paletas da Samus | Varia/Gravity e ciclos de cor (charge, speed booster, screw attack, dano, Hyper Beam) por troca de paleta, sem tiles novos | Ciclos visíveis sem trocar tiles |

#### Detalhe da 3.2: o que o código já faz e que pose usar

Os relatos das sub-etapas abaixo preservam o histórico da importação dos
sprites. Tempos de agachar/bola/pousos e retenção da agachada foram refinados
na 2.8.3 em 18/10/2026; os valores atuais estão nessa etapa e em `docs/FISICA.md`.

Levantamento de `src/game.c` (`render`) e `src/core/world.c` / `weapon.c` em 2026-10-12. Antes da 3.2.1 existiam 3 animações (`ANIM_STAND`, `ANIM_WALK`, `ANIM_JUMP`) da folha Dread 40×48, com `SPR_setHFlip` para a esquerda. O tiro congelava a Samus no quadro `shoot_frame` de `ANIM_STAND` por 10 ticks. Poses no formato direita/esquerda; os números são os do jogo (`manifest_poses.csv`).

| Situação no código | Como está hoje | Poses novas (dir./esq.) | Sub-etapa |
|---|---|---|---|
| Parado (`STAND`) | `ANIM_STAND` | `01`/`02` | 3.2.1 |
| Andando / correndo (`WALK`, `run_extra`) | `ANIM_WALK`, timer encurtado na corrida | `09`/`0A` (10 quadros), mesmo encurtamento | 3.2.1 |
| Pulo parado (sem girar) | quadro 0 de `ANIM_STAND` | `4B`/`4C` na saída, `4D`/`4E` subindo e descendo (quadros por fase), `29`/`2A` só ao cair de borda, `A4`/`A5` no pouso | 3.2.2 |
| Pulo andando (`spin_jumping`) | `ANIM_JUMP` | `19`/`1A` (9 quadros); pouso `A6`/`A7` | 3.2.2 |
| Pulo de parede | `ANIM_JUMP` | `83`/`84`, seguido de `19`/`1A` | 3.2.2 |
| Som do pulo | `jump_sfx` em todo pulo, cortado no pouso | Só no pulo giratório e no de parede; o pulo parado fica sem o som de giro | 3.2.2 |
| Abaixar (`CROUCH`, hitbox já menor) | sem sprite: aparece em pé | `35`/`36` ao abaixar, `27`/`28` agachado, `3B`/`3C` ao levantar | 3.2.3 |
| Bola (`BALL`) | usa os quadros do giro | `37`/`38` ao entrar, `1D`/`1F` no chão (anima só com `vx` ≠ 0), `31`/`32` no ar (mesmos quadros na prancha), `3D`/`3E` ao sair | 3.2.4 |
| Mirar para cima parado | só no instante do tiro (`shoot_frame` 1) | `03`/`04`, enquanto ↑ estiver segurado | 3.2.5 |
| Atirar andando | congela na pose parada | `0B`/`0C` (canhão estendido, mantém o ciclo das pernas) | 3.2.5 |
| Mirar na diagonal andando (↑/↓ + direção) | congela na pose parada | `0F`/`10` (acima), `11`/`12` (abaixo) | 3.2.5 |
| Atirar agachado / mirar para cima agachado | pose parada; tiro sai na altura de quem está em pé | `27`/`28` com o tiro mais baixo; `85`/`86` para cima | 3.2.5 |
| Atirar ou mirar no pulo parado | pose parada | `13`/`14` (frente), `15`/(falta `16`), `17`/`18` (baixo), `69`/`6A` (diagonal acima), `6B`/`6C` (diagonal abaixo) | 3.2.5 |
| Atirar ou mirar caindo | pose parada | `67`/`68` (frente), `2B`/`2C` (cima), `2D`/`2E` (baixo), `6D`/`6E`, `6F`/`70` (diagonais) | 3.2.5 |
| Atirar no pulo giratório | corta o giro (`spin_jumping = 0`) e usa a pose parada | Mesmo corte; cai nas poses de pulo/queda com mira acima | 3.2.5 |
| Origem do tiro | fixa em `(x + 20, y + 22)` | Tabela por pose com a boca do canhão no quadro 64×64 | 3.2.5 |
| Sprite do tiro | tile 8×8 desenhado à mão (`src/beam_sprite.c`) | `weapons_power_beam` (8 direções; conferir no jogo que é o Power Beam) e `weapons_impact_*` ao bater na parede | 3.2.6 |
| Virar de lado | flip instantâneo | `25`/`26` parado; `2F`/`30` no ar (as faixas `43`/`44` agachado e `87`/`88` caindo usam os mesmos quadros) | 3.2.7 |

**3.2.1 Base** ✅. Um script monta uma folha única do jogador a partir de uma lista de poses (todas têm 64×64, então cada linha da folha é uma animação) e gera o enum das animações. Também:
- A paleta passa a ser `pal_samus_power_suit` e sai o `SPR_setHFlip`.
- O sprite é desenhado em `(x − 12, y − 11)`, para que os pés (linha 58, a última com pixel, cai na linha `y + 47`, a última da hitbox `{8, 8, 32, 48}`). Câmera, hitbox e física não mudam.
- O `player_sprite` (folha Dread) sai do `resources.res`.

Feito: `scripts/build_player_sheet.py` gera `res/images/player/samus_sheet.png` e `inc/player_anim.h` (ver `docs/SPRITES.md`). Ficam provisórios até as sub-etapas seguintes: tiro e mira congelam no quadro parado (a 3.2.5 traz as poses de mira), e o pulo parado usa a pose parada (a 3.2.2 separa o pulo).

Teste: `tests/rom_smoke.c` (`-SmokeTest`, entrada roteirizada) passa com a folha nova, e as capturas do BlastEm mostram a Samus andando para os dois lados, sem troca de cor. Parada à direita também conferida; parada à esquerda só pela captura final.

**3.2.2 Pulos** ✅. O pulo parado tem pose própria em cada fase: saída (`4B`/`4C`, 5 ticks), subida e descida (`4D`/`4E`, com quadros controlados pela fase do salto desde 18/10/2026; `29`/`2A` ficam para a queda de borda) e pouso (`A4`/`A5`, 10 ticks, que termina ao começar a andar). O giratório gira em `19`/`1A` e pousa em `A6`/`A7` (15 ticks). O chute de parede mostra `83`/`84` (10 ticks) e depois gira. O som de giro toca só nos pulos que giram. As poses são calculadas no núcleo (`MmPose` e `pose_timer` em `src/core/world.c`), e o `render` só escolhe a linha da folha. O tiro no ar continua congelado no quadro parado até a 3.2.5. Teste: `poses()` em `tests/core_test.c`; `tests/rom_smoke.c` confere os dois pulos na ROM, e as capturas do BlastEm mostram o pulo parado e o giratório.

**3.2.3 Agachar** ✅. Pose de abaixar (`35`/`36`, 5 ticks), agachada em loop (`27`/`28`) e levantar (`3B`/`3C`, 5 ticks, que termina ao começar a andar). O teto que mantém a Samus agachada continua valendo. Tiro agachado segue no quadro parado até a 3.2.5. Teste: `crouch_poses()` em `tests/core_test.c`; `tests/rom_smoke.c` agacha e levanta na ROM, e a captura do BlastEm mostra as três poses.

Correção depois do teste no emulador: a agachada flutuava 11 px (e abaixar/levantar 3 px), porque a prancha original põe essas poses mais altas na caixa. `scripts/build_player_sheet.py` agora alinha os pés de todas as poses de chão na linha 58 (`GROUND_ROW`). Um toque de ↓ mantém a Samus agachada depois de soltar (`MM_TAP_TICKS`, 12 ticks); segurar mais que isso levanta ao soltar. Teste: `crouch_tap()` em `tests/core_test.c` e o trecho de agachar em `tests/rom_smoke.c`.

**3.2.4 Bola** ✅. Entrada por dois toques de ↓, no chão ou no ar (`MM_DOUBLE_TAP_TICKS`, 20 ticks entre os toques; um toque não morfa e apontar para baixo com o tiro não conta). Como no Super Metroid, ↓ com a Samus agachada também morfa, sem limite de tempo: antes, quem agachava com um toque e apertava ↓ de novo depois da janela não virava bola. Poses `MM_POSE_MORPH` (`37`/`38`, 10 ticks), `MM_POSE_BALL` (`1D`/`1F`) e `MM_POSE_UNMORPH` (`3D`/`3E`, 10 ticks); a bola só gira com `vx` ≠ 0, a 2 ticks por quadro. Os quadros da bola são alinhados um a um na linha 58 (`ALIGN_EACH_FRAME` em `scripts/build_player_sheet.py`), porque a extração deixava a bola subir e descer 1 px. A bola não atira e, se pular, continua bola. Teste: `double_tap()` e `ball_poses()` em `tests/core_test.c`; `tests/rom_smoke.c` confere as três poses na ROM, e a captura do BlastEm mostra curvar, rolar e descurvar.

**Correção do pulo de parede (2026-10-13).** Depois do teste no emulador: o pulo de parede saía com o direcional *contra* a parede e em qualquer pulo. Agora exige, como no Super Metroid, pulo giratório, parede encostada (até `MM_WALL_REACH` = 8 px) e direcional para o lado oposto; o impulso vai para o lado apertado, e a pose `83`/`84` passa a olhar para onde a Samus vai. Teste: `wall_jump_rules()`, `wall_climb()` e `poses()` em `tests/core_test.c`.

**3.2.5 Mira e tiro** ✅. O núcleo calcula `MmAim` a cada tick (frente, cima, diagonal acima, baixo no ar, diagonal abaixo), enquanto o direcional estiver segurado, com ou sem tiro. ↓ + direção no chão anda mirando na diagonal abaixo; ↓ sozinho no chão continua agachando. A pose de tiro (`shoot_pose_timer`) fica enquanto A estiver segurado e 10 ticks depois. `player_row()` em `src/game.c` escolhe a linha pela pose, mira, tiro e movimento: 15 ações novas (30 linhas), da tabela acima. Mirar ou atirar substitui as poses curtas (pouso, levantar), mas não a bola, o giro e o chute de parede. As linhas de andar compartilham o ciclo das pernas: trocar entre elas mantém o quadro. As tiras de mira da prancha começam com um quadro de transição, então a folha usa só o quadro mantido (`'03:1'` em `ANIMATIONS`); a pose `16` são os quadros 2–3 da tira `15`. `scripts/build_player_sheet.py` acha a boca do canhão em cada linha (o pixel cinza-verde mais distante na direção da mira) e gera `player_muzzle[]` em `inc/player_anim.h`; `mm_weapon_tick` recebe essa posição e traça do centro do corpo até ela, sem nascer dentro de parede. Teste: `aiming()` e `beam_from_muzzle()` em `tests/core_test.c` (que agora compila `weapon.c`); `tests/rom_smoke.c` passa pelas linhas de mira para cima, tiro andando, diagonal andando e diagonal no pulo, e as capturas do BlastEm mostram essas poses.

**3.2.6 Sprite do tiro** ✅. O tile manual foi substituído pelos oito quadros de
`weapons_power_beam`, escolhidos pela direção da velocidade. Os cinco quadros
laranja de `weapons_impact_r00` aparecem no primeiro contato com a parede,
por 10 ticks; colisão entre corpo e canhão também gera impacto. Cada entrada
do pool reserva quatro tiles e permanece ocupada até o impacto terminar.
`scripts/build_beam_sheet.py` gera as duas tiras com PAL3 compartilhada, sem
perda de cores (ver custo em `docs/SPRITES.md`). Teste: regressões do núcleo
com gcc, `beam_impacts()` para contato varrido/expiração/saída da tela, build
SGDK e `SMOKE PASS` no BlastEm, incluindo os cinco quadros do impacto na ROM.

**3.2.7 Virar** ✅. Três quadros de dois ticks, medidos no Mesen (`turn`,
`turn_moving`, `air_turn_rest`): `25/26` no chão e `2F/30` no ar, escolhidos
pelo lado inicial. O núcleo guarda a duração visual separada da frenagem;
velocidades e transições físicas não mudam. O render retorna à pose normal
ao terminar e mantém prioridade para mira/tiro, bola, giro e chute de parede.
Teste: `turn_animation()` no núcleo; a ROM confere as quatro tiras e seus três
quadros, com `SMOKE PASS` via API GDB do BlastEm. Custo em `docs/SPRITES.md`.

**Fora da 3.2.** Ficam para a 3.3:
- Mira diagonal parado (`05`–`08`) e agachado (`71`–`74`): no SNES vem de L/R, e o controle de 3 botões não tem botões livres. **Decidido:** no controle de 6 botões, L = Z (mirar para baixo) e R = Y (mirar para cima); X fica livre para cancelar item. Implementado na 3.3.1 abaixo.
- Saída e duração da pose do wall jump: duração visual corrigida na 3.3.2 e saída física na 3.3.3.
- Moonwalk (frontal no chão na 3.3.5; diagonais e salto pendentes), pouco HP, space jump e screw attack. Pouso atirando (`E6`/`E7`) entregue na 3.3.4.

**3.3.1 Mira diagonal de seis botões** ✅ (2026-10-21). Y mira acima e Z abaixo,
sem andar ou desfazer a agachada. Y+Z juntos retornam à mira do direcional.
As poses 05–08 e 71–74 entram na folha, com pés alinhados e origem do tiro gerada
por pose. Testes do núcleo cobrem ambos os lados e posturas e soltura;
a ROM confere as oito linhas e direções dos tiros no BlastEm via GDB.
A etapa 3.3 continua aberta para a revisão do wall jump e demais animações listadas.

**3.3.2 Animação do wall jump** ✅ (2026-10-22). A referência versionada
`wall_open`, quadros 342–421, mantém a pose 83: quadros iniciais 0/1 por cinco
ticks cada, depois ciclo 3–10 com durações alternadas de 3/2 ticks. O núcleo
conserva a pose enquanto gira no ar; o render usa os dois desenhos de 83/84 e
os oito desenhos do giro, com quadro escolhido pela simulação. A caixa de
38 px permanece até interromper o chute. Testes comparam os 80 quadros do cache
nos dois sentidos, no host e na ROM, incluindo saída por tiro e pouso.
Limites: o original medido chuta para a direita; aplicar o mesmo tempo à
esquerda é uma decisão simétrica do port. O primeiro tick original tem caixa
transitória de 24 px e saída sem deslocamento; esses detalhes físicos ainda
não foram reproduzidos. A 3.3 segue aberta para as demais animações.

**3.3.3 Saída do wall jump** ✅ (2026-10-22). O primeiro tick arma o impulso
sem mover nem aplicar gravidade; a aceleração lateral começa no seguinte,
com 0 / 0,75 / 1,375 px por tick conforme o cache `wall_open`. A caixa inicial
é 24 px, expandindo para 38 px no tick seguinte quando há espaço. Host e ROM
conferem velocidades nos 80 quadros dos dois sentidos, posição inicial e caixas.
Sem novos recursos ou campos de RAM. A simetria à esquerda continua sendo uma
decisão do port; não se declara equivalência completa da trajetória.

**3.3.4 Pouso atirando** ✅ (2026-10-22). Poses E6/E7 substituem a pose
parada ao pousar de um pulo normal com tiro frontal. Duas novas medições
headless, arquivadas como `land_shoot_right/left`, confirmam cinco ticks no
quadro 0 e dois no 1 nos dois sentidos. Mira mantém sua direção; começar a
andar cancela o pouso. O smoke compara os sete quadros do sprite com os dados
arquivados, nos dois sentidos, e confere essas saídas. Sem novos campos de RAM
ou reserva adicional de VRAM; quatro desenhos acrescentados à ROM. Moonwalk e
animações dependentes de energia/upgrades continuam pendentes.

**3.3.5 Moonwalk frontal no chão** ✅ (2026-10-22). Segurar tiro e a direção
oposta inicia as poses 4A/49, mantendo o canhão: um tick parado, depois 0,5 px
por tick; seis quadros com 16 ticks cada. Opção ligada por padrão para Samus
(`moonwalk_enabled`); corpos genéricos mantêm o comportamento anterior.
Duas capturas originais com a opção $09E4 ligada cobrem os dois lados, parada
e soltura do tiro. Host e ROM comparam 110 posições/quadros por lado; host
cobre também colisão, saída e opção desligada. O teste de andar atirando agora
vira antes de segurar o tiro. Custo: dois inteiros (4 bytes no 68000), doze
desenhos na ROM, sem aumentar a reserva de VRAM. Piso do smoke: 2 KB adicionais
só na ROM de teste. **Limites:** diagonais e transições BF/C0 de salto/virada
continuam pendentes; entrada com velocidade prévia, rampas e outras combinações
não foram comprovadas pela amostra de chão plano.

**3.3.6 Moonwalk diagonal no chão** ✅ (2026-11-05). As poses 75–78 (moonwalk mirando para cima/baixo em
diagonal) entram na folha como `MOONWALK_AIM_UP` (76/75) e `MOONWALK_AIM_DOWN`
(78/77), com os mesmos seis quadros e o mesmo ciclo de 16 ticks do frontal. O
`steer_moonwalk` aceita mira diagonal por qualquer um dos dois controles
(cima/baixo com direção, ou Y/Z de seis botões); soltar a mira volta à tira
frontal sem parar. O render escolhe a tira pela mira, com a boca do canhão
gerada por pose. Host cobre os dois lados, as duas miras, a troca de mira sem
parar e a volta ao frontal; o smoke confere as duas tiras diagonais e o quadro
na ROM. Custo: quatro linhas na folha (24 desenhos de 64×64 na ROM), sem campo
novo na struct do jogo e sem aumentar a reserva de VRAM (máximo da folha
inalterado). **Limites:** velocidade e ciclo do diagonal reaproveitam a medida
do frontal sem medição própria no original (o save state do Mesen não está
nesta máquina); transições de salto/virada BF/C0/C1–C4 não têm arte extraída
(não entram na folha) e continuam pendentes. Pouco HP, space jump e screw
attack também continuam pendentes: space jump e screw dependem de upgrades
(7.3) ainda não implementados, e pouco HP usa tiras `xx` sem número de pose na
prancha, que o extrator não endereça por pose.

**3.3.7 Moonwalk no salto (BF/C0)** ✅ (2026-11-05). As poses BF/C0 ("moonwalking
- turn/jump") e C1–C4 (com mira) são aliases das tiras de virada na prancha
(`25/26` e `8B–8E`): a regeneração da prancha (redownload do asset 182270 do
Spriters Resource, 6496×4384) foi idêntica à versionada, confirmando que a arte
da transição já está na folha como `TURN`. Indo do guia técnico público do
moonwalk (wiki.supermetroid.run/Moonwalk, não medido no original): pular no
moonwalk frontal solta o tiro, dá um pulo normal (sem giro) para trás e vira
de lado durante o voo. O núcleo marca `moonwalk_jump`, zera o giro e arma a
pose de virada por seis ticks no rosto antigo; o render mostra `TURN` no chão e
`TURN_AIR` no ar, mesmo com o tiro segurado (a virada aérea rearma a pose, como
nas viradas comuns). Host cobre os dois lados, a saída do flag e o pulo
diagonal com giro (C1–C4 ainda sem linhas na folha); a ROM confere tira e
quadro após cada VBlank. Custo: um inteiro (4 bytes no 68000), sem tiles,
sprites ou paletas novos. **Limites:** comportamento qualitativo sem medição
própria (o save state do Mesen não está nesta máquina); física de Moonfall
(queda sem teto) fora do escopo; transição do moonwalk diagonal (C1–C4)
continua pendente.

**B8 Giro reiniciando na troca de direção** ✅ (2026-11-05). Relato do usuário:
alternar esquerda/direita no pulo giratório parecia trocar para o pulo comum e
encerrava o giro. Sondas no núcleo (piso plano e mapa real da Crateria 1, com
`mm_body_init` e `mm_samus_init`, alternância a cada 1–30 ticks) nunca perderam
`spin_jumping` nem a pose `SPIN` no ar: estado, pose e velocidade já estavam
certos. A reprodução veio na ROM, com o cenário `spin_alternate` no smoke
(`tests/rom_smoke.c`): pulo giratório alternando a cada tick e a cada 5 ticks na
Crateria 1, conferindo estado, pose, linha renderizada e avanço do quadro do
sprite. Antes da correção, o quadro nunca passava de 0 na alternância. Causa: a
virada troca a linha da tira (19/1A, nove quadros cada) e o `SPR_setAnim` do
SGDK reinicia quadro e temporizador; como a virada ocorre a cada ~4 ticks e o
quadro dura 5, a rotação congelava no quadro 0. Correção no `render()`
(`src/game.c`): os quadros do giro são pilotados pelo relógio da simulação
(`spin_frame`/`spin_ticks` em `Game`, `inc/game.h`), como já eram os do
moonwalk, na mesma cadência do sprite (cinco ticks por quadro, lidos do
`frame->timer` da definição) e sem divisão por variável no 68000. Host e ROM
passam; ROM padrão rebuildada em `out/rom.bin` (1.572.864 bytes, checksum
D3ED). **Limites:** o relato dizia "pulo comum", mas a apresentação congelada
era o quadro 0 da tira do giro (pose embutida), não a pose 4D; estado e pose
nunca trocaram em nenhuma sonda. Sem medição no original da cadência do giro
com troca de direção (o save state do Mesen não está nesta máquina).

**Sala a oeste do Landing Site (92B3)** ✅ (2026-11-05). O grafo em
`rooms/world.json` ligava o Landing Site à sala `92B3` (cinco telas, mapa
`[18, 2]`), mas essa sala ainda não existia no catálogo. O mapa de Crateria
salvo pelo usuário em
`res/images/referencias-spriters-resource/139029-crateria-map.png` foi
recortado na região correspondente (1280×256 px); a arte do terreno foi
remapeada para a paleta da sala existente, com céu, emendas e cascas de porta
transparentes, e a colisão 160×32 foi derivada da imagem. O novo
`rooms/crateria_3.tmj` declara a porta leste (link 0, para o Landing Site) e a
porta oeste (link 1, ainda sem destino), uma zona de câmera para a sala inteira
e quatro Skrees pendurados em `(240, 64)`, `(496, 64)`, `(752, 64)` e
`(1008, 64)`. O Zoomer de teste junto ao spawn do Landing Site foi removido de
`rooms/crateria_1.tmj` (ficaram Skree e Ripper). Após gerar as fontes com
`scripts/export_rooms.py`, o catálogo passou a ter três salas
(`ROOM_CRATERIA_3`): a porta oeste do Landing Site abre e chega em
`(1216, 112)`, e a porta leste da nova sala volta ao Landing Site em
`(24, 624)`. `scripts/test.ps1` passou, com as verificações atualizadas em
`tests/check_rooms.py`, `tests/check_assets.py` e `tests/core_test.c`; o smoke
do BlastEm passou depois que `tests/rom_smoke.c` passou a criar o Zoomer de
teste explicitamente (helper `ensure_zoomer`) em vez de depender do spawn da
sala.

**Correção — porta oeste inferior (92FD)** ✅ (2026-11-06). Ao testar no jogo, a
porta acessível pelo chão do Landing Site (a oeste inferior, link 0, nó
`92FD`) ainda dizia "sala em construção": a sala criada antes era a `92B3`
(porta oeste superior). A `92FD` foi recortada do mesmo mapa de Crateria
(1280×1296 px em `[18, 4]`, cinco telas; a arte original teria mais de 1000
tiles únicos e não cabe na VRAM da sala, então o terreno foi desenhado como
silhueta com 11 tiles a partir da colisão derivada da imagem) e adicionada como
`Crateria 4` (`rooms/crateria_4.tmj`), com as sete portas do grafo (só a leste
para o Landing Site está ligada; as demais já ficam desenhadas, sem destino) e
quatro Skrees no poço vertical. A porta oeste inferior do Landing Site agora
liga para `(1216, 112)` e volta para `(24, 1136)`; `scripts/test.ps1` e o smoke
do BlastEm passaram, com ida e volta nas duas portas oeste.

**Correção — arte e colisão da 92FD** ✅ (2026-11-06). Relato do usuário: a sala
estava "toda errada", no visual e na colisão. A Crateria 4 era uma silhueta verde
chapada (10 tiles) com contorno em degraus de 8 px, e sua colisão só tinha sólido e
aberto, sem rampas. A causa do atalho estava registrada de forma errada: a arte
real não cabe porque o tileset compactado é descompactado na heap (~18 KB livres),
não por falta de VRAM (872 + 44 tiles cabem nos 968 disponíveis). O recorte original
está no mapa salvo em `(3328, 1024)` px (as coordenadas do mapa são as de `world.json`
menos 5 telas em x; a `92B3` está em `(3328, 512)`, e as duas batem em 100% dos pixels).
`scripts/build_crateria_west_lower.py` gera agora a arte (cores a 3 bits nos slots de
PAL0 da Crateria 3, ar e cascas de porta transparentes, metal fora do vão das portas
vira rocha) e a colisão da mesma máscara: sólido com 50% ou mais de terreno (grama não
conta), rampa quando o chão sobe ou desce 3 px ou mais ao longo do tile em passos de
até 2 px por coluna sobre rocha: 71 rampas no resultado final. A `crateria_2`, mesma
caverna, tem 94; na primeira versão do critério (88 rampas, com a grama contando como
sólido) 79 coincidiam em posição e tipo com as dela, deslocadas 1 tile, o que apoia o
critério, mas não foi remedido no resultado final. `export_rooms.py` passou a gravar o tileset de primeiro
plano sem compressão (`NONE`); o `HEAP_LARGEST_BLOCK` do smoke subiu de 9834 para
10916 bytes. Fora do escopo: a `crateria_2` continua a substituta da `93AA`
(B10). Validação: `scripts/test.ps1` (66 verificações, com o novo `--check`) e smoke
do BlastEm (`MM_SMOKE_RESULT=1`, falha `0x0`, ida e volta nas portas das salas 3 e
4), mais captura da VRAM da sala 4 no BlastEm.

**Correção — plataforma, porta e fundo da 92FD** ✅ (2026-11-06). Segundo relato: a
colisão de uma plataforma não batia com os tiles, a porta renderizava errado e o fundo
não parecia o original. (1) Plataforma: a colisão excluía a grama, mas a grama faz parte
do chão (a Samus ficava ~14 px afundada nela, com a colisão em y=824 e a grama desde
y=810). Agora a grama conta como sólida, exceto até 64 px ao lado de uma porta, para o
chão ficar nivelado com a soleira e o ponto de chegada continuar livre. (2) Porta: o
sprite da porta e os inimigos usam as cores do PAL1 do Landing Site, e as salas 2, 3 e 4
carregavam outro PAL1 (`bg-2.bmp`, 4 cores): a porta saía azul-marinho. O fundo foi
recolorido para essa paleta (`scripts/build_crateria_bg.py`; as quatro cores existem lá
com o mesmo valor de 3 bits). Os restos de moldura de porta fora do vão (barras verdes
chapadas) agora usam o tile de rocha mais comum. Uma primeira versão, copiando textura de
pixels vizinhos, subiu a arte para 1076 tiles: `game_room_fits_vram` recusou a sala e o
smoke travou sem falha registrada (ver `MEMORY.md`); com o padrão fixo são 877. (3) Fundo:
só a paleta foi tratada; o desenho do fundo da `92FD` no original segue sem referência
(B11). Validação: `scripts/test.ps1` e smoke do BlastEm passam; captura da VRAM da sala 4
com sprites mostra a porta com o metal e a tampa azul do Landing Site. Não validado em
jogo: a altura em que a Samus fica sobre a plataforma.

**Ambiente SGDK (2026-11-05).** O Cygwin do SGDK parou de iniciar nesta máquina
(`VirtualAlloc ... Win32 error 487`, `Couldn't reserve space for cygwin's heap`,
também em `make --version` fora do projeto): o MSYS do SGDK quer reservar o heap
em 0x60EA0000, endereço ocupado após uma mudança do Windows. Correção aplicada
nesta máquina (fora do repositório): backup de `D:/apps/sgdk/bin/msys-1.0.dll.orig`
e rebase 32-bit de todas as DLLs de `D:/apps/sgdk/bin` para 0x10000000 com o
rebase do MSYS2 (`C:/msys64/usr/bin/rebase.exe -4 -b 0x10000000 -T lista.txt`).
Além disso, o `sh` antigo segfaulta ao ser chamado pelo make antigo (fork com ASLR
moderno); a build roda com `SHELL=C:/msys64/usr/bin/bash.exe` no make, e o
padROM (`D:`) é feito à mão com `sizebnd.jar` + `finalize_rom.py`. Validação
desta etapa: `scripts/test.ps1` completo no host, build `-SmokeTest` pela via
acima e `SMOKE PASS` no BlastEm (acelerado, sem áudio, headless, 15,3 s,
0 VInts perdidos, incluindo as verificações das tiras diagonais), e ROM padrão
rebuildada em `out/rom.bin` (1.572.864 bytes, checksum 5B58).

**Lacunas da prancha.**
- A pose `16` (pulo parado, esquerda, mirando para cima) não tem faixa própria: são os quadros 2–3 da tira `15`.
- A faixa da `69` diz "Facing left - aiming up-right", provável erro de digitação ("Facing right").

> **Prioridade de 2026-10-12 atendida em 2026-10-18:** a 3.2 está concluída.
> Próxima pendência após 2.8.5: 3.3 (auditar e completar animações e mira).

#### Extração (revisão de 2026-10-12)

A primeira extração gerava uma paleta por PNG (365 paletas em 983 quadros), cortava o pivô, declarava um `SPRITE` por quadro, numerava os quadros sem a pose, descartava as paletas e quantizava recortes com várias paletas. O extrator foi refeito (ver `docs/SPRITES.md`):

- Uma tira por pose do jogo (165 poses, 792 quadros), com o número e o nome da pose transcritos das faixas da prancha (`scripts/data/samus_pose_labels.csv`).
- Quadros de 64×64 com pivô comum e esquerda/direita com arte própria (sem `SPR_setHFlip` na Samus).
- Paleta indexada fixa (Power Suit) com as cores originais do SNES; o `rescomp` converte no build. Trajes e ciclos são troca de paleta: 101 paletas extraídas.
- Morte, Crystal Flash e *missile fins* como efeitos com a paleta correspondente. Composições com várias paletas ficam como referência.
- `res/images/*-original-sgdk/` é versionado; só as pranchas originais ficam fora do Git.
- `scripts/extract_sheet_sprites.py` extrai armas, objetos/itens, portas, nave, HUD e inimigos.

Para a 3.2: o tamanho de quadro é 64×64 (8×8 tiles); com a Samus em pé, os pés ficam na linha 59. Se a hitbox atual (`collision_size`) assumir o sprite 40×48 da folha Dread, o deslocamento do sprite em relação à hitbox muda.

### Fase 4 — Tiros e armas

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 4.1 ✅ | Pool de projéteis | Array estático (sem `malloc`) com posição, direção, vida | 5+ tiros sem queda de fps |
| 4.2 ✅ | Tiro do canhão | Botão A (B ficou para a corrida), 8 direções, cadência, colisão com tiles | Tiro some na parede |
| 4.3 ✅ | Mísseis e super mísseis | Munição, seleção por START, arte 16×16 e paleta própria | Sem munição não atira |
| 4.4 | Beams | Charge, ice, wave como flags de equipamento | Cada beam altera sprite/dano |

*4.3.1 Núcleo* ✅ (2026-10-21). `mm_weapon_cycle` percorre beam → míssil → super, pulando o
compartimento vazio; o tiro carrega o tipo (`MM_SHOT_*`) até a tampa da porta. A física segue as
medições do original (`docs/FISICA.md`): míssil acelera 80 Q8.8 no cardinal e 70 na diagonal,
super 256 e 182, com dano 100/300 e cadência 10/20 ticks. Mísseis e supers não repetem ao segurar,
não têm tempo de vida e voltam para o beam quando a munição zera.

*4.3.2 Jogo* ✅ (2026-10-21). **START** troca a arma (X continua reservado para cancelar item no
controle de 6 botões); a folha `res/images/player/missile.png` traz os oito quadros do míssil e os
oito do super, em 16×16, e substitui a PAL3 do beam enquanto a arma está selecionada ou há tiro na
tela — por isso a troca de seleção espera o projétil e o impacto saírem da tela. Cada tipo toca seu
som (canal 3) e a troca toca um clique (canal 4). Munição e seleção atravessam a troca de sala.
Limites: o impacto do míssil usa o quadro do beam (sem arte própria nesta etapa; entra junto com
os efeitos de explosão), o super é um projétil único (três mísseis simultâneos no original ficam para
quando o pool for revisto), e o contador de munição na HUD entra com o HUD na 7.1. O carregamento
inicial de 5 mísseis e 0 supers é provisório até os itens coletáveis (7.2). Validação: `missile_weapon`
em `tests/rom_smoke.c` (START, paleta, quadro por direção, munição, porta azul abrindo com o míssil,
super e persistência na troca de sala) e `measured_missiles`/`missile_loadout` em `tests/core_test.c`.

### Fase 5 — Inimigos e combate

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 5.1 ✅ | Entidade de inimigo | Struct + tabela de comportamentos (ponteiro de função) | Inimigo andando e colidindo com o chão |
| 5.2 ✅ | Inimigos de Crateria | Zoomer, Skree, Ripper, Geemer (nesta ordem) | Cada um com IA e animação |
| 5.3 ✅ | Dano e vida | HP, invencibilidade, knockback, energia da Samus | Morrer e reiniciar a sala |
| 5.4 ✅ | Drops | Energia/míssil pequenos | Pegar aumenta contadores |
| 5.5 | Limite de sprites | Culling fora da tela; ≤80 sprites e ≤20 por scanline | Sala cheia sem flicker excessivo |

**5.1 Entidade de inimigo** ✅ (2026-11-01). O núcleo portátil `src/core/enemy.c` tem `MmEnemy`
(posição Q24.8, hitbox, vida, dano, direção), um pool estático de 16, `mm_enemy_spawn`,
`mm_enemy_rect` e `mm_enemy_tick`, que chama o comportamento por ponteiro de função
(`MmEnemyDef`). O comportamento provisório `walker` reusa `mm_move` (chão, paredes, rampas e
beiradas) com a gravidade do original; a velocidade de 0,5 px/tick e a hitbox 16x16 são
provisórias até a 5.2. `enter_room` inicializa o pool e cria os spawns da sala, e `game_update`
roda um tick por inimigo. Custo: cerca de 1 KB de RAM no `Game`. Sem arte, paleta ou animação;
isso entra na 5.2. Validação: `enemy_walker` no host (queda, caminhada, parede, beirada e pool
cheio) e no smoke do BlastEm através de `game_update`.

**5.2 Inimigos de Crateria** ✅ (2026-11-02). O Zoomer está completo: 15 HP, 5 de
dano, corpo 16x16 e velocidade provisória de 0,5 px/tick, comportamento de solo que cai, anda e
vira em paredes e beiradas, sprite de 24x24 com 6 quadros e spawn na Crateria 1. A arte original
foi remapeada para a PAL1 da sala e a entrada 15 das paletas de fundo virou amarelo
(224,224,0); a fusão das paletas de fundo e primeiro plano fica adiada até ser necessária.
O Skree também está completo: 15 HP, 10 de dano, corpo 8x12 e os valores do cabeçalho original;
ele fica pendurado girando as asas (quadros 0..3), prepara por 16 ticks quando a Samus passa
embaixo, mergulha na diagonal a 2 px/tick vertical e 0,5 px/tick horizontal (quadros 4..7) e
enterra no chão. O sprite 32x32 foi remapeado para a mesma PAL1. O Ripper também está completo:
200 HP, 5 de dano, corpo 8x4 e os valores do cabeçalho original; voa em altura fixa e vira nas
paredes, com sprite 24x16 de 3 quadros no ciclo A, B, A, C e spawn no corredor da Crateria 1.
O Geemer também está completo: 15 HP, 5 de dano, corpo 16x16, sprite 24x32 de 3 quadros
remapeado para a mesma PAL1 e spawn no alto da Crateria 2. Na B3 ele ganhou IA própria de
superfície (chão, parede e teto); o relato fica no fim desta seção.
Validação: `enemy_zoomer`, `enemy_geemer`, `enemy_skree` e `enemy_ripper` no host;
`enemy_zoomer_art`, `enemy_geemer_art`, `enemy_skree_art` e `enemy_ripper_art` no smoke.

**5.3 Dano e vida** ✅ (2026-11-05). O contato com inimigos ativos tira sua energia
(`mm_health_hit`, 96 ticks de invulnerabilidade), joga a Samus para longe (2 px/tick na horizontal
e 3 px/tick para cima, 8 ticks de stun sem direção) e, a 0, reinicia a sala na entrada com a
energia cheia (`restart_after_death`).
**Correção encontrada na validação:** o arremesso não se movia — o `mm_tick` seguinte recalculava
o `vx` a partir da direção e cortava a subida quando o pulo não estava segurado. O `MmBody` ganhou
`stun` (4 bytes): enquanto ele dura, o `mm_tick` ignora a direção, preserva `vx/vy` e deixa a
gravidade agir, e o dano zera o estado de corrida para o controle voltar do repouso. Teste
`knockback` no host (deslocamento durante o stun segurando o lado contrário, velocidade preservada
e controle de volta depois, nos dois lados) e `contact_damage` no smoke: dano de 5 (99 → 94),
`vx/vy` e timers no tick do impacto, deslocamento à direita com o direcional esquerdo segurado,
segundo toque bloqueado na invulnerabilidade e 89 depois dela, e morte com retorno ao spawn
(256, 1176), energia cheia e pool de inimigos recomposto. **Limites:** não há efeito visual de dano
nem SFX de dano (8.2/3.6, fora desta etapa).

**5.4 Drops** ✅ (2026-11-05). O tiro que zera a vida do inimigo deixa um drop no centro da caixa
dele (`mm_drop_spawn` alterna energia/míssil; sem capacidade de míssil sai energia), que dura
600 ticks e pisca nos últimos 2 s. Tocar recolhe: `+5` de energia e `+2` mísseis, ambos até o
limite, e o HUD acompanha pelo estado já recalculado quando muda. A arte do míssil segue
provisória (esfera vermelha de `scripts/build_drop_sprite.py` com cores da PAL2, sem banco novo);
a de energia passou a ser a orbe roxa original animada (`objects_item_r04`, quadros 3..6, oito
ticks por quadro). Os valores/alternância/duração ainda não são as tabelas do original. Validação: `drops` no host e
`drops_on_screen` no smoke — matar um Zoomer agachado (o feixe em pé voa por cima do corpo
16×16), sprite visível no centro do inimigo com quadro/posição/profundidade da sala, pegar
energia até o teto (97 → 99) e míssil até a capacidade (4 → 5) com o sprite sumindo, e o
terceiro drop expirando.

**Ajuste de playtest (2026-11-05).** A orbe verde provisória da energia virou a orbe roxa original
animada descrita acima (o usuário a reconheceu do original; o míssil segue provisório). Na
primeira remapagem a orbe ficou vermelha: o magenta claro fora para o vermelho da PAL2 e o
magenta médio para o índice transparente dela — a folha da energia agora está na PAL0 (magenta e
roxo suave), e a paleta só é trocada junto com a definição, para não custar quadros no cenário
de giro atirando. O HUD já
mostrava a arma ativa, mas o jogador não achou o botão do míssil: o **X** do controle de 6 botões
passou a alternar a arma como o **START** (`game_frame`), e o `README.md` passou a dizer isso,
dizendo também que **A** dispara a arma selecionada. A impressão de que a cor de um inimigo da
área inicial mudou virou a B9 no `BUGS.md` (a arte é remapeada para a PAL1 da sala; conferir em
jogo contra o original).

**B3 Geemer em paredes e teto** ✅ (2026-11-05). O Geemer saiu da IA de solo do Zoomer e ganhou
`geemer()` (`src/core/enemy.c`): patrulha no sentido rotacional chão → parede → teto → parede →
chão, a 0,5 px/tick. Um canto côncavo (célula bloqueada à frente) vira de superfície; uma borda
convexa (superfície que acaba sob o pé da frente) vira na mesma, como o Zoomer. Só a queda
inicial usa a física completa (`mm_move`); as corridas são retas e rampas não são seguidas.
A arte de parede (`res/images/enemies/geemer_wall.png`) é a folha do chão girada 90° por
`scripts/build_geemer_sprite.py`, espelhada para a outra parede; no teto a folha do chão usa
`VFlip`. Os dois sprites têm 12 tiles, então a troca de definição no render não pede VRAM maior.
Custo: 8 bytes de RAM por inimigo (`surf`/`surf_dir`), 12 tiles de VRAM e a folha de parede na ROM.
Validação: `enemy_geemer` no host (circuito completo e virada em buraco) e `enemy_geemer_art`
no smoke (definição e `VFlip` por superfície). **Limites:** sem medição do original em paredes e
teto: velocidade e transições valem a hipótese da patrulha neste porte, e a arte de parede é uma
rotação da folha do chão, não os quadros originais de parede (que não vieram na extração).

**B2 Paleta do míssil** ✅ (2026-11-05). Com o míssil selecionado, a paleta dele tingia os tons
da nave nos índices 10–15 da PAL3. `scripts/build_missile_sheet.py` agora parte da paleta do beam
e põe as cores do míssil só nos índices 0–9, salvo os dois verdes, que vão para os slots 14 e 15
do beam (as mesmas cores). Os índices 10–13 ficam iguais aos do beam/nave e a aparência do míssil
não muda (as cores de hardware e a transparência são conferidas contra as folhas originais).
Validação: `tests/check_assets.py` (PAL3 10–15 igual à do beam e índices proibidos) e
`missile_weapon` no smoke (CRAM conferida com o míssil selecionado). Sem novos recursos; custo
zero de RAM/VRAM.

### Fase 6 — Salas, portas e mundo

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 6.0 ✅ | Integração visual do Landing Site e da nave | Cenário da referência, céu original, quatro portas azuis fechadas, blocos e nave estática | Seis vistas da ROM verificadas pela VRAM/CRAM no BlastEm |
| 6.0.1 ✅ | Revisão do scroll e relatos de física | Y contínuo no MAP; métricas de CPU/DMA/VInt e novas referências do original | Sem quadros perdidos nos dois saltos medidos; seis vistas validadas |
| 6.1 ✅ | Formato de sala | `room_def`: tilemaps, colisão, spawn, inimigos, portas, zonas de câmera e tamanho | Crateria 1 e 2 inicializadas pelo carregador comum |
| 6.2 ✅ | Ferramenta de exportação | Script (Tiled → `.c`/`.res`) para colisão, spawn, câmera, portas e inimigos | Regenerar sala sem editar array à mão |
| 6.3 ✅ | Transição de sala | Portas, fade, trocar tiles, mapas, paletas e colisão | Crateria 1 → 2 e volta |
| 6.4 ✅ | Limites de ROM/RAM/VRAM | Medir os orçamentos, recusar sala que não cabe na VRAM, provar que a troca não vaza heap; formato da colisão decidido | Sem estouro em salas grandes |
| 6.5 ✅ | Mapa do mundo | Tabela de salas e conexões de Crateria, extraída do original e embutida na ROM | Percorrer a região inteira (no grafo; salas jogáveis conforme forem construídas) |
| 6.6 | Portas e blocos (6.6.1 núcleo ✅, 6.6.2 jogo ✅, 6.6.3 arte ✅, tempos medidos) | Portas azul/vermelha/verde, blocos destrutíveis | Abrir com o tiro correto |

**6.0 Integração visual antecipada, incluindo a nave** ✅ (2026-10-18).
Antecipada a pedido do mantenedor. `scripts/build_landing_site.py` usa a sala
extraída da prancha nova de Crateria e a captura arquivada do céu no Mesen.
Restaurados paredes, vegetação, cavernas, plataformas e a base de blocos;
integradas quatro portas azuis fechadas e `starship_hatch_00` em (1057,1101),
com origem conferida na captura original (precisão de um pixel). Nave e portas
são tiles do cenário, sem consumir sprites de hardware adicionais.

As quatro paletas são compartilhadas por tile; as cores de objetos sofrem
aproximação, enquanto as cores efetivas do feixe/impacto são preservadas.
O céu acompanha o scroll vertical e repete a cada 512 px. Mantidos o spawn,
a grade de colisão e os limites atuais de 2304×1248; esta entrega é visual.
Não inclui plataforma/colisão da nave, escotilha, save/recarga, luzes, chuva,
transições, abertura de portas ou destruição. As interações continuam pendentes
nas fases correspondentes. Não se declara equivalência completa ao SNES.

Validação: regressões do host, build SGDK e `SMOKE PASS` no BlastEm via GDB.
`--capture-scenes` lê VRAM/CRAM/SAT pela API e confere cada pixel dos planos
e suas paletas em seis vistas: nave, quatro portas e base de blocos. Capturas
reconstruídas do vídeo ficam em `tests/out/blastem-*.png`. Detalhes e custo em
`docs/SPRITES.md`.

**6.0.1 Scroll contínuo e auditoria dos relatos** ✅ (2026-10-18).
O fundo recebia Y com módulo 512, causando redraw completo nas emendas e dois
VInts perdidos por salto nos cenários medidos. Passa a receber o Y contínuo:
zero VInts perdidos, DMA máxima de 912 bytes no normal e 1.032 no giro.
O smoke inclui os trajetos e recusa regressões. Repetição do horizonte também
confirmada no original na câmera alta; sem alteração arbitrária da arte.
Tiro segurado sem Charge repete no original; wall jump sustenta 1,375 px/quadro,
como o port. Poses/saída do chute permanecem na 3.3. Referências e limites em
`docs/FISICA.md` e `docs/SPRITES.md`; cache reutilizável sem novas sessões Mesen.

**6.1 Formato de sala** ✅ (2026-10-18). `level_def` passa a `room_def`,
com os MAPs, tilesets, paletas, colisão, dimensões, spawn, zonas de câmera,
spawns de inimigos e descritores de portas. Crateria 1 registra as quatro
portas azuis visuais com posições conferidas; destino fica sem conexão até a
etapa 6.3 confirmar rotas. As listas de inimigos continuam vazias até a fase 5.
Crateria 1 e 2 são inicializadas pelo mesmo `game_init` e catálogo `room_get`;
a ROM normal ainda começa na sala 1. Smoke do BlastEm iniciou cada sala em
processo/build separado e confirmou colisão e spawn válidos.

**6.2 Exportador de salas** ✅ (2026-10-20). `rooms/*.tmj` (Tiled) passa a ser a
fonte de cada sala; `scripts/export_rooms.py` gera `src/map_<id>.c`, `inc/map_<id>.h`,
`res/<id>.res` e o catálogo (`inc/map.h`, `src/map.c`). As duas salas atuais foram
convertidas dos arrays escritos à mão e a ROM resultante é idêntica byte a byte à
anterior (mesmo SHA256). O exportador valida o mapa e recusa dados inconsistentes.
Não foi aberto o editor Tiled: o formato segue a especificação JSON, mas a abertura
no programa ainda não foi conferida. Aseprite não é usado. Detalhes em `docs/BUILD.md`.

**6.3 Transição de sala** ✅ (2026-10-20). Encostar na faixa de 8 px da borda
externa de uma porta conectada (`mm_door_touched`, núcleo testado no host) chama
`game_change_room`: fade para preto (20 quadros), libera os mapas, recarrega
tiles, mapas, colisão e paletas da sala de destino, posiciona a Samus em
`target_spawn` mantendo o lado para o qual olha e faz o fade de volta. Música e
mecanismo de sprites seguem sem reinício; o tiro em voo é descartado.
A rota **Landing Site (porta leste) ↔ Crateria 2 (porta oeste) é provisória**:
serve para exercitar a mecânica; a topologia real do original ainda não foi
levantada (6.5). Naquele passo as demais portas ainda não faziam nada; desde a 6.6.2 elas
bloqueiam e abrem com tiro, mas as sem destino continuam sem levar a outra sala.
A Samus perde agachada/bola ao atravessar (reinicia em pé). Sem rolagem entre salas;
a abertura da porta por tiro e sua animação ficam na 6.6.

Validação: `doors` no núcleo; no BlastEm, a ROM atravessa a porta leste de verdade
(Landing Site → Crateria 2 → Landing Site), confere em cada chegada a
VRAM (tiles dos dois planos lidos pelo VDP), CRAM, colisão, posição, chão e lado;
uma porta sem rota não transiciona. Depois da ida e volta, as seis vistas do
Landing Site continuam idênticas pixel a pixel (`--capture-scenes`).

**6.4 Orçamentos e limites** ✅ (2026-10-20). Medido na ROM (BlastEm, smoke):

| Recurso | Medida | Folga |
|---------|--------|-------|
| VRAM de tiles do usuário | 1.005 tiles (depois do mecanismo de sprites e da fonte) | Landing Site usa 437 (fg+bg), Crateria 2 usa 121 |
| Heap (SGDK) | 26.972 bytes livres com o Landing Site carregado; maior bloco 9.962 | Três idas e voltas pelas portas devolvem todos os bytes |
| ROM | 1,44 MB de 4 MB | música 1,1 MB; colisão das duas salas 70,5 KB (44.928 + 25.600), cerca de 5% |

`game_room_fits_vram` recusa uma sala cujos tilesets não cabem na VRAM de usuário:
`game_change_room` devolve FALSE antes de tocar a sala atual e `game_init` falha com
mensagem, em vez de sobrescrever o mecanismo de sprites. O smoke confere a folga, o
vazamento e cada chegada. **Não há streaming de mapa**: a sala inteira entra de uma vez
(os MAPs do SGDK já rolam pelo tilemap sem carregar tudo) e a colisão é lida direto
da ROM. **Decisão:** manter a colisão em 1 byte por tile 8×8. Tiles de colisão 16×16
tirariam a precisão das rampas de 45° e da hitbox da Samus, e 2 bits por tile
(÷4, ~17 KB para as duas salas) só compensa se a ROM apertar; a conversão fica no
exportador (6.2), então trocar o formato depois não exige editar salas. O que pesa na
ROM são música e arte, não a colisão. Limite conhecido: o maior bloco livre do heap
(9,9 KB) é menor que o livre total (27 KB) e as futuras salas grandes precisam de
um par de MAPs que caiba nele; a medição por sala entra a cada sala nova no smoke.

**6.5 Mapa do mundo, em passos.**

*6.5.1 Grafo real de Crateria* ✅ (2026-10-20). `scripts/extract_world.py` lê do Super
Metroid original só os cabeçalhos de sala e as tabelas de porta (tamanho em telas, posição
no mapa da área e, por porta, parede, posição, destino e chegada) e grava `rooms/world.json`
(34 salas, 80 portas, sem bytes da ROM, arte ou colisão). A posição de uma porta na sala é a
chegada da porta par da sala vizinha; várias portas entre as mesmas duas salas são casadas em
ordem ao longo da parede. 29 salas se ligam ao Landing Site só por portas de Crateria; as outras
cinco (Forgotten Highway) só se alcançam pelo Wrecked Ship e por Maridia, e 12 portas saem da
região (Wrecked Ship, Maridia, Brinstar, Tourian). Só o Landing Site tem nome registrado: os
demais ficam pelo endereço do cabeçalho (`92FD`...) até serem conferidos. As quatro portas do
Landing Site no port batem com as do original (esquerda y=38 e y=70, direita y=22 e y=70, em
blocos de 16 px). Duas portas (`95D4`) não têm tampa de porta no original (posição 0,0).
Validação: `tests/check_world.py` (grafo simétrico, chegadas dentro das salas, alcançabilidade,
portas do Landing Site contra `crateria_1.tmj`, grafos inválidos recusados).

*6.5.2 Portas pelo grafo* ✅ (2026-10-20). Os mapas Tiled ganham a propriedade `world_node`
(Landing Site = `91F8`; Crateria 2, que é uma sala provisória do projeto anterior, passa a
representar a `93AA`, a sala vizinha da porta leste superior) e cada porta o `link` do grafo.
`target_room`/`target_x`/`target_y` saem dos mapas: o exportador deriva destino e ponto de
chegada de `rooms/world.json` e recusa porta na parede errada, fora da posição do original,
repetida ou ausente, nó repetido e `world.json` inválido. Só a porta leste superior do Landing
Site leva a uma sala construída; as outras três deixam de ser rota provisória e passam a ser
"vizinha ainda não construída" (sem efeito, como antes). Os arquivos gerados saíram idênticos
byte a byte, então a ROM não muda. Portas verticais ainda não têm ponto de chegada definido.

*6.5.3 Tabela na ROM* ✅ (2026-10-20). `export_rooms.py` gera também `inc/world_map.h` e
`src/world_map.c` a partir de `rooms/world.json`: `world_nodes[34]`, com endereço da sala
original, tamanho em telas, posição no mapa, sala do catálogo (`room`, ou `MM_NO_NODE` se
ainda não construída) e as portas (parede, posição, destino, porta par, região de saída).
O núcleo portátil `src/core/worldmap.c` oferece `mm_world_reach` (salas alcançáveis a partir de
uma sala), `mm_world_node_of_room` e `mm_world_consistent` (toda porta é respondida pela par,
na parede oposta). Validação: o teste do host percorre o grafo (29 salas a partir do Landing
Site, 5 no enclave da Forgotten Highway, limites de capacidade, grafo inconsistente recusado);
o smoke da ROM, no BlastEm, confere a tabela embutida, que toda sala do catálogo é um nó cujas
portas ela desenha e que uma porta é conectada exatamente quando a sala do outro lado existe.
**Limite:** só duas das 34 salas existem como mapa jogável (Landing Site e a substituta da
`93AA`); percorrer as demais no jogo depende de construí-las (arte e colisão), o que é trabalho
de conteúdo, não de mecanismo: cada sala nova entra como `.tmj` com `world_node` e `link`.

**6.6 Portas e blocos, em passos.**

*6.6.1 Núcleo de portas* ✅ (2026-10-20). `mm_door_cap` dá a tampa (a metade da porta do lado da
sala, 16×64 px); `MmWorld` ganha `solids`, retângulos que bloqueiam como parede por cima da grade
de tiles (Samus e tiros param neles pelo mesmo `mm_rect_blocked`). `src/core/doorlock.c` é a
máquina de estados: fechada, abrindo (11 quadros) e aberta; azul abre com qualquer tiro, vermelha
com 5 mísseis ou 1 super, verde só com super, e o que não serve é recusado. Tempos **medidos no original**
(Mesen, `scripts/sm_door_reference.lua`, arquivado em `tests/reference/super_metroid/door_open`): depois que o tiro
bate, a tampa passa por três formas de 6 quadros e some; a Samus anda no quadro em que ela some
(18 quadros após o impacto). As imagens são os quadros 0 a 4 de `doors_door_r00`. A medição
inicial dizia que só o bojo azul de 8 px mudava; a conferência da 6.6.3 mostrou que a faixa
que muda tem **16 px** (x=16..31): os quadros 3 e 4 também trocam o metal em x=16..23 e o
quadro 4 deixa o batente aberto. O cenário pode manter a porta fechada, mas a tampa precisa
cobrir os 16 px; a arte/animação entra na 6.6.3.
Limite: uma só porta, tiro sem carga, captura a cada 2 quadros. Naquele passo ainda não estava ligado
ao jogo (6.6.2: tiro abre a porta, travessia só com a porta aberta; 6.6.3: animação e arte;
depois blocos destrutíveis). Naquela etapa só a porta azul abria; desde a 4.3 os mísseis e supers
também abrem as portas vermelha e verde. Validação: `door_locks` em `tests/core_test.c`.

*6.6.2 Portas no jogo* ✅ (2026-10-21). A tampa de toda porta fechada entra em `MmWorld.solids` a
cada tick, então bloqueia Samus e feixes como uma parede. Um feixe que para sobre a tampa é o tiro
daquela porta (`mm_lock_shot` usa a caixa de 5×5 do projétil, porque o centro do impacto pode ficar
até 2 px fora da tampa): azul começa a abrir na hora, vermelha/verde esperam mísseis. A travessia
só é permitida com `MM_DOOR_OPEN`, depois dos 18 ticks medidos; durante a abertura a tampa continua
sólida. Ao entrar numa sala, a porta par da sala de origem fica aberta atrás da Samus: a ligação vem
do grafo do mundo (`RoomDoorDef.link` → `world_nodes[node].doors[link].peer`, exportado de
`rooms/world.json`), e a chegada posiciona a Samus com a porta de volta já livre. As portas sem
destino do Landing Site abrem com tiro mas não levam a sala alguma, como no original quando não há
sala construída do outro lado. Animação e arte da porta continuam na 6.6.3; até lá a tampa some
quando o estado vira aberto. Validação: `door_locks` no host cobre a caixa do tiro; no BlastEm, o
smoke comprova que a porta oeste sem rota bloqueia, abre com um tiro e deixa Samus na faixa sem
trocar de sala, e que a rota leste faz três idas e voltas: primeiro tiro abre a porta, chegada na
Crateria 2 com a porta par aberta, volta ao Landing Site com a porta leste aberta e heap estável.

*6.6.3 Arte e animação da abertura* ✅ (2026-10-21). A tampa virou sprite de **16×64 px** com os
cinco quadros 0–4 de `doors_door_r00` — fechada, três formas de abertura de 6 quadros e o
batente aberto —, desenhado por cima da porta fechada que continua no cenário. O sprite é
opaco: `scripts/build_door_cap.py` recorta a faixa x=16..31, converte os índices da folha para
a PAL1 do Landing Site (azuis 9/10/11, cinzas 3/6/8/12/13, rosa/realce 14) e preenche com o
índice 1 (preto opaco) os pixels transparentes, para o azul do fundo não vazar durante a
abertura. `mm_lock_frame` escolhe o quadro: 1 no impacto, 2 e 3 a cada 6 ticks, 4 aos 18 ticks,
quando a travessia libera. Porta da parede direita usa `SPR_setHFlip`. As tampas são criadas
antes de Samus e dos feixes, com `SPR_setAlwaysAtBottom` e profundidade explícita (portas
`SPR_MAX_DEPTH`, Samus `SPR_MAX_DEPTH - 1`, feixes `SPR_MAX_DEPTH - 2`), então Samus e tiros
passam na frente da tampa. Custo: 2 sprites de hardware e 16 tiles por porta; as oito portas
reservam 16 sprites e 128 tiles de VRAM, dentro da região de 420 tiles do `SPR_init()`.
**Limites:** portas verticais ficam ocultas (nenhuma sala construída tem uma); a PAL1 da
Crateria 2 não traz as cores de porta e sua área de porta é preta, então a tampa usa as cores do
Landing Site sem regressão visível ali. Validação: `door_locks` no host e, no BlastEm, o smoke
`door_art` confere visibilidade, quadro, espelhamento, posição e profundidade da tampa nos
quadros 1–4, além de manter ocultos os sprites de portas inexistentes. `SMOKE PASS`.

**Correção complementar de 6.6.2 (2026-10-22):** ✅ avisos de porta protegidos contra
interrupções de VBlank durante a escrita no VDP. Restaurado `ROOM NOT BUILT YET`
na porta leste inferior sem destino. O smoke entra e sai da borda três vezes,
confere o texto e sua remoção, o limite da sala e a ausência de troca de mapa.

**6.6.4 Fundo e prioridade das portas** ✅ (2026-10-22). Substitui a faixa
opaca de 16×64 pela porta completa de 32×64 com transparência real, remove a
tampa azul gravada no mapa pela máscara original e põe o metal à frente de
Samus na SAT. Corrige o retângulo preto que ocultava partes do cenário.
Custo: 32 tiles/porta, 256 reservados para oito portas, mesmos 16 sprites de
hardware e sem novos campos de RAM. Host verifica máscaras e fundo; smoke GDB
verifica oito vistas e a sobreposição de metal/Samus nos dois sentidos.
Corrige também a troca da PAL3 por DMA imediato, que corria com o VBlank e
congelava o BlastEm; agora vai pela fila do VBlank.
Blocos destrutíveis e demais limitações da 6.6 continuam pendentes.

### Fase 7 — Itens, progressão e HUD

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 7.1 | HUD (7.1.1 barra ✅; mini-mapa pendente) | Energia, mísseis, mini-mapa mínimo (plano WINDOW) | HUD estável durante o scroll |
| 7.2 | Itens coletáveis | Tanques de energia/míssil; o HUD mostra um quadrado por tanque (cheio/vazio), comparado com `tests/reference/super_metroid/hud/` | Coletar persiste na sala; quadrados na posição e na cor da referência |
| 7.3 | Upgrades | Morph Ball, Bombas, Varia, High Jump | Habilidades liberam trechos do mapa |
| 7.4 | Save em SRAM | Itens, posição e flags | Salvar, resetar, continuar |

**Atualização visual de 04/11/2026:** WINDOW agora cobre quatro linhas (32 px).
Correção distinta de oclusão nas portas horizontais: faixas locais de BG_A
cobrem a Samus nas bordas do túnel, sem priorizar toda a sala. Onze capturas
VDP do Landing Site validadas; Crateria 2 não tem readback específico desta
correção, e portas verticais/todas as poses permanecem sem cobertura visual.
Ícones nas linhas 1–2, tanques na linha 2, energia/contadores na linha 3.
Glifos pequenos branco/azul e fundo preto, sem o separador verde da prancha.
Avisos em português aparecem abaixo durante 120 quadros, sem substituir indicadores.
A PAL0 reserva seis posições; o terreno das duas salas mantém cada cor na precisão
do VDP, verificada por hash. PAL1/2/3 permanecem intactas. Mantidos os 37 tiles
(1.184 bytes), sem novos sprites; RAM: +64 bytes de células e +2 bytes do aviso.
O cache por estado e o traçado otimizado de disparo permanecem. Novas salas precisam
reservar essas cores; detalhes em `docs/SPRITES.md`. Mini-mapa segue pendente.

**Registro original da 7.1.1 Barra de status** ✅ (2026-10-28; leia a atualização acima).
O plano WINDOW cobria as três primeiras
linhas (24 px). Linha 0: tanques de energia (até 7); linha 1: `ENERGY` e os dois dígitos
de energia; ícones de míssil (3×2) e super (2×2) nas linhas 0–1, com os contadores ao lado
(3 e 2 dígitos); linha 2: avisos das portas. O ícone aparece quando a capacidade (ou o
contador) passa de zero e fica verde quando a arma está selecionada. `src/core/hud.c` monta
as células sem SGDK; `src/game.c` reescreve só as células que mudam. A barra é opaca e de alta
prioridade, e os sprites passam para baixa prioridade: ficam atrás da barra, como no
original, e na frente dos planos da sala.
**Paleta:** não há entrada livre (PAL3 guarda o tiro e os tons da nave), então a barra usa só
cores da Power Suit (PAL2), igual em todas as salas. O azul dos dígitos vira verde escuro.
Limite: efeitos que trocarem a PAL2 (3.6: trajes, dano, carga) também tingem a barra; a 3.6
deve separar isso, por exemplo com troca de cor por interrupção horizontal.
**Custo:** 37 tiles (1.184 bytes de VRAM) logo abaixo dos tiles de sprite, que saem do
orçamento das salas; a fonte opaca substitui a do SGDK no mesmo lugar; 74 bytes na struct do
jogo e 8 no `MmWeapon`.
**Validação:** `hud_cells` no host; no BlastEm, o smoke lê a tabela da janela, os tiles e a
CRAM pela API GDB, acompanha a troca de arma e a munição, e passa pela troca de sala.
`scripts/check_room_video.py` compõe a janela nas oito vistas e exige barra opaca, em PAL2
e acima dos sprites.
**Correção encontrada no caminho:** o clique de troca de arma usava o canal PCM 4, que o
XGM2 não tem, e corrompia o driver do Z80. Isso travava o BlastEm conforme o tempo de cada
quadro. Agora usa o canal 3.
**Pendências da 7.1:** mini-mapa; energia real e tanques vêm com a 5.3 e a 7.2.
**Bug antigo corrigido na B2:** com o míssil selecionado, a paleta dele sobrescrevia os tons da
nave nos índices 10–15 da PAL3. A folha do míssil usa só os índices 0–9 e os verdes da nave
(14–15). Ver o relato da B2 acima.

### Fase 8 — Áudio e polimento

| # | Etapa | Entrega | Teste |
|---|-------|---------|-------|
| 8.1 ✅ | Música | Tema de Crateria (XGM/XGM2) | Toca sem engasgar |
| 8.2 ⏭️ | SFX | Tiro, dano, item, porta | Canais PCM não se atropelam |
| 8.3 | Título / game over | Estados de jogo | Fluxo título → jogo → game over |
| 8.4 🔄 | Desempenho | Medir `SYS_getCPULoad` no pior caso | CPU < 100% |
| 8.5 | Release | ROM final, README com controles, tag de versão | Roda em BlastEm e em hardware real |

**8.1 Música (2026-10-13).** A trilha veio em MP3 (`res/sound/musics/`, local, fora do Git). O Mega Drive não decodifica MP3, e um MP3 não vira VGM/XGM (FM) automaticamente, então a música toca como PCM de 8 bits, 13,3 kHz mono, no canal 1 do XGM2. `scripts/convert_music.py` (precisa de ffmpeg e numpy) corta cada faixa em introdução, tocada uma vez, e corpo do loop, repetido pelo driver; os dois ficam em múltiplos de 256 amostras, para o `rescomp` não inserir silêncio no ponto do loop. O ponto de loop sai de uma autocorrelação (`--find-loop`). Landing Site: faixa 03, "Arrival on Crateria", com 19,2 s de introdução e loop de 66,7 s. Custo: 1,1 MB de ROM (a ROM foi de 256 KB para 1,4 MB). Com 4 MB, cabem só mais umas duas ou três faixas desse tamanho: para o jogo inteiro será preciso tocar a meia taxa (6,65 kHz), encurtar loops ou, melhor, refazer as músicas em FM (VGM/XGM). Teste: `tests/rom_smoke.c` confere o canal 1 tocando; no overlay de depuração (`MUSIC INTRO`/`LOOP`), a troca para o loop aparece entre 15 s e 24 s.

**8.2, primeira parte (2026-10-13).** Os efeitos originais estão em `res/sound/Sound-Effects/` (WAV 44,1 kHz estéreo; o `rescomp` converte para PCM de 13,3 kHz no build). Ligados ao que já existe: tiro (`beam_shot`, canal 3, no lugar do bipe do PSG), giro (`samus_flip`, canal 2, em loop enquanto a Samus gira, no lugar do antigo `jump.wav`) e pouso (`samus_land`, canal 2, que o giro libera ao pousar). O canal 1 fica para a música (8.1). Os outros efeitos (porta, dano, inimigo, item, mísseis, nave) entram com as etapas que os usam. Teste: `tests/rom_smoke.c` confere que o giro e o tiro tocam PCM na ROM.

**8.4 Desempenho, primeira parte (2026-11-04).** Para o relato de slowdowns nos saltos, o smoke
passou a perfilar oito cenários (folga em linhas de varredura, VInts perdidos e DMA). Só pular não perde quadros;
**pular atirando perde** (30 de 300 no Landing Site, 16 na Crateria 2). O `draw_hud` refazia as células todo quadro
(~25 linhas, cerca de um décimo do quadro) e agora só refaz quando o painel muda: CPU média de 70% para 60% parado
e de 76% para 65% no giro, perdas de 30 para 17 e de 16 para 9. Segunda parte: o quadro em que o
tiro nasce custava até ~150 linhas (traçado do canhão com multiplicações e divisões de 32 bits por passo); agora é
incremental e custa ~35, com os mesmos pontos de impacto. Giro atirando: de 17 para 2 perdas no Landing Site e de
9 para 0 na Crateria 2. **Ainda não resolvido:** sobram 2 quadros perdidos no Landing Site (build final). Medidas, passos e
próximo passo em [plans/desempenho-saltos.md](plans/desempenho-saltos.md).

## 4. Riscos e decisões em aberto

**Correção validada — pulo em rampas (2026-10-18).** A colisão de subida agora
precede a horizontal: o primeiro tick no ar deixava os pés na altura da rampa,
que era tratada como parede e zerava velocidade e corrida. `slope_spin_takeoff()`
cobre duas orientações, 64 posições subpixel e caminhada/corrida máxima. As
regressões do núcleo e a ROM passaram; `scripts/smoke_test.py` lê o resultado
pela API GDB do BlastEm, sem controle de interface. Ver [CHANGELOG.md](../CHANGELOG.md).

- **Tamanho dos mapas**: Crateria 1 tem 288x156 tiles de 8 px (2304x1248). Avaliar tiles de colisão 16x16 (4x menos dados) ou RLE para o restante do jogo.
- **VRAM**: cada sala precisa de tiles únicos suficientes junto com sprites; planejar tileset compartilhado por região.
- **Propriedade intelectual**: Super Metroid é da Nintendo. O projeto é de estudo/fã e não distribui ROMs. As pranchas originais ficam fora do Git; os recortes convertidos para o SGDK (`res/images/*-original-sgdk/`) são versionados por decisão do mantenedor.
- **Fidelidade da física**: medido no jogo original em 2026-10-13 (`scripts/sm_reference.ps1`, Mesen 2). A tabela de [FISICA.md](FISICA.md#medidas-no-super-metroid-original-mesen-2) lista o que bate e o que difere; falta decidir quais diferenças corrigir.
- **Sprite da Samus por partes** (medido em 2026-10-12): o `rescomp` só reaproveita quadros inteiros (iguais ou espelhados), e cada quadro guarda os próprios tiles na ROM. Com isso, as 165 poses ocupam cerca de 286 KB, e um banco de tiles compartilhado cairia para cerca de 78 KB. Separar tronco e pernas na linha 40 do quadro (como o Super Metroid faz) economiza 34% na corrida com mira: as pernas são iguais nas 4 miras. Na VRAM não muda nada, porque só o quadro atual é carregado. Decisão: usar quadros inteiros na 3.2 e reavaliar na 3.5 se a ROM apertar.
- **ROM > 4 MB**: exigiria mapper SSF.

## 5. Definição de "pronto" de uma etapa

1. Compila sem erros novos e roda no emulador.
2. O teste da tabela foi executado e passou.
3. `README.md` e `docs/` atualizados se a mudança afetar uso, controles ou formato de dados.
4. Etapa marcada como concluída neste plano.
5. **Commit** com mensagem clara e **push** para o remoto (regra em `AGENTS.md`).

## Etapas concluídas a partir de 22/12/2026

**8.2 SFX** ✅ (2026-12-22). `Game.sounds` junta os eventos do tick (`MM_SOUND_*`) e `play_sounds` os toca.
Canal 3: tiros, troca de arma, inimigo e porta. Canal 2: giro, pouso, dano e coleta. Dentro de um tick, o
último som de um canal vence, por isso as chamadas vão do menos ao mais importante. Uma coleta no meio do
giro toma o canal; o laço do giro volta quando ela acaba. A nave não tem som porque ainda não tem ação.

**3.5 Orçamento de VRAM e 5.5 Limite de sprites** ✅ (2026-12-22). O motor de sprites do SGDK já envia só o
quadro atual da Samus. O gasto fixo eram as oito portas de 32 tiles alocadas em toda sala: agora
`create_room_sprites` cria só as da sala. `render` ignora inimigos a mais de 32 px da tela e
`mm_enemy_tick` recebe a área visível: fora dela, com margem de 64 px, o inimigo ocioso não é simulado; um
ataque já iniciado termina. A margem é escolha do porte, não medida. `sprite_budget` no smoke lê a tabela de
sprites do motor e falha acima de 64 por quadro ou 16 por linha (H32).

**7.2 Itens coletáveis** ✅ (2026-12-22). `src/core/item.c` guarda o que já foi recolhido (`MmProgress`: um
bit por item do jogo e um bit por habilidade). Os itens vêm da camada `items` do Tiled; o exportador recusa
número repetido e item dentro de parede. A arte original (`scripts/build_item_sprite.py`) usa a paleta fixa
que menos a distorce, então alguns cinzas ficam esverdeados. A identificação de cada desenho foi feita pela
forma, e o período de piscar não foi medido. Nenhuma das quatro salas do porte tem esses itens no original:
as posições na Crateria 2 são provisórias e saem quando a sala for trocada (B10).


**7.3 Habilidades: bombas, High Jump e Varia** ✅ (2026-12-22). `src/core/bomb.c` guarda até três bombas (o
original aceita cinco; o limite é do orçamento de tiles de sprite). `mm_progress_apply` entrega ao corpo o que
as habilidades mudam: virar bola e as velocidades de pulo. Não medido neste projeto: pavio de 60 ticks, dano
30, impulso da bomba (2,75 px/tick), pulo alto (6 px/tick) e pulo alto de parede (5,5) são valores conhecidos do
disassembly público; o intervalo entre bombas, o raio da explosão e o tempo dos quadros são escolhas do porte.
A Morph Ball continua disponível desde o início (ADR 0002). A cor do traje Varia fica para a 3.6.


**Correção — grade das salas 92B3 e 92FD** ✅ (2026-12-22). O mapa de Crateria salvo tem a grade de blocos de
16 px começando em `(6, 1)`. Os recortes anteriores partiam de `(3328, 512)` e `(3328, 1024)` e ignoravam esse
desvio: nenhum bloco se repetia na grade de 8 px, e daí vinham os 868 tiles da Crateria 4 que lotavam a VRAM.
Medido contando tiles distintos em cada um dos 64 alinhamentos: o mínimo é em `(6, 1)` nas duas salas.
`scripts/build_crateria_west.py` (antes `build_crateria_west_lower.py`) gera agora as duas salas, com o metal na
cor mais próxima da PAL0 (três entradas livres viraram cinzas). A grama passa a bloquear quando faz parte de um
bloco de 16 px com 60% ou mais de preenchimento. O fundo continua o `bg-2`: o mapa salvo só preenche o ar com
azul liso em todas as salas, e o save state do Mesen não está nesta máquina (B11 aberto).


**6.6 Blocos e portas verticais** ✅ (2026-12-23; código no commit 47cb829). A camada `blocks` do Tiled vira uma
lista por sala; no mapa de colisão, a célula do bloco `i` vale `4 + i`, e `Game.broken_blocks` diz quais já são
ar. O desenho some do plano na hora (`erase_block`) e, no que entra pelo scroll, pelo callback do MAP
(`patch_map`). Um tiro quebra um bloco; uma explosão, todos os que tocar. O tipo dos blocos das duas salas foi
deduzido do desenho e do caminho, não medido no original. Quebrado, o bloco não volta com o tempo e não tem
animação de quebra. A porta vertical é a horizontal girada 90°. Fecha o B7: a bola atravessa a porta como bola.


**3.6 Paletas da Samus, primeira parte** ✅ (2026-12-23). `suit_colors` escolhe o que vai para a PAL2: traje ou um
passo dos brilhos originais; a troca é só de paleta, pela fila de DMA. O brilho de 7 ticks e o piscar em ticks
alternados seguem o que se conhece do disassembly público, sem medição neste projeto; qual ciclo branco o original
usa no golpe também não foi medido. O B4 deixou de existir: a barra do HUD usa a PAL0 desde a ADR 0001. Bombas,
alguns itens e o drop de míssil também usam a PAL2 e acompanham a cor do traje.


**4.4 Raios carregado, de gelo e de onda** ✅ (2026-12-23). `MmWeapon.upgrades` guarda os raios da Samus e
`MmBeam.beam` os de cada tiro. Danos (20, 30, 50 e 60 com gelo e onda; triplo carregado), 60 ticks de carga e 400 de
congelamento vêm do disassembly público, sem medição aqui. São escolhas do porte: soltar antes da carga cheia não
atira, a largura e o período da onda, e as cores. A PAL3 é trocada inteira conforme o raio. A paleta do gelo é a PAL1
da sala tingida de azul entrada por entrada (`scripts/build_beam_upgrades.py`): um inimigo congelado só muda de
banco. O tiro carregado usa os primeiros desenhos do impacto, porque o projeto não tem a arte dele. Inimigos
congelados entram em `world.solids` apenas para a Samus. A primeira versão perdia um quadro na Crateria 2: itens e
portas fora da tela ainda trocavam de quadro e enviavam tiles; `on_screen` os esconde.


**3.3 Animações completas e 3.6 brilhos** ✅ (2026-12-23). `samus_row` troca a linha comum da folha pelas novas:
pouca energia (menos de 30), recuo (poses 53/54), salto espacial (1B/1C) e ataque giratório (81/82). O salto
espacial só vale no giro, caindo entre 2,5 e 5 px por tick. O ataque giratório causa 2000 de dano, dispensa a
invulnerabilidade e alcança 5 px além do corpo para cortar blocos de bomba antes de a parede parar a Samus.
Limites, dano e o quadro por tick dos giros novos vêm do disassembly público, sem medição aqui. Os itens tocam o som
do ataque giratório em laço, não ouvido. O brilho branco da carga e o verde do giro são trocas de paleta.


**7.1 Mini-mapa** ✅ (2026-12-23). O exportador gera `world_map_walls` (64×32 células) das 34 salas de
`rooms/world.json`, e `Game.explored` guarda um bit por célula visitada. As salas entram como retângulos inteiros;
onde duas se sobrepõem, a menor fica com a célula, o que é dedução. A Crateria 2 (B10) é maior que a sala real no
mapa: a posição fica presa às duas telas da `93AA`. A célula atual pisca a cada 8 quadros, período não medido; não
há marcas de item, elevador nem estação de mapa. A barra passou de 37 para 55 tiles, e o limite de tiles de uma sala,
de 968 para 950.


**7.4 Save em SRAM** ✅ (2026-12-23). O formato e a escolha da cópia mais nova estão em `src/core/save.c`, sem SGDK; o
acesso à SRAM, em `src/savefile.c`. Diferenças do original: um jogo salvo em vez de três; a Samus salva em pé embaixo da
nave (32 px para cada lado do centro) em vez de embarcar, sem a animação da escotilha e sem a pergunta. O smoke
salva, relê, danifica a cópia mais nova e confere que a outra responde. O BlastEm reconhece a SRAM e a grava em disco
ao fechar; em cartucho real, não foi testado.


**8.3 Título e fim de jogo** ✅ (2026-12-23). `src/title.c` desenha as duas telas e o menu; `src/main.c` alterna título,
jogo e fim de jogo; `game_end` devolve mapas, sprites e som. `scripts/build_title.py` gera a arte (303 tiles do fundo e
184 do letreiro) da prancha 148611, sem o logotipo original, a marca registrada nem a linha de copyright: o que eles
cobriam é refeito com a cópia apagada da cena, a simetria e os canos. O fundo foi reduzido a 16 cores. Em relação ao original faltam a
música do título, a animação de abertura, os três jogos salvos e a animação da morte (B15).


**8.5 Release** (2026-12-23, parcial). `src/boot/rom_head.c` passou a ser versionado, com o nome do jogo; a build
refaz o cabeçalho quando ele muda. Falta o teste em console real, que não pode ser feito neste ambiente.

**5.2 Inimigos e fundos da ROM original** ✅ (2026-12-23). Resposta ao playtest do usuário: som aprovado; monstro do teto
errado, poucos inimigos e fundo cinza. O Skree usava a tira `r10`, e a dele é a `r01`; as populações eram inventadas; e
`build_crateria_bg.py` levava o fundo para os cinzas do Landing Site. `extract_original_art.py` monta quadros e fundos
da ROM, e `build_cave_art.py` os leva para a PAL1 de cada caverna (ADR 0004). As caixas estavam pela metade: o original
guarda raios. A primeira versão perdia até 142 quadros em 300 entre os Zoomers; a causa era o custo da colisão em 32
bits, os quadros compactados e os inimigos fora da tela. Restam B16 a B19. A regra do original para inimigos fora da
tela foi aproximada: aqui eles param.

**B10 Crateria 2 real** ✅ (2026-12-23). `extract_original_art.py` passou a ler salas (blocos, tipos e inclinações) e
`build_original_rooms.py` gera a arte e a colisão (ADR 0005). A sala tem 1.160 tiles sólidos, 882 abertos e 6 rampas. O
Alcoon e as bolas de fogo estão em `src/core/enemy.c`; o tipo 4 de inimigo, antes do Geemer, passou a ser dele. A busca
do ponto de pouso, pixel a pixel, custava um quadro quando o inimigo entrava na tela; agora anda de tile em tile. Na
`93AA` faltam a bomba de força (B20), o dano das garras (B21) e os sons (B22).

**B16 Yapping Maw** ✅ (2026-12-23). Comportamento em `src/core/enemy.c` (`maw`, `maw_pose`, `mm_maw_hold`), com a tabela
de seno e a de velocidade do original. A cabeça é um sprite de 48×48; a corrente são cinco de 16×16, criados só com a
planta em cena. Diferença proposital do original: a Samus presa é movida com colisão, para nunca terminar dentro de uma
parede. O teste por inimigo dentro do laço de desenho custava quadros nas salas sem plantas; por isso elas têm um laço
próprio, que só roda quando a sala tem alguma. Restam o som e as cores exatas (B23).

**Landing Site fiel à ROM** ✅ (2026-12-23). Relato do usuário: o fundo repete na vertical nos lugares errados. O céu de
512 px era uma captura da VRAM; a conclusão da 6.0.1, de que o original repetia o horizonte, estava errada (ADR 0006).
`render_sky` em `src/game.c` desenha só as linhas novas e manda 192 pares de posição horizontal por quadro (768 bytes). O
limite de DMA do smoke nos saltos passou de 2.048 para 2.816 bytes por isso; o pico medido foi 2.120. Nos cenários do
Landing Site, a menor folga por quadro caiu de 30 para 20 linhas de varredura, sem quadro perdido. O alto da
parede esquerda, a nave, o teto e os blocos foram copiados dos dados da ROM; os demais tetos inclinados, não (B24).

**B25 Chuva do Landing Site** ✅ (2026-12-23). Pedido do usuário: simular a chuva com outra técnica. Foram avaliadas a troca
de cores da paleta (sem entradas livres) e pontos desenhados nos tiles do céu (1 a 1,5 KB de DMA por quadro, e só sobre o
céu). Ficaram sprites de 32×32 escritos depois dos do SGDK: custam 280 bytes de DMA e cobrem o terreno. A primeira versão
reescrevia os quatro campos de cada sprite, e a menor folga caiu de 20 para 2 linhas de varredura; agora só a posição muda
por quadro, e a folga é de 9. Um travamento do smoke durante o trabalho era do teste novo, que estourava a pilha.

**B24 Tetos inclinados** ✅ (2026-12-23). Tipos 4 e 5 na grade de colisão, com as posições da ROM (ADR 0007). A primeira versão
fazia uma conta a mais por linha de tiles em `mm_rect_blocked` e perdia quadros no Landing Site: os tipos raros saíram do
laço para `rare_tile`. A subida e a queda pixel a pixel passaram a testar só a linha nova da caixa depois do primeiro passo
livre. O mesmo corte nas colunas não rendeu nada e foi desfeito.

**B26 Tons do céu** (2026-12-23). Pergunta do usuário: usar alguma cor neutra para variar os tons. Comparadas cores lisas,
mistura de cinzas e mistura de cinza com azulado; ficou a última, com cores que já estavam na PAL1. O relâmpago passou a
acender também a entrada 5. A entrada 4 é do horizonte e não acende.

**Variante amarela do céu** (2026-12-23). Comparação pedida pelo usuário; o jogo continua com o azul até ele escolher.
Receita: em `SKY_BANK`, entrada 4 = (2,2,1) e entrada 5 = (3,3,2); em `SKY_COLORS`, (40,48,80) passa a 3, porque o azul da
serra do horizonte sai da paleta; em `cloud_flash`, a primeira coluna vira 0x688, 0xACC, 0xCEE, 0xEEE. São os mesmos sete
tons e pares do azul, sem tiles nem custo a mais. As capturas são de ROMs reais das três versões, no BlastEm. O original
tende ao azul: na tela, o canal azul dos sete cinzas fica 8 ou 9 pontos acima dos outros. Imagens:
`docs/capturas/2026-12-23-ceu-variantes-{inteiro,detalhe,jogo}.png`.

**B19 Quadros perdidos** ✅ (2026-12-23). Perdas em 300 quadros nos cenários 8, 9 e 10: de 6, 2 e 14 para 0. A menor folga
passou de 0 para 21, 30 e 13 linhas de varredura. O que rendeu, em ordem: `MmRect` e os campos pequenos de Samus, inimigos
e tiros em 16 bits; `mm_rect_blocked` com um caminho rápido para tiles abertos e sólidos e as rampas numa função à parte;
a folha da Samus sem compressão (cada quadro novo era descompactado durante o jogo, 15 a 30 linhas; coube no
preenchimento da ROM); `patch_map` sem percorrer os blocos quando nenhum está quebrado (até 22 linhas na rolagem); os
dígitos do HUD em 16 bits (de 42 para 28 linhas quando mudam); em `mm_move`, a parte do corpo acima dos pés testada uma só
vez nas rampas e o chão testado uma vez por tick; e chamadas ao SGDK evitadas para sprites já ocultos.

**Minimapa** (2026-12-23). Relato do usuário: o ponto do local atual parece bugado. Eram dois problemas. `TILE_USER_MAX_INDEX`
do SGDK é o primeiro tile dos sprites, e não o último do usuário; a barra começava um tile adiante, e o seu último tile, o
do marcador, era sobrescrito pelo primeiro sprite criado (visível na Crateria 3). `game_room_tiles` agora desconta esse
tile. O segundo era o desenho. Referência: capturas de `tests/reference/super_metroid/landing_sky/`. A célula acesa é um
tile regravado a cada troca de tela, na PAL1 (15 e 12, iguais ou próximas em todas as salas); a PAL0 não tem amarelo. A
nave é o valor 16 (`MM_MAP_SHIP`) na grade gerada por `export_rooms.py`. O espaço para tiles de sala caiu de 950 para 945.

**Chuva** (2026-12-23, B27). O SGDK reescreve a entrada 0 da tabela a cada `SPR_update` e o VDP sempre começa por ela; a
chuva só fica na frente trocando a entrada 0 com a 29. O tom por fundo é calculado uma fila de sprites por quadro, e a
fila que acaba de voltar ao topo passa na frente, senão ela aparece por alguns quadros com o tom da rocha.

**Drops e explosões** (2026-12-23, B29). Regras lidas no disassembly público: sorteio `$86:F106`, duração e coleta
`$86:EFE0`, listas de desenhos `$86:ED69` e `$93:A039`, fumaça `$90:B5A1`; tabelas de chances no banco B4 da ROM. Antes o
porte alternava energia e míssil, com valores provisórios. As bombas de força não existem no porte, e a parte delas vai
para "nada". O custo dos novos laços foi compensado: sem drops nem efeitos vivos, nada é percorrido, e a chuva lê a linha
do mapa uma vez por fila. A menor folga dos cenários subiu de 7 para 18 linhas.

**Título** (2026-12-23, B15 em parte). Referência: abertura do original rodada no Mesen por `scripts/sm_title_reference.lua`.
A cena é um mapa em modo 7 mais um degradê somado por linha; a parte atrás do letreiro usa a cor que o mesmo tom recebe na
mesma linha, fora dele. `build_title.py` divide as cores em três paletas (PAL0, PAL2 e PAL3, as duas últimas divididas com
o texto) e gera 443 tiles, os mapas e os passos da animação, medidos em 13,5 s de tela. A música é o estado do SPC700 no
quadro 600, tocado pela `libgme`: a parte que se repete dura 32,69 s, e a emenda usa a segunda volta. Os textos usam a
fonte do HUD só com o contorno das letras.

**Pausa** (2026-12-23, B28). As duas telas são desenhadas no plano de janela, que cobre a tela toda com tiles opacos. A
sala, os sprites e a posição ficam como estavam; só voltam os 124 tiles emprestados do começo da sala e as cores. A arte
vem dos dados da pausa na ROM (`$B6:8000`, mapas em `$B6:E000` e `$B6:E800`, silhuetas em `$82:D521`), refeita em
`scripts/build_pause.py` com caixas mais largas para os nomes em português.

**Sons dos inimigos e fragmentos do Skree** (2026-12-23, B17, B22 e a parte sonora da B23). Os sons são tocados pelo programa
de som do original a partir do estado salvo para o título: biblioteca 2, números `$5B`, `$5C`, `$2F`, `$5E` e `$3F`. Os
fragmentos usam a lista de projéteis das bolas de fogo (8 lugares) e atravessam paredes, como no original. Criar os quatro
sprites no mesmo quadro perdia um quadro sob os três Skrees; agora entra um por quadro.

**Fanfarra e alarme** (2026-12-23, B30 e B14). A pausa dura 360 ticks (`$0168` no original) e não tem como pular; START é
ignorado nela. A fanfarra é a faixa 2 do programa de som e o alarme é o som 2 da biblioteca 3, em quatro voltas do período de
0,279 s. O alarme divide o canal 2 com os sons da Samus e só entra com o canal livre. No smoke, só o teste dos itens espera a
pausa; os outros a cancelam, porque mediriam um jogo parado.

**Morte da Samus** (2026-12-23, B15). `src/death.c` segue os estados `$13` a `$19` do original: 8 quadros para escurecer, 16
parada, 60 piscando (um amarelo a cada quatro) e nove passos de explosão (21, 6, 3, 4, 5, 5, 6, 6 e 80 quadros), com o fundo
subindo um nível a cada três. Os desenhos vêm de `scripts/build_death.py`; eles olham para a esquerda. A música é a faixa 5 do
conjunto `$39`. Os desenhos da Samus sem a armadura ficaram de fora por escolha; o corpo branco reaproveita a pose com a
armadura em uma paleta toda branca.

**Explosão do super míssil** (2026-12-23, B31). Desenhos de `$93:A0C1`, cinco quadros cada, montados por
`scripts/extract_original_art.py`. Os tiles `$B2`, `$B7`, `$BB` e `$C2` são 8×8, apesar do número alto.

**Garras do teto** (2026-12-23, B21). São os blocos de espinho (12, 5) e (19, 5) da `93AA`, do tipo comum: 60 de dano e 60
ticks de invulnerabilidade (`$94:8E83`). Ficam na camada `spikes` do mapa, e qualquer sala pode ter até 8.

**Tremor do super míssil** (2026-12-24, B33). Ao explodir, o super míssil dispara `g->shake = 30` (timer `$1E` em
`$93:812B` no disassembly público). No `render()`, o deslocamento diagonal de 1 px (0 ou +1 a cada dois ticks) soma em
uma cópia temporária de `g->camera` e em `g->background` (nas cavernas), restaurando `g->camera` ao final para não
afetar a simulação nem passar coordenadas negativas ao `MAP_scrollTo` ou ao céu.

**Sala Crateria 5 (`95D4`, Crateria Tube)** (2026-12-24, Marco B / B6 em parte). Primeira sala nova do marco B, lida da
ROM original pelo caminho do ADR 0005 (`scripts/extract_original_art.py` + `scripts/build_original_rooms.py`): 1×1 tela
(256×256 px), mesmo tileset e paleta PAL0 da `93AA` (`crateria_2`), sem inimigos nem tetos inclinados. As 4 portas do
Landing Site agora têm destino; a porta leste da `95D4` aguarda a sala `948C`. Em `scripts/export_rooms.py`, salas cuja
porta no grafo da ROM tem `at == [0, 0]` (túnel sem tampa fixa) dispensam a conferência de bloco da tampa.

**Sala Crateria 6 (`98E2`, acesso à sala do mapa)** (2026-12-24, Marco B / B6 em parte). Lida da ROM original (3×1
telas, 768×256 px), ligada à porta `[480, 864]` da `crateria_4` (`92FD`). As 16 cores do tileset 2 (12 tons VDP) cabem
na PAL0 com os espaços do HUD. Fundo próprio `bg-98E2.png` (`B920`) na PAL1 `FLYWAY`, mantendo as entradas das tampas de
porta. Sem tetos inclinados; os inimigos `D0FF`/`D27F` do original ainda não existem no porte e ficaram de fora. A porta
leste aguarda a sala `9994`.

**Sala Crateria 7 (`948C`)** (2026-12-24, Marco B / B6 em parte). Primeira sala nova de 3×3 telas, com o tileset 0 e o fundo
`B8B4` das cavernas (`bg-93AA`, PAL1). Tem blocos de extensão (tipos 5 e 13), que o extrator passou a resolver; as saídas
das quatro salas anteriores não mudaram. Na PAL0, as nove entradas livres bastaram: o metal mais claro divide o lilás do
HUD. A moldura da porta do fundo passa 16 px além dos sprites da porta e usa os tons de metal no cenário. O bloco 2×2 de
tiro (23, 13) vira um objeto `blocks`. Os degraus de 16 px perto da porta leste são blocos sólidos no original: sobe-se
pulando. A grade de rolagem do original não foi portada (B35), e os inimigos ficaram de fora (B34). Capturas:
`docs/capturas/2026-12-24-crateria-7-{porta,sala,portas}.png`.

**Inimigos dos poços (`98E2` e `948C`, fecha o B34)** (2026-12-24). Mellow (`D0FF`), Rio (`D27F`), Sciser (`D77F`) e
Kihunter com asas (`EABF`/`EAFF`), com comportamento portado do disassembly público (`snesrev/sm`) e posições da ROM.
O Sciser usa o rastejador que o Zoomer já usava. O ácido do Kihunter é um novo tipo de projétil, com poça ao tocar o
chão, e o dano passou a depender da arma (`mm_enemy_damage`). As figuras são próprias (`scripts/build_enemy_art.py`),
com cores das tampas de porta, que toda caverna tem na PAL1; a arte e os sons do original não foram copiados. A queda
das asas soltas é uma simplificação do porte. O smoke ganhou um trecho nas duas salas que exige inimigos desenhados e
nenhum quadro perdido. Capturas: `docs/capturas/2026-12-24-inimigos-pocos.png`.

**Arte original dos inimigos dos poços** (2026-12-24). As figuras provisórias da entrega anterior saíram. As folhas vêm da
ROM (`scripts/extract_original_art.py`) e são remapeadas para a PAL1 de cada sala: `FLYWAY` na `98E2`, com os amarelos e o
verde do Rio, e a nova `HIVE` na `948C` (fundo `bg-948C.png`). Sons `0x65` e `0x4C` da biblioteca 2. A queda das asas do
Kihunter segue `$A8:F7DB` e `$A8:F8AD`: arcos de 48 px e 18 ticks, alternados, com a velocidade da tabela `$A0:CBC7`; só o
segundo arco procura o chão. Capturas: `docs/capturas/2026-12-24-inimigos-arte-original.png`.

**Sala Crateria 8 (`95FF`)** (2026-12-24, Marco B / B6 em parte). 2×2 telas (512×512 px), tileset 0, fundo `B8B4`
(`bg-93AA`, PAL1), sem inimigos nem travas de câmera no original. Na PAL0 (`MOAT_PAL`), os roxos do pilar usam os lilases do HUD
e os tons mais escuros dividem entradas vizinhas. O tanque de mísseis (`EEDB`, bloco 14, 9) recebeu o número 10. O bloco
do tipo 15 no pé do pilar (14, 24) quebra com bomba. A fileira do teto do tipo 14 (blocos do gancho) é só sólida: a arma não existe
no porte. A água ficou no B37. Capturas: `docs/capturas/2026-12-24-crateria-8.png`.

**Água da Crateria 8 (fecha o B37)** (2026-12-24, ADR 0010). Efeito 6 da ROM: mapa de tiles `$8A:9080`, tiles
`$9A:B200` e cores `$89:AA4A`. O padrão tem 32×64 px: 32 de superfície e 32 que se repetem. Somado à caverna, cabe em
180 tiles, e o cenário ficou com cerca de 126. A água corre 1/4 px por tick para a esquerda, com uma onda de 1 px e
período de 8 linhas que desce uma linha a cada 10 ticks. A troca da PAL0 leva dois retornos horizontais. O VDP guarda a
interrupção de linha que chega enquanto ela está desligada e a entrega no começo do quadro seguinte; por isso ela fica
ligada, e o tratador ignora as repetidas. A física tem 13 trajetórias conferidas tick a tick com o original (constantes em
`FISICA.md`). Respingo (desenhos 399 a 407 da tabela `$92:808D`), bolhas (390 a 397, a cada 128 quadros, com a cabeça
24 px abaixo da superfície) e gotas dos passos vêm da ROM, nas cores da PAL2, como a fumaça. Sons: `0x0D`, `0x0E`,
`0x0F` e `0x11` da biblioteca 2 e `0x2F` da biblioteca 1. O teste da pausa mostrou um defeito antigo nas salas com menos
de 124 tiles de cenário, corrigido em commit próprio. Capturas: `docs/capturas/2026-12-24-agua-crateria-8.png` (antes e
depois) e `docs/capturas/2026-12-24-agua-original-e-porte.png`.

**Fundo da `98E2` e câmera das salas baixas** (2026-12-25). Relato do usuário: os tiles da sala não pareciam os do original.
`library_background` montava todo fundo com o tileset 0; a `98E2` é a única sala do porte com o tileset 2. Agora cada fundo
declara o seu, e o extrator confere com o estado da sala na ROM. Os outros fundos saíram idênticos. Na PAL1 `FLYWAY`, o
azul (0, 16, 48) do original fica em (0, 0, 64). A entrada 15 da PAL1 precisa ser amarela: o mini-mapa pisca com ela.
Câmera: sem tabela de rolagem, ou com o valor 1 na última linha, o original não mostra os 32 px finais da sala; conferido na
`98E2` pelo Mesen (câmera em y = 0 com a Samus no chão) e aplicado também a `93AA`, `92B3`, `95D4` e `95FF`.

**Rampas, fundo e portas abertas (fecha B41 e B42)** (2026-12-25). Rampas: `slope_drag` reduz só o deslocamento, pelo bloco
de 16×16 da borda da frente (`FISICA.md`). Fundo: `render_cave` desenha a caverna uma vez, em duas cópias lado a lado que
enchem o plano de 512×256, e depois só troca os dois registradores de rolagem; `cave_follows` confere plano e rolagem no
smoke. Portas: a folha de origem tem o desenho da porta aberta 4 px à direita da célula (o anterior, 1 px); o
`SHEET_SHIFT` de `build_door_cap.py` tira esse desvio, e `check_assets.py` exige o metal igual nos cinco quadros. No Landing
Site a falha não aparecia, porque o cenário tem o metal por baixo. Câmera: as quatro portas do meio da `92FD` ficam na borda
de uma tela, travada no original (`8F:9370`). Duas zonas travam os lados dos poços a partir de y = 208, e `mm_camera_ease`
limita a 8 px por tick a troca de zona, valor do porte. `check_rooms.py` exige que toda porta de parede esteja na borda da
câmera. A primeira versão do teste de rampa perdeu um quadro entre os Zoomers da Crateria 4; ler os tiles direto resolveu
(sobram 2 linhas, B43). Capturas: `docs/capturas/2026-12-25-{portas-abertas,fundo-acompanha}.png`.

**Espaço no cartucho (B63, em parte)** (2027-01-01). Uso medido antes da mudança, em bytes: músicas 1.940.992, abertura
426.480, efeitos sonoros e duas vinhetas 408.908, Samus 138.720, colisões 82.144, desenhos e mapas das 21 salas cerca de
102 mil. Abertura: `scripts/lz4w.py` troca o compactador do SGDK e mantém o mesmo descompactador e a mesma velocidade de
exibição. Ele escolhe o corte mais barato de cada bloco e copia também de até 32 KB dos blocos anteriores na ROM; por isso
os blocos precisam ficar juntos e na mesma ordem. Drivers: `src/unused_drivers.c` ocupa os nomes dos drivers XGM, PCM, PCM4 e DPCM2, que
a biblioteca do SGDK ligava à ROM. Salas: `pack_rows` junta primeiro as linhas de colisão com maior trecho em comum, e salas com o mesmo
arquivo de fundo usam os recursos da primeira. Avaliado e não feito: efeitos sonoros a 6.650 Hz. Só 13 dos 44 ficariam com
ruído de −20 dB ou menos, com ganho de 35 KB. O arquivo continua com 3.670.016 bytes, porque a compilação arredonda o tamanho para múltiplos de 128 KB.

**Brinstar no chip de som: teste à espera de aprovação** (2027-01-01, branch `feature/musica-fm-brinstar`). A faixa em PCM ocupa
575.744 bytes; a sequência para o YM2612 ocupa 53.248. A ROM da branch tem 1.120.768 bytes livres, contra 600.064.
`scripts/build_fm_music.py` lê as notas da sequência original (conjunto 6, faixa 7, duas vozes), toca cada voz sozinha e mede 60 vezes por segundo o
nível de cada parcial. Cada parcial vira um operador em senoide (algoritmo 7); o canal 3, com uma frequência por operador, faz
a vibração de cerca de 23 Hz. O método serve a faixas calmas, de poucas vozes; as densas ainda não foram avaliadas.
Conferência: a faixa convertida pelo `xgm2tool` tem os mesmos 5.161 quadros do VGM, sem diferença de nível nem de frequência. Gravada
da saída do BlastEm, ela mantém o andamento e repete no ponto certo. Erro médio de nível contra o original, de 35 Hz a 3,2 kHz em seis
faixas: 3,8 a 6,6 dB na FM e 3,6 a 7,8 dB no PCM, pelo mesmo caminho. Limite: os números não dizem se o timbre agrada; isso é decisão do usuário, de ouvido.
Ao gravar o som do BlastEm com o driver `disk` do SDL, a amostra é `f32` a 48 kHz, e blocos iguais seguidos podem ser silêncio real: não os descarte.
Ruído: a primeira versão tinha chiado, ouvido pelo usuário. Cada canal do YM2612 sai em 9 bits, e a música, no volume do PCM, usava poucos
degraus; parciais abaixo de um degrau viram ruído. A faixa passou a tocar com o triplo do volume, parciais fortes e fracas dividem o canal, e o
canal que não alcança 1,5 degrau é desligado. Chiado de 1 a 8 kHz em relação à música: −17,3 dB antes, −25,7 dB depois, −20,6 dB no PCM e
−26,3 dB no original. Custo: a música fica cerca de 8 dB mais alta que antes diante dos efeitos; falta o usuário aprovar esse equilíbrio.
Segunda limpeza: as curvas de nível passaram por uma média de 15 quadros, porque a oscilação da medida soava áspera, e os trechos baixos subiram
(expoente 0,8), para usar mais degraus do conversor. Ruído nos vãos entre as parciais, em relação à música: de 300 Hz a 1 kHz, −24,3 para −31,8 dB;
de 1 a 3 kHz, −35,4 para −39,2; de 3 a 8 kHz, −41,5 para −43,6. No PCM: −19,6, −27,4 e −34,2. Custo: os ataques ficam um pouco mais macios, a
diferença entre trechos baixos e altos diminui, e os graves abaixo de 100 Hz ficam 2,2 dB mais fortes que no original.
