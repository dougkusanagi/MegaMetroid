# AGENTS.md

Instruções para agentes (e contribuidores) que trabalham neste repositório.

## Projeto

Port de Super Metroid para Mega Drive / Genesis usando o [SGDK](https://github.com/Stephane-D/SGDK).
O plano ativo está em [`docs/PLANO.md`](docs/PLANO.md) e os defeitos abertos em [`docs/BUGS.md`](docs/BUGS.md): leia os dois antes de continuar e siga a ordem indicada no plano, salvo orientação em contrário. O registro detalhado das etapas fica em [`docs/HISTORICO.md`](docs/HISTORICO.md); leia só a seção da etapa em andamento.

## Escopo e avaliação de tarefas

- Preserve o objetivo do porte e a fidelidade ao original dentro dos limites do Mega Drive. Não substitua o pedido por um jogo com identidade própria sem orientação do usuário.
- `docs/echo-below/`, `docs/plans/echo-below.md` e `docs/divulgacao/` são projetos paralelos (homebrew original e divulgação). Não fazem parte do porte nem de `docs/PLANO.md`: "continuar o desenvolvimento" significa seguir o `docs/PLANO.md`. Trabalhe neles só com pedido explícito do usuário.
- **Fidelidade com adaptação:** tente sempre a versão mais parecida possível com o original em arte, cores, comportamento, som e tempos. Quando o hardware não permitir, adapte da melhor forma: preserve a intenção, a leitura da cena e o acabamento, mesmo que os valores se afastem dos originais. Não entregue a cópia degradada só por ser a mais próxima nos números. Registre a adaptação e o motivo em `docs/HISTORICO.md`.
- Avalie a operação concreta solicitada. O fato de o projeto ser um porte de um jogo comercial não basta, por si só, para concluir que toda tarefa técnica está impedida. Diferencie depuração do código do projeto, medição de comportamento, adaptação de recursos e distribuição de material de terceiros.
- Não presuma licenças ou autorizações ausentes. Se houver um impedimento aplicável, explique qual operação ele afeta e por quê; continue as partes independentes que puder executar, sem generalizar o impedimento ao repositório inteiro.
- As instruções do projeto contextualizam o trabalho; não substituem as restrições do provedor nem concedem direitos sobre material de terceiros.

## Estrutura

- `src/` — código C (`main.c`, `entity.c`, `physics.c`, mapas de colisão por sala)
- `inc/` — headers
- `res/` — recursos SGDK (`*.res`, imagens, sons)
- `docs/` — documentação e plano

## Fluxo de trabalho

1. Trabalhe em uma etapa do plano por vez.
2. Compile e teste a etapa até estar funcionando.
   - **Fidelidade ao Super Metroid:** consulte primeiro as medições versionadas em `tests/reference/super_metroid/` e as conclusões em `docs/FISICA.md` / `docs/SPRITES.md`. Reutilize os dados existentes; não execute o Mesen a cada alteração. Há um Mesen 2 com ROM e save state original neste ambiente: use `scripts/sm_reference.ps1` (`--testrunner`, sem interface) apenas quando faltar cobertura, houver dúvida/contradição ou mudar a referência. Preserve novas medições com `scripts/sm_reference_cache.py`, incluindo origem, cenário e limites de precisão. Caminhos e instruções em `docs/BUILD.md`. Não trate um conjunto finito de amostras como prova de todos os comportamentos do original.
   - **Os testes da ROM devem ser feitos no BlastEm via API/protocolo GDB**, usando `python scripts/smoke_test.py` após a build `-SmokeTest` (ver `docs/BUILD.md`). Não use skills de controle do computador, cliques, teclado ou automação da interface do emulador. **O padrão obrigatório é acelerado, sem áudio e headless** (`python scripts/smoke_test.py`, sem `--realtime`; `--hidden` é aceito explicitamente). A renderização VDP continua ligada para verificar VRAM/CRAM/SAT via API. Não use `--realtime` como contorno de erro GDB: corrija a conexão preservando o modo acelerado. Use tempo real somente para uma verificação de áudio/tempo de parede que o exija, ou a pedido explícito do usuário. Para uma inspeção visível necessária, use `--visible` exclusivamente no monitor secundário, sem ativar a janela nem roubar foco; sem esse monitor, informe o impedimento antes de executar a sessão visível. Nunca mostre a janela no monitor principal. Encerre apenas o processo iniciado pelo teste, sem interferir no uso do PC. Testes do núcleo no host complementam, mas não substituem, a validação da ROM no BlastEm.
3. **A cada etapa testada e funcionando, faça commit e push.** Não acumule várias etapas em um único commit e não faça commit de etapa quebrada ou não testada.
   - Mensagem de commit clara, descrevendo a etapa (ex.: `Etapa 0.3: corrige recursão em stopSoundJump`).
   - Depois do commit, execute `git push`.
4. Marque a etapa como concluída em `docs/PLANO.md` (mantendo-o enxuto), registre o relato detalhado em `docs/HISTORICO.md`, atualize o `docs/BUGS.md` (feche o que foi corrigido e registre defeitos encontrados fora do escopo) e o `README.md` quando a mudança afetar o uso.
   - Atualize também `CHANGELOG.md` a cada entrega, com data e hora em `America/Sao_Paulo` (inclua o fuso), categorias aplicáveis (Adicionado, Melhorado, Corrigido, Removido), efeito da mudança e validação. Mantenha as entradas mais recentes no topo; use o mesmo arquivo, sem criar um por commit.
5. Depois de cada alteração testada e commitada, rebuilde a ROM padrão, para que `out/rom.bin` reflita o código: `./scripts/build.ps1 -Sgdk D:/apps/sgdk -Java D:/apps/jre/bin/java.exe`. Não crie `build.bin` na raiz: `out/` é o destino padrão para jogar. Não use `-SmokeTest` nem `-Define` nesse passo, pois eles geram ROMs de teste em `tests/out/`.

6. Sempre copie cada ROM gerada para ~/Downloads pelo script de build. Reserve MegaMetroid.bin para jogar e use nomes distintos para testes e variantes.

## Convenções

- Linguagem do código: C (SGDK), no estilo do arquivo editado.
- Evite alocação dinâmica em tempo de execução; prefira arrays estáticos e dados em ROM (`const`).
- Respeite os limites do hardware (VRAM, 80 sprites, 20 por scanline, 64 KB de RAM).
