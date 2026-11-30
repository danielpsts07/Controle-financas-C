# Pipeline do quadro de gestão financeira

Este guia descreve dependências entre todas as tarefas de cadastro, investimentos, despesas, relatórios, menu, testes e apresentação. Antes de iniciar uma tarefa, consulte a descrição completa do cartão no Trello e confirme que cada pré-requisito listado está integrado no código.

## Palavra-chave

Use PIPELINE FINANCEIRO no início da solicitação e peça a leitura de AGENTS.md e deste arquivo antes de alterar o código.

## Fonte de responsabilidade

A responsabilidade vem somente do membro registrado no campo de atribuição do Trello. Nomes em título, descrição, checklist ou comentário não determinam quem executa. Para uma subtarefa, consulte a atribuição individual daquela subtarefa. Se esse campo não estiver disponível, pare e peça à equipe para confirmar a atribuição.

Não implemente uma etapa anterior que pertence a outra tarefa para desbloquear uma tarefa posterior. Se um pré-requisito estiver ausente, informe qual tarefa e qual contrato estão faltando e aguarde a integração. Não invente campos, funções, formatos ou assinaturas que não existam no código.

## Dependências do quadro

Os nomes abaixo correspondem às atividades funcionais do quadro. Cada descrição de tarefa no Trello inclui a lista completa dos pré-requisitos anteriores necessários para aquela tarefa. Os cartões de fluxo genérico e os cartões de exemplo não são entregas financeiras nem pré-requisitos do produto.

### 1. Cadastro do usuário e da conta

1. Nome de usuario — etapa inicial, sem pré-requisito funcional anterior no quadro.
2. senha — depende de Nome de usuario.
3. Tipo de conta bancaria — depende de Nome de usuario e senha.
4. conta bancaria — depende de Nome de usuario, senha e Tipo de conta bancaria.

Esses dados dão identidade e contexto para as informações financeiras associadas ao usuário.

### 2. Investimentos

1. cadastro de investimento — depende das quatro etapas de cadastro do usuário e da conta.
2. acao do investimento com o passar do tempo — depende do cadastro de investimento.
3. exibir investimento — depende do cadastro e da ação do investimento ao longo do tempo.
4. remover investimento / sacar investimento — depende do cadastro, da evolução e da exibição do investimento.

Reutilize os registros e o formato integrados na primeira etapa. Não mantenha um armazenamento paralelo.

### 3. Despesas

1. cadastro de despesa — depende das quatro etapas de cadastro do usuário e da conta. Na ordem interna, definir struct Despesa e o vetor antes de percorrer o vetor para validar campos.
2. prazo de pagamento — depende de cadastro de despesa. Definir struct Data e o campo de prazo antes de comparar datas.
3. sistema de pagar a despesa — depende de cadastro de despesa e prazo de pagamento. Adicionar o campo de status antes da lógica que o atualiza.
4. registro de data de pagamento — depende de cadastro de despesa, prazo de pagamento e sistema de pagar a despesa. Reutilizar struct Data; adicionar o campo da data antes de validar e atualizar o registro.
5. lembrente de despesas a pagar na area do ususario — depende dos quatro cartões anteriores. Primeiro encontrar despesas próximas do vencimento; depois organizar os dados do aviso usando os campos existentes. Entregar os dados para a área de usuário consumi-los.

Para avisos, considerar despesas vencidas, vencendo hoje e nos próximos sete dias corridos; excluir as despesas pagas.

### 4. Relatório bancário

1. descobrir como utilizar o arquivo txt como salvamento de status e conseguir fazer o carregamento dos dados no sistema para uma nova abertura do sistema — depende do cadastro do usuário/conta, das quatro tarefas de investimentos e das cinco tarefas de despesas. Definir o formato de persistência e carregamento com base nas estruturas já integradas.
2. criar sistema de relatorio bancario no terminal — depende das fontes de usuário, investimentos e despesas e do carregamento/persistência definido acima.
3. rendimento dos investimentos — depende das fontes de investimento e do sistema de relatório no terminal.
4. gerador de relatorio em .txt (extra) — depende do relatório no terminal e do cálculo de rendimento.

Persistência de dados do sistema e exportação do relatório são operações distintas. Mantenha os formatos compatíveis e documentados.

### 5. Menu

1. criar tela inicial de login ou cadastro — depende das quatro tarefas de cadastro do usuário e da conta.
2. separar area de usuario da tela de login — depende da tela inicial e dos dados de usuário.
3. adicionar opcao de gerenciamento de investimentos — depende da área autenticada e das quatro tarefas de investimentos.
4. adicionar opcao de gerenciamento de investimentos || cadastro de investimento — depende da opção principal de investimentos e do cadastro de investimento.
5. Adicionar opcao de gerenciamento de despesas || cadastro e pagamento — depende da área autenticada, das tarefas de cadastro/pagamento de despesas e das opções anteriores de navegação.
6. adicionar opcao de relatorio bancario — depende da área autenticada, das tarefas de origem financeira, de todo o relatório bancário e das opções anteriores do menu.
7. Criacao de desing mais robusto — depende de todas as telas e opções de menu anteriores.
8. Descobrir como usar /clear e com isso deixar desing menos poluido — depende do fluxo visual definido na etapa anterior.

O menu conecta os módulos existentes. A lógica de cadastro, cálculo, pagamento, persistência ou relatório pertence às tarefas dos respectivos módulos.

### 6. Testes

1. Procurar inspiracao em outros apps/ site de gestao financeira — pesquisa independente, sem pré-requisito funcional.
2. revisar codigo — depende da integração de cadastro, investimentos, despesas, relatórios e menu; a pesquisa de referências também deve orientar a revisão visual.
3. Planejar e executar testes do protótipo || feedback — depende da revisão e da integração de todas as áreas funcionais.

Registrar problemas encontrados e encaminhar sua correção à tarefa responsável antes da apresentação.

### 7. Apresentação

1. Criar slide — depende da integração de todas as áreas, da pesquisa de referências, da revisão do código e da execução dos testes com feedback.
2. treinar fala — depende dos slides e dos resultados consolidados dos testes.

---

## Etapas finais para entrega (PEI III)

Estas etapas complementam a versão integrada atual (`controleFinanças.c`) até a entrega final, em ordem estrita de dependência para evitar que um membro dependa de estrutura ou função ainda não integrada:

### Etapa A — Modularização Lógica em Arquivo Único (ref. 12/11)

- **Decisão de arquitetura confirmada com a docente:** **modularização lógica apenas**, mantendo o programa em arquivo único (`controleFinanças.c`), sem separação física em múltiplos arquivos `.h` / `.c`.
- Declarar todos os protótipos de funções no topo do arquivo separados por seção lógica (Utilitários/Entrada/Data, Menu/UI, Usuários, Movimentações, Despesas, Investimentos, Relatórios).
- Revisar a divisão lógica das funções (extrair trechos repetidos como cálculo de totais/saldo em funções auxiliares) e consolidar passagem de parâmetros **por valor e por referência** (`*` / `&`), reduzindo dependência desnecessária de variáveis globais.
- Entregável: código modularizado compilando sem erros + registro das assinaturas finais + atualização da documentação.

### Etapa B — Persistência em `.txt`, Funções, Bibliotecas e Testes (ref. 19/11)

1. **Persistência e carregamento de usuário em arquivo `.txt`:**
   - Gerar arquivo `.txt` estruturado capaz de salvar o estado do usuário (dados da conta, movimentações, investimentos, históricos e despesas com prazos/pagamentos) e servir como **load** para carregar o usuário em uma nova execução do sistema.
   - Antes de encerrar o programa, **perguntar explicitamente ao usuário se deseja salvar as alterações ou não** (`Sim` / `Não`).
   - Depende da Etapa A concluída para não gerar conflito de estruturas ou assinaturas.
2. **Aperfeiçoamento de funções, bibliotecas e testes integrados:**
   - Verificar bibliotecas usadas (`stdio.h`, `stdlib.h`, `string.h`, `ctype.h`, `time.h` e eventuais `.h` próprios).
   - Executar bateria de testes integrados (cadastro, login, investimentos, despesas, avisos de 7 dias, relatório, salvar/carregar `.txt`), depurar e corrigir erros encontrados.
   - Entregável: versão candidata à finalização + relatório de testes.

### Etapa C — Finalização Técnica (ref. 26/11)

- Depende da Etapa B (persistência `.txt` e correções dos testes integradas).
- Revisão geral de validação de funcionalidades e tratamento de entradas inválidas.
- **Revisão de estilo, nomenclatura de variáveis e comentários técnicos:** executar somente nesta etapa (após congelar a lógica funcional) para evitar conflitos de merge com o restante da equipe.
- Consolidação da documentação técnica do projeto.
- Entregável: versão final preliminar + documentação consolidada.

### Etapa D — Prototipação / Demonstração (ref. 03/12)

- Depende da Etapa C concluída.
- Preparar roteiro de demonstração ao vivo no console (incluindo ciclo completo: cadastro → operações → salvar `.txt` → reabrir e carregar usuário).
- Atualizar a apresentação (slides) com o código final, arquitetura definitiva e evidências dos testes.
- Consolidar o documento final do projeto.
- Entregável: código final + apresentação + documentação final.

### Etapa E — PEI III – Apresentação Final (ref. 10/12)

- Depende da Etapa D concluída.
- Ensaio geral de fala e cronometragem da demonstração.
- Apresentação completa, demonstração em C, explicação das decisões algorítmicas/técnicas e reflexão sobre o processo de desenvolvimento.
- Entregável: entrega e apresentação final do projeto.

## Regras para manter o quadro claro

- As descrições dos cartões registram o objetivo da tarefa, todos os pré-requisitos anteriores e a ordem interna das subtarefas quando houver.
- Não inclua nas descrições menções à ferramenta, responsáveis ou situação de conclusão. O Trello mantém atribuições e situação nos campos próprios.
- Preserve o objetivo original do item ao detalhar dependências. Se o escopo mudar, atualize a descrição e este guia juntos.
- Antes de editar, confira o código e as alterações locais existentes. Nas áreas que compartilham controleFinanças.c, avance uma tarefa integrada por vez.
- Ao passar trabalho adiante, registre no comentário os arquivos e contratos alterados, como os dados chegam à próxima função e qual dependência técnica ainda precisa ser integrada.

