# Gerenciamento financeiro — desenho

## Intenção

Completar no programa de console em C as cinco atividades financeiras atribuídas a Givercy no Trello: cadastrar despesas, controlar vencimentos, registrar pagamentos e alertar sobre prazos próximos. Cada cartão receberá um comentário em português com o andamento e o resultado correspondente.

## Objetivos

- Representar datas com `Data { dia, mes, ano }` e despesas com descrição, valor, vencimento, estado de pagamento e data de pagamento.
- Cadastrar despesas num vetor dinâmico, validando os campos e as datas do calendário.
- Listar despesas e permitir marcar uma despesa como paga, registrando uma data válida.
- Exibir despesas não pagas vencidas, que vencem hoje ou nos sete dias seguintes, usando a data local do sistema.
- Preservar o menu e os totais atuais de receitas, despesas e saldo.

## Fora de escopo e restrições

- Os registros permanecem em memória durante a execução, como os totais atuais; os cartões não pedem salvamento em arquivo ou banco de dados.
- Não serão alterados os três cartões do projeto “Brinque e aprenda”.
- A implementação permanece em `controleFinanças.c`, sem dependências ou mudança de plataforma.
- Os checklists financeiros só serão marcados após a implementação correspondente.

## Abordagens

- **Estender o programa C existente:** conserva o menu de console e o fluxo de dados em memória, acrescentando as estruturas e operações pedidas. É a opção escolhida porque corresponde ao repositório e aos cartões.
- **Adicionar persistência e dividir o programa em módulos:** permitiria guardar despesas entre execuções, mas isso não está nos cartões e exigiria novas decisões e infraestrutura.

## Comportamento proposto

- A despesa inclui `Data` para vencimento e para pagamento; a data de pagamento só é preenchida ao marcar a despesa como paga.
- Datas aceitam apenas dias reais do calendário, incluindo anos bissextos. O aviso cobre vencimentos anteriores a hoje, hoje e até sete dias depois de hoje; despesas pagas não aparecem.
- A seleção de despesa usa um identificador visível na listagem.
- A capacidade do vetor cresce conforme novos registros são adicionados; erros de alocação são informados sem perder os registros existentes.

## Revisão antes da execução

Este desenho usa sete dias como intervalo provisório de aviso e mantém a ausência de persistência do programa atual. A implementação começa após aprovação ou correção deste desenho.
