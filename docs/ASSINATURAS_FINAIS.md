# Assinaturas Finais — `controleFinanças.c` (Etapa A)

Registro oficial das assinaturas de funções após a conclusão integral da **Etapa A (Modularização Lógica em Arquivo Único)**, validado com compilação limpa em `gcc -std=c89 -Wall -Wextra -pedantic controleFinanças.c -o controleFinancas` (0 erros, 0 alertas).

## Decisões de Arquitetura e Escopo de Globais

- **Arquivo único:** Todo o código permanece em `controleFinanças.c`, com protótipos declarados no topo por seção lógica e definições organizadas após os protótipos, mantendo `main()` ao final.
- **Globais mantidas:**
  - `Usuario usuarios[MAX_USUARIOS];`
  - `int qtdUsuarios = 0;`
  - *Justificativa:* Ambas representam o estado central compartilhado entre cadastro, login, menus, movimentações, despesas, investimentos e relatórios; mantê-las globais evita propagar dois parâmetros extras em dezenas de funções de menu e operação.
- **Global removida:**
  - `opcoesMenu[10]` foi removida do escopo global e movida para variável local (`struct MenuOpcao opcoes[10];`) em cada função de menu e na `main()`, sendo passada por parâmetro para `escolherOpcao` e `opcaoExiste`.

---

## 1. Utilitários / Entrada / Data

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `lerInt` | `int lerInt(char msg[])` | `msg[]` (referência) | Lê e valida um número inteiro a partir da entrada padrão. |
| `lerLinha` | `int lerLinha(char prompt[], char destino[], int capacidade)` | `prompt[]`, `destino[]` (referência — saída), `capacidade` (valor) | Lê uma linha com `fgets`, tratando quebra de linha e estouro de buffer. |
| `lerTexto` | `void lerTexto(char prompt[], char destino[], int capacidade)` | `prompt[]`, `destino[]` (referência — saída), `capacidade` (valor) | Exibe o prompt, lê com `fgets` e remove `\n` via `strcspn`. |
| `lerDescricaoObrigatoria` | `int lerDescricaoObrigatoria(char prompt[], char destino[], int capacidade)` | `prompt[]`, `destino[]` (referência — saída), `capacidade` (valor) | Lê uma string não vazia removendo espaços nas extremidades. |
| `lerDataObrigatoria` | `int lerDataObrigatoria(char prompt[], int *dia, int *mes, int *ano)` | `prompt[]` (referência), `dia`, `mes`, `ano` (referência — saída) | Solicita repetidamente uma data válida no formato `DD/MM/AAAA`. |
| `lerValorPositivo` | `double lerValorPositivo(char prompt[])` | `prompt[]` (referência) | Lê e valida um valor `double` positivo (aceita `,` ou `.`). |
| `trocarVirgulaPorPonto` | `void trocarVirgulaPorPonto(char texto[])` | `texto[]` (referência — entrada/saída) | Substitui ocorrências de `,` por `.` em uma string numérica. |
| `interpretarData` | `int interpretarData(char texto[], int *dia, int *mes, int *ano)` | `texto[]` (referência), `dia`, `mes`, `ano` (referência — saída) | Faz o parsing e a validação de uma string `DD/MM/AAAA`. |
| `dataValida` | `int dataValida(Data data)` | `data` (valor) | Verifica se uma `Data` existe no calendário (incluindo anos bissextos). |
| `diaSerial` | `long diaSerial(Data data)` | `data` (valor) | Converte uma `Data` para contagem serial de dias para cálculo de diferença. |
| `compararDatas` | `int compararDatas(Data a, Data b)` | `a`, `b` (valor) | Compara duas datas (`-1` se `a < b`, `0` se iguais, `1` se `a > b`). |
| `dataAtualLocal` | `int dataAtualLocal(int *dia, int *mes, int *ano)` | `dia`, `mes`, `ano` (referência — saída) | Obtém a data local atual do sistema via `<time.h>`. |
| `diasNoMes` | `int diasNoMes(int mes, int ano)` | `mes`, `ano` (valor) | Retorna a quantidade de dias de um mês considerando anos bissextos. |
| `somarDiasData` | `Data somarDiasData(Data base, int dias)` | `base`, `dias` (valor) | Retorna uma nova `Data` somando `dias` à data `base`. |
| `adicionarMesesData` | `Data adicionarMesesData(Data base, int meses)` | `base`, `meses` (valor) | Retorna uma nova `Data` somando `meses` à data `base`. |
| `calcularProximoVencimento` | `Data calcularProximoVencimento(Data base, int intervaloMeses, int intervaloDias)` | `base`, `intervaloMeses`, `intervaloDias` (valor) | Calcula o próximo vencimento de uma despesa fixa em meses ou dias. |

---

## 2. Menu / Interface

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `limparTela` | `void limparTela(void)` | *(sem parâmetros)* | Limpa o terminal (`cls` no Windows, `clear` nos demais sistemas). |
| `pausa` | `void pausa(void)` | *(sem parâmetros)* | Aguarda o usuário pressionar ENTER para continuar. |
| `cabecalho` | `void cabecalho(char titulo[], char subtitulo[], const ContaBancaria *conta)` | `titulo[]`, `subtitulo[]` (referência), `conta` (referência somente leitura; `NULL` se não houver) | Exibe o cabeçalho padrão do sistema e dados da conta quando `conta != NULL`. |
| `opcaoExiste` | `int opcaoExiste(struct MenuOpcao opcoes[], int n, int escolha)` | `opcoes[]` (referência), `n`, `escolha` (valor) | Verifica se o código `escolha` está presente no vetor `opcoes`. |
| `escolherOpcao` | `int escolherOpcao(struct MenuOpcao opcoes[], char titulo[], char subtitulo[], const ContaBancaria *conta, int n)` | `opcoes[]`, `titulo[]`, `subtitulo[]` (referência), `conta` (referência somente leitura), `n` (valor) | Renderiza o menu com base em `opcoes` e retorna uma opção válida. |
| `menuInvestimentos` | `void menuInvestimentos(int idx)` | `idx` (valor) | Menu de gerenciamento de investimentos do usuário `idx`. |
| `menuDespesas` | `void menuDespesas(int idx)` | `idx` (valor) | Menu de gerenciamento de movimentações e despesas do usuário `idx`. |
| `menuRelatorio` | `void menuRelatorio(int idx)` | `idx` (valor) | Menu de relatórios bancários do usuário `idx`. |
| `areaUsuario` | `void areaUsuario(int idx)` | `idx` (valor) | Área autenticada do usuário `idx`, exibindo avisos iniciais e submenus. |
| `menuConfigUsuarios` | `void menuConfigUsuarios(void)` | *(sem parâmetros)* | Submenu para cadastrar ou remover usuários do sistema. |

---

## 3. Usuários

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `lerNomeUsuario` | `void lerNomeUsuario(char nome[], int capacidade)` | `nome[]` (referência — saída), `capacidade` (valor) | Lê o nome do usuário garantindo que não seja vazio nem duplicado. |
| `lerTipoConta` | `void lerTipoConta(char tipo[])` | `tipo[]` (referência — saída) | Exibe as opções de conta bancária e grava o tipo escolhido. |
| `lerSenhaUsuario` | `void lerSenhaUsuario(char senha[], int capacidade)` | `senha[]` (referência — saída), `capacidade` (valor) | Lê e valida a senha (mínimo 4 caracteres, sem espaços). |
| `cadastrarUsuario` | `void cadastrarUsuario(void)` | *(sem parâmetros)* | Cadastra novo usuário, conta bancária, saldo inicial e senha. |
| `removerUsuario` | `void removerUsuario(void)` | *(sem parâmetros)* | Remove um usuário existente mediante confirmação de senha. |
| `fazerLogin` | `int fazerLogin(void)` | *(sem parâmetros)* | Realiza autenticação e retorna o índice do usuário logado ou `-1`. |

---

## 4. Movimentações

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `cadastrarMovimentacao` | `void cadastrarMovimentacao(Usuario *u)` | `u` (referência — leitura e escrita) | Registra uma movimentação (entrada ou saída) para o usuário `u`. |
| `exibirMovimentacoes` | `void exibirMovimentacoes(const Usuario *u)` | `u` (referência somente leitura) | Lista todas as movimentações registradas do usuário `u`. |

---

## 5. Despesas

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `atualizarDespesasFixas` | `void atualizarDespesasFixas(Usuario *u, Data hoje)` | `u` (referência — leitura e escrita), `hoje` (valor) | Avança o ciclo de despesas fixas já pagas cujo vencimento passou. |
| `cadastrarDespesaComTipo` | `void cadastrarDespesaComTipo(Usuario *u, int fixa)` | `u` (referência — leitura e escrita), `fixa` (valor) | Cadastra despesa comum (`fixa = 0`) ou fixa (`fixa = 1`) e cria registro pendente. |
| `cadastrarDespesa` | `void cadastrarDespesa(Usuario *u)` | `u` (referência — leitura e escrita) | Atalho para cadastrar despesa com vencimento único. |
| `cadastrarDespesaFixa` | `void cadastrarDespesaFixa(Usuario *u)` | `u` (referência — leitura e escrita) | Atalho para cadastrar despesa fixa recorrente. |
| `exibirDespesas` | `void exibirDespesas(Usuario *u)` | `u` (referência — leitura e escrita) | Atualiza despesas fixas e lista todas as despesas do usuário `u`. |
| `exibirAvisos` | `void exibirAvisos(Usuario *u, Data hoje)` | `u` (referência — leitura e escrita), `hoje` (valor) | Atualiza despesas fixas e exibe despesas vencidas, de hoje e dos próximos 7 dias. |
| `pagarDespesa` | `void pagarDespesa(Usuario *u)` | `u` (referência — leitura e escrita) | Marca uma despesa como paga, registra data e atualiza o relatório vinculado. |

---

## 6. Investimentos

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `lerDataAtualizacao` | `void lerDataAtualizacao(Data *periodo)` | `periodo` (referência — saída) | Lê e valida dia, mês e ano da atualização de um investimento. |
| `cadastrarInvestimento` | `void cadastrarInvestimento(Usuario *u)` | `u` (referência — leitura e escrita) | Cadastra um novo investimento ativo para o usuário `u`. |
| `calcularRendimentos` | `void calcularRendimentos(Usuario *u)` | `u` (referência — leitura e escrita) | Atualiza e exibe o rendimento de cada investimento do usuário `u`. |
| `exibirInvestimentos` | `void exibirInvestimentos(Usuario *u)` | `u` (referência — leitura e escrita) | Atualiza rendimentos e exibe todos os dados dos investimentos de `u`. |
| `evolucaoInvestimento` | `void evolucaoInvestimento(Usuario *u)` | `u` (referência — leitura e escrita) | Aplica taxa de variação em um investimento e registra histórico de evolução. |
| `sacarInvestimento` | `void sacarInvestimento(Usuario *u)` | `u` (referência — leitura e escrita) | Realiza saque parcial ou total de um investimento e lança entrada no relatório. |
| `listarInvestimentosParaEscolha` | `void listarInvestimentosParaEscolha(const Usuario *u)` | `u` (referência somente leitura) | Lista investimentos numerados para seleção em evolução ou saque. |
| `calcularRendimentoInvestimento` | `double calcularRendimentoInvestimento(Investimento inv)` | `inv` (valor) | Calcula `inv.valorAtual - inv.valorInicial`. |

---

## 7. Relatórios

| Função | Assinatura | Parâmetros (valor / referência) | Descrição |
| :--- | :--- | :--- | :--- |
| `resumoBancario` | `void resumoBancario(const Usuario *u)` | `u` (referência somente leitura) | Exibe dinheiro inicial, total de entradas, total de saídas e saldo atual. |
| `gerarRelatorioTexto` | `void gerarRelatorioTexto(Usuario *u)` | `u` (referência — leitura e escrita) | Exibe relatório completo do usuário (conta, movimentações, investimentos e resumo). |
| `relatorioGeralEncerramento` | `void relatorioGeralEncerramento(void)` | *(sem parâmetros)* | Pergunta se o usuário deseja gerar o relatório geral de todos os usuários ao sair. |
| `calcularTotais` | `void calcularTotais(const Usuario *u, double *totalEntradas, double *totalSaidas)` | `u` (referência somente leitura), `totalEntradas`, `totalSaidas` (referência — saída) | Percorre `registros` do usuário `u` acumulando entradas e saídas. |
| `calcularSaldo` | `double calcularSaldo(double dinheiroInicial, double totalEntradas, double totalSaidas)` | `dinheiroInicial`, `totalEntradas`, `totalSaidas` (valor) | Calcula `dinheiroInicial + totalEntradas - totalSaidas`. |

---

## Contrato para a Próxima Etapa (Etapa B — Persistência em `.txt`)

- **Estruturas disponíveis em `controleFinanças.c`:** `Usuario`, `ContaBancaria`, `RegistroRelatorio`, `Investimento`, `HistoricoInvestimento`, `Despesa` e `Data`.
- **Estado em memória:** `usuarios[MAX_USUARIOS]` e `qtdUsuarios` armazenam todos os usuários carregados/cadastrados.
- **Funções de cálculo reutilizáveis:** `calcularTotais(&usuarios[idx], &totalEntradas, &totalSaidas)`, `calcularSaldo(...)` e `calcularRendimentoInvestimento(inv)` podem ser chamadas diretamente pela exportação/relatório em `.txt`.
- **Ponto de entrada/saída:** A leitura do `.txt` (load) deve popular `usuarios` e `qtdUsuarios` no início da `main()`, e a gravação (save) deve perguntar explicitamente ao usuário (`Sim` / `Não`) antes do encerramento em `main()`.
