# Instruções obrigatórias do repositório

Antes de iniciar qualquer tarefa de código ou de Trello deste projeto, leia por completo [`docs/PIPELINE_FINANCEIRO.md`](docs/PIPELINE_FINANCEIRO.md) e siga a ordem e os limites de responsabilidade definidos nele.

- Para saber quem executa, use somente o membro atribuído pela ferramenta de atribuição do Trello. Não use nomes escritos em títulos, descrições, checklists ou comentários como fonte de responsabilidade.
- Preserve o objetivo e o texto original das tarefas. Só altere descrições quando isso for pedido; nesse caso, registre todos os pré-requisitos transversais do quadro antes da tarefa e não inclua referências à ferramenta, responsáveis ou estado de conclusão no texto do Trello.
- Não deduza o responsável de uma subtarefa pela pessoa atribuída ao cartão. Se a atribuição individual da subtarefa não puder ser lida, pare e informe que ela não está visível; não escolha um nome pelo texto.
- Trabalhe somente na subtarefa indicada no pedido. Não implemente uma subtarefa de outra pessoa para desbloquear a sua.
- Se faltar uma estrutura, campo, função ou integração que pertence a uma etapa anterior, pare antes de editar e informe o bloqueio, o responsável pela etapa faltante e o contrato necessário.
- Antes de editar, confira as alterações locais existentes e preserve-as. Não substitua o arquivo inteiro por uma versão antiga.
- Mantenha o código alinhado ao conteúdo ensinado na disciplina (conforme os slides em C ANSI), preservando `time.h` (data local para avisos) e `system("cls")` / `system("clear")` (limpeza de tela).
- O projeto utiliza **modularização lógica em arquivo único (`controleFinanças.c`)** (decisão validada com a docente: divisão em funções coesas, protótipos no topo e passagem por valor/referência, sem divisão física em múltiplos `.h`/`.c`). Por compartilhar um único arquivo, avance uma subtarefa de código por vez e só passe à próxima depois que a anterior estiver integrada, compilando e documentada.
- Não renomeie variáveis globais/locais ou refatore comentários em massa enquanto outras tarefas funcionais estiverem em andamento; essa revisão de estilo/legibilidade deve ocorrer apenas na etapa de Finalização Técnica, após a integração do código.
- Ao concluir, informe os arquivos e símbolos alterados, o contrato deixado para a próxima pessoa e a próxima subtarefa da sequência. Não marque trabalho de outra pessoa como concluído.

Quando `AGENTS.md` não for carregado automaticamente, inicie o pedido com a palavra-chave `PIPELINE FINANCEIRO` e peça explicitamente a leitura de `AGENTS.md` e `docs/PIPELINE_FINANCEIRO.md` antes de tocar no código.
