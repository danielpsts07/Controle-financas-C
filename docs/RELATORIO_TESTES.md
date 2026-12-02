# Relatório de Testes e Teste de Mesa — `controleFinanças.c`

## 1. Identificação

| Item | Descrição |
| :--- | :--- |
| Projeto | Sistema de Gestão Financeira (UNEB Campus II, Programação Estruturada) |
| Arquivo testado | `controleFinanças.c` (versão do último commit do repositório, 2.318 linhas) |
| Etapa do pipeline | Etapa B, item 2: bibliotecas, testes integrados e depuração (lista 3 do quadro) |
| Escopo | Revisão de `stdio.h`, `stdlib.h`, `string.h`, `ctype.h` e `time.h`; testes de todos os módulos; ciclo salvar `.txt` -> encerrar -> reabrir -> carregar; correção dos erros encontrados |
| Compilador | gcc 13.3.0 (Ubuntu 24.04), `-std=c89 -Wall -Wextra -pedantic`: **0 erros e 0 alertas**, antes e depois das correções |
| Como foi executado | Binário compilado com AddressSanitizer + UBSan (detectam estouro de memória e comportamento indefinido) e também sem sanitizers. Entradas roteirizadas por um script em Python, uma execução por cenário, cada uma em pasta temporária. As datas dos avisos usam a data real da execução |
| Não coberto | Execução no Windows/Dev-C++ (MinGW): `system("cls")` e a codificação do console não foram exercitados |

## 2. Resultado geral

| | Antes das correções | Depois das correções |
| :--- | :---: | :---: |
| Cenários executados | 43 | 43 |
| Aprovados | 34 | 42 |
| Reprovados | 8 | 0 |
| Limitação conhecida (não corrigida) | 1 | 1 |

O compilador não acusava nenhum dos 8 erros: todos só apareceram com os testes e com os sanitizers.

## 3. Revisão das bibliotecas padrão e dos retornos

| Biblioteca | Usada para | Conclusão |
| :--- | :--- | :--- |
| `stdio.h` | `printf`, `fgets`, `getchar`, `fopen`, `fclose`, `fprintf`, `sscanf`, `ferror`, `remove`, `rename` | Necessária. `fopen`, `fclose`, `ferror`, `rename` e o `fgets` da persistência já tinham o retorno tratado. **Achado:** 20 chamadas de `fgets` na leitura do teclado ignoravam o retorno. `lerTexto` e `relatorioGeralEncerramento` foram corrigidas (E-01 e item P-02) e 1 chamada de `cadastrarMovimentacao` foi substituída por uma leitura já validada (E-02); as 17 restantes não foram alteradas, ver limitação L-01 |
| `stdlib.h` | `atoi`, `atof`, `system` | Necessária. `atoi`/`atof` devolvem 0 em texto inválido, o que causou o E-02 (valor "abc" virando 0). `lerInt`, `lerValorPositivo` e a persistência já validam o texto antes de converter |
| `string.h` | `strlen`, `strcmp`, `strcpy`, `strncpy`, `strcat`, `strncat`, `strchr`, `strcspn`, `strncmp` | Necessária. **Achado:** `strcat` sem limite em `sacarInvestimento` (E-07). Os demais `strcpy` copiam literais curtos para campos grandes |
| `ctype.h` | `isspace`, `isdigit` | Necessária. **Achado:** 9 chamadas passavam `char` (que pode ser negativo com acentos) sem converter para `unsigned char`, o que o padrão C define como comportamento indefinido. Corrigido em `lerInt`, `lerDescricaoObrigatoria`, `interpretarData` e `lerValorPositivo` (item P-01). Não houve falha visível, é correção de conformidade |
| `time.h` | `time`, `localtime` | Necessária. O retorno de `localtime` já é conferido (`NULL`) em `dataAtualLocal` e os chamadores tratam a falha |

Nenhuma biblioteca é redundante e nenhuma função era usada sem o `#include` correspondente. Nenhum `#include` foi alterado.

Itens de revisão corrigidos sem teste que reproduza a falha:

- **P-01** `ctype.h`: `isspace`/`isdigit` com `(unsigned char)` em 9 chamadas.
- **P-02** `relatorioGeralEncerramento`: `fgets` sem checar `NULL` deixava `entrada` não inicializada ser lida por `atoi` quando a entrada acabava no menu (caminho do teste EOF-01).

## 4. Erros encontrados e correções

| ID | Teste | Erro | Causa | Correção |
| :--- | :--- | :--- | :--- | :--- |
| E-01 | LON-01 | Texto digitado maior que o campo deslocava as leituras seguintes | `lerTexto` usava `fgets` sem descartar o restante da linha; os caracteres que sobravam eram lidos pelo prompt seguinte (nome de 150 caracteres trocava agência, conta e tipo). O retorno do `fgets` também não era conferido. | `lerTexto`: confere `fgets == NULL` (deixa a string vazia) e descarta o resto da linha quando não há `\n` no buffer (mesmo padrão já usado em `lerLinha`). |
| E-02 | MOV-02 | Movimentação aceitava tipo e valor inválidos | `cadastrarMovimentacao` aceitava qualquer texto em Tipo e `atof` devolvia 0 para valores como "abc". Só "entrada" e "saida" entram em `calcularTotais`; qualquer outro tipo sumia dos totais sem aviso, e o saldo ficava errado. | `cadastrarMovimentacao`: repete a pergunta até o tipo ser `entrada` ou `saida` e lê o valor com `lerValorPositivo` (função que já existia e valida número, vírgula e sinal). |
| E-03 | INV-02 | Evolução aceitava data inexistente (31/02) | `lerDataAtualizacao` validava dia 1–31, mês 1–12 e ano separadamente, sem checar se o dia existe naquele mês. | `lerDataAtualizacao`: depois de ler dia/mês/ano, usa `dataValida` e repete a leitura se a data não existir. |
| E-04 | INV-03 | Taxa de -100% ou menos gerava investimento com valor negativo | `evolucaoInvestimento` aceitava qualquer taxa; com -150% o valor atual virava negativo. | `evolucaoInvestimento`: leitura da taxa em laço que recusa taxa <= -100%. |
| E-05 | INV-04 | Saque do valor exibido deixava "Saque Parcial" com R$ 0,00 | O valor atual é guardado com mais de 2 casas (103,333) e exibido com 2 (103,33). Ao sacar o valor exibido sobrava R$ 0,003; `valorAtual == 0` (comparação exata de `double`) nunca era verdadeira e o investimento ficava travado. | `sacarInvestimento`: aceita saque até `valorAtual + 0.005` e trata `valorAtual < 0.005` como resgate total (zera o valor e marca "Resgatado"). |
| E-06 | LIM-06 | Saque reduzia o investimento sem registrar a entrada quando a lista de movimentações estava cheia | O `if (u->qtdRegistros < MAX_REGISTROS)` só pulava o registro; o valor já tinha saído do investimento e não entrava no saldo. | `sacarInvestimento`: novo `else if` recusa o saque, com mensagem, antes de alterar qualquer valor, quando `qtdRegistros >= MAX_REGISTROS`. |
| E-07 | LON-02 | Estouro de buffer na descrição do saque | `strcat` juntava "Saque Investimento: " (20 caracteres) ao nome do investimento (até 99) em `descricao[100]`, ultrapassando o campo e sobrescrevendo o `tipo`. | `sacarInvestimento`: `strcat` trocado por `strncat` limitado ao espaço restante (mesmo padrão já usado em `areaUsuario`). |
| E-08 | ARQ-13 | Carregamento aceitava data de vencimento impossível, causando acesso fora do vetor | `carregarUsuarioArquivo` não validava `DES_PRAZO_PAGAMENTO` nem `DES_PROXIMO_VENCIMENTO`; com mês 99, `diaSerial` lia `diasPorMes[98]` (vetor de 12) ao exibir os avisos. | `carregarUsuarioArquivo`: rejeita o arquivo (retorna 0 -> `CARREGAR_ERRO`, fluxo de arquivo danificado já existente) quando uma dessas datas não é válida ou tem ano > 9999. |

Todas as correções preservam protótipos, assinaturas (as 68 funções), estruturas, formato do `.txt` e o menu. Detalhes por arquivo e função estão no resumo de alterações entregue junto.

## 5. Cenários executados

Cada linha mostra o resultado na versão original e na corrigida. "Esperado" é o comportamento correto do sistema.

| ID | Funcionalidade | Entrada utilizada | Resultado esperado | Obtido (original) | Obtido (corrigido) | Status final |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| CAD-01 | Cadastro de usuario e login | Ana, saldo 1000, ag. 1, conta 123, Corrente, senha abcd; login; Relatório > Resumo | Mensagem de primeiro usuario criado, login com boas-vindas e saldo atual R$ 1000.00 | Conforme o esperado. | Conforme o esperado. | Aprovado |
| CAD-02 | Cadastro com dados invalidos | 2º usuário com nome duplicado e vazio; ag. 0/abc/-1; conta 0/123 (duplicada)/x; tipo 9/0; senha abc e "ab cd"; depois dados válidos | Cada entrada invalida gera erro e o cadastro so conclui com dados validos (Bia, Poupanca, conta 456, ag 5) | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LOG-01 | Login | usuário 9; senha errada; 0 (cancelar); "abc"; login correto | Somente o login correto entra na area do usuario | Conforme o esperado. | Conforme o esperado. | Aprovado |
| REM-01 | Remocao de usuario | índice 9; 0; senha errada; senha correta; remoção do último usuário | Remove somente com senha correta; ao remover o ultimo usuario volta para a tela de primeiro acesso | Conforme o esperado. | Conforme o esperado. | Aprovado |
| MOV-01 | Movimentacoes validas | entrada 2000; saída "SAIDA " 300,50; saída 10,25 (Pendente) | Entradas 2000.00, saidas 310.75, saldo 2689.25 e 3 registros listados | Conforme o esperado. | Conforme o esperado. | Aprovado |
| DES-01 | Cadastro de despesa e prazo | descrição "   "; valor 0/-5/abc/12,5; datas 31/02/2026, 29/02/2027, 10-12-2026, 10/12/2026 | Entradas invalidas sao recusadas; despesa cadastrada com vencimento 10/12/2026 e status Pendente | Conforme o esperado. | Conforme o esperado. | Aprovado |
| DES-02 | Despesa fixa | fixa em dias (opções inválidas 9, 7, 0, -3); fixa mensal; fixa de 1 mês em 31/01/2026 | Proximos vencimentos: 15/12/2026 (10 dias), 01/01/2027 (mensal) e 28/02/2026 (31/01 + 1 mes) | Conforme o esperado. | Conforme o esperado. | Aprovado |
| PAG-01 | Pagamento e data de pagamento | ID 9; 0; ID 1 com data 31/04/2026 e depois 05/12/2026; pagar de novo | Despesa paga com data 05/12/2026, registro vinculado vira Pago e segundo pagamento e recusado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| AVI-01 | Avisos de vencimento (7 dias) | 6 despesas: vencida (-6 dias), hoje, +7 dias, +8 dias e 2 pagas; menu Avisos e novo login | Avisos listam A (VENCIDA), B (VENCE HOJE) e C (VENCE EM 7 DIA(S)); D, E e F nao aparecem; aviso repetido no login | Conforme o esperado. | Conforme o esperado. | Aprovado |
| AVI-02 | Despesa fixa paga reabre no ciclo seguinte | fixa mensal com vencimento no mês anterior, paga; abrir Avisos | Aviso 'VENCE HOJE' com prazo igual a data atual (mesmo dia do mes seguinte) e segundo registro Pendente nas movimentacoes | Conforme o esperado. | Conforme o esperado. | Aprovado |
| INV-01 | Investimentos (cadastro, evolucao, rendimento, saque) | CDB (tipo vazio, valor inicial 0/-5/abc, atual -1); duplicado; evolução +10% (dia 0/32, mês 13/0, ano 1899); saques 0, 2000, 100,5, 999,5 e saque após resgate total | Validacoes recusam entradas ruins; evolucao +10% leva a 1100.00; saques parcial e total registram entradas (total 1100.00); saldo 2100.00 | Conforme o esperado. | Conforme o esperado. | Aprovado |
| INV-02 | Evolucao com data impossivel | evolução com 31/02/2026 e depois 28/02/2026 | Data 31/02/2026 recusada; historico guarda somente a data valida 28/02/2026 | Aceitou 31/02/2026 e gravou no histórico ("Data: 31/02/2026"). (Reprovado) | Conforme o esperado. | Aprovado |
| INV-03 | Evolucao com taxa que zera/inverte o investimento | taxas -150, -100 e -50 sobre R$ 1000,00 | Taxas <= -100% sao recusadas; -50% aplicado; nenhum valor atual negativo | Aceitou -150%: "Depois: R$ -500.00"; após -50%, "Valor Atual: R$ -250.00". (Reprovado) | Conforme o esperado. | Aprovado |
| INV-04 | Saque total com resto de arredondamento | R$ 100,00 evoluído em +3,333%; sacar o valor exibido (103,33) | Status Resgatado e valor atual 0.00 (sem sobra de centavos) | "Novo Valor Atual: R$ 0.00 \| Novo Status: Saque Parcial" (sobra de R$ 0,003 invisível; não consegue resgatar de novo). (Reprovado) | Conforme o esperado. | Aprovado |
| REL-01 | Relatorio bancario completo | entrada 2000, saída 300,50, CDB 500 -> 530,40; relatório em texto e relatório geral | Relatorio lista conta, movimentacoes, investimento e resumo; relatorio geral mostra o usuario e o saldo final 2699.50 | Conforme o esperado. | Conforme o esperado. | Aprovado |
| MOV-02 | Movimentacao com tipo/valor invalidos | tipos "despesa" e "saída" (acentuada); valores abc/0/-5; depois dados válidos | Somente movimentacoes com tipo entrada/saida e valor positivo sao registradas (2 registros) | Registrou os 3 lançamentos inválidos; tipo "despesa" e valor 0/"abc" ficaram de fora dos totais sem aviso. (Reprovado) | Conforme o esperado. | Aprovado |
| PER-02 | Nao salvar ao sair | usuário criado; sair respondendo Não | Nenhum arquivo dados_financas.txt e mensagem 'Nada foi salvo' | Conforme o esperado. | Conforme o esperado. | Aprovado |
| PER-03 | Salvar agora (opcao [3]) e respostas invalidas no salvamento | opção [3] Salvar agora; sair com respostas "x", "talvez", "s" | Arquivo criado pela opcao [3]; resposta 'talvez' gera 'Nao entendi' | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-01 | Limite de 50 movimentacoes | 50 movimentações + a 51ª | Mensagem de limite atingido e total de entradas 50.00 | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-02 | Limite de 50 despesas | 50 despesas + a 51ª | Mensagem de limite de despesas/movimentacoes | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-03 | Limite de 30 investimentos | 30 investimentos + o 31º | Mensagem de limite de investimentos | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-04 | Limite de 50 historicos de evolucao | 50 evoluções + a 51ª | Mensagem de limite de historico | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-05 | Limite de 10 usuarios | 10 usuários + o 11º | Mensagem de limite maximo de usuarios | Conforme o esperado. | Conforme o esperado. | Aprovado |
| LIM-06 | Saque com a lista de movimentacoes cheia | 50 movimentações; CDB 100,00; sacar 40,00 | Saque recusado (investimento continua 100.00) OU entrada registrada; nunca o valor sumir | Saque feito ("Novo Valor Atual: R$ 60.00") sem criar a entrada; total de entradas não mudou (R$ 50.00). (Reprovado) | Conforme o esperado. | Aprovado |
| LON-01 | Nome de usuario maior que o campo | nome de usuário com 150 caracteres e demais dados válidos | Conta 123, agencia 1, tipo Corrente (campos seguintes lidos nos prompts certos) | Campos deslocados: apareceu "Conta Corrente: 1 \| Ag: 1000" em vez de conta 123 e agência 1. (Reprovado) | Conforme o esperado. | Aprovado |
| LON-02 | Nome de investimento longo no saque | investimento com nome de 90 caracteres; sacar 10,00; listar movimentações | Descricao truncada em 99 caracteres, tipo 'entrada' preservado e sem erro de memoria | Descrição passou de 100 bytes e invadiu o campo seguinte: "...XXXXXentrada". (Reprovado) | Conforme o esperado. | Aprovado |
| EOF-01 | Fim da entrada em menu | entrada encerrada dentro do menu da área do usuário | Programa encerra sem travar e sem erro de memoria | Conforme o esperado. | Conforme o esperado. | Aprovado |
| PER-01 | Ciclo .txt completo | cadastro + movimentações + despesas (comum e fixa) + pagamento + investimento + evolução + saque; salvar; reabrir; carregar; relatório | Dados carregados identicos aos salvos (conta, movimentacoes, despesas, investimento, historico) | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-01 | Load: arquivo inexistente | sem dados_financas.txt | Segue direto para o primeiro cadastro, sem aviso de erro | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-02 | Load: arquivo vazio | arquivo de 0 bytes | Tratado como sem dados, sem erro | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-03 | Load: so comentarios | arquivo só com comentários # | Tratado como sem dados, sem erro | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-04 | Load: versao incompativel | VERSAO=2 | Arquivo rejeitado e renomeado para dados_financas_danificado.txt | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-05 | Load: arquivo truncado | arquivo cortado em 12 linhas | Arquivo rejeitado e renomeado; nenhum usuario recuperado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-06 | Load: 2o usuario corrompido | CONTA_NUMERO=abc no 2º usuário | Recupera o 1o usuario, rejeita e renomeia o arquivo | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-07 | Load: valor numerico invalido | REG_VALOR=abc | Arquivo rejeitado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-08 | Load: QTD_USUARIOS acima do limite | QTD_USUARIOS=11 | Arquivo rejeitado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-09 | Load: QTD_REGISTROS acima do limite | QTD_REGISTROS=51 | Arquivo rejeitado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-10 | Load: sem FIM_ARQUIVO | linha FIM_ARQUIVO removida | Arquivo considerado incompleto e renomeado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-11 | Load: chaves fora de ordem | NOME e SENHA com a ordem trocada | Arquivo rejeitado | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-12 | Load: terminadores CRLF | arquivo com fim de linha CRLF | Carrega normalmente | Conforme o esperado. | Conforme o esperado. | Aprovado |
| ARQ-13 | Load: data de vencimento impossivel | DES_PRAZO_PAGAMENTO=99/99/9999 | Arquivo rejeitado (data invalida) em vez de carregar uma data impossivel | Carregou o arquivo sem rejeitar a data 99/99/9999. Em execução separada, entrar na conta e abrir os Avisos gerou AddressSanitizer: stack-buffer-overflow em diaSerial. (Reprovado) | Conforme o esperado. | Aprovado |
| ARQ-14 | Save: falha de gravacao | dados_financas.txt é um diretório; salvar ao sair | Mensagem de erro de gravacao e aviso de que os dados NAO foram salvos | Conforme o esperado. | Conforme o esperado. | Aprovado |
| EOF-02 | Fim da entrada no meio de um cadastro | entrada encerrada no prompt de dinheiro do cadastro | Idealmente encerrar; o codigo repete o prompt indefinidamente | Repete o prompt indefinidamente (travou até o limite de tempo). (Limitação) | Repete o prompt indefinidamente (travou até o limite de tempo). | Limitação conhecida (não corrigida) |

## 6. Teste de mesa

### 6.1 Saque total de um investimento com centavos (cenário INV-04, erro E-05)

Estado inicial: `investimentos[0]`: `valorInicial = 100.00`, `valorAtual = 100.00`, status "Ativo"; `qtdHistoricos = 0`; `qtdRegistros = 0`.

| Passo | Entrada / operação | Variáveis relevantes | Resultado |
| :--- | :--- | :--- | :--- |
| 1 | Menu Investimentos > 4 (evolução); investimento 1; data 01/01/2026; taxa `3,333` | `taxa = 3.333`; `evolucao = 100 * (3.333 / 100) = 3.333`; `valorAtual = 100 + 3.333 = 103.333` (103.332999999999998 em `double`) | `valorAtual` guarda 103.333, mas a tela mostra **103.33**; `qtdHistoricos = 1` |
| 2 | Menu Investimentos > 5 (sacar); investimento 1 | Tela: "Maximo R$ 103.33" | Usuário digita `103,33` |
| 3 | Validação do saque | `valorSaque = 103.33`; `valorSaque > 0` verdadeiro; `103.33 > 103.333 + 0.005` falso (original: `103.33 > 103.333` falso) | Saque aceito |
| 4 | Subtração | `valorAtual = 103.333 - 103.33 = 0.003` | sobra de 0,3 centavo |
| 5a | **Original:** `valorAtual == 0`? | `0.003 == 0` é falso | status = "Saque Parcial"; tela mostra `Novo Valor Atual: R$ 0.00`; investimento fica preso (novo saque: "Saldo insuficiente") |
| 5b | **Corrigido:** `valorAtual < 0.005`? | `0.003 < 0.005` é verdadeiro | `valorAtual = 0.0`; status = **"Resgatado"** |
| 6 | Registro da entrada | `registros[0]`: "Saque Investimento: CDB", tipo `entrada`, status `Pago`, valor `103.33`; `qtdRegistros = 1` | Resumo bancário: entradas +103.33 |
| Resultado final | | Original: `Saque Parcial` / 0.003. Corrigido: `Resgatado` / 0.00 | Corrigido, um novo saque mostra "ja foi totalmente resgatado" |

### 6.2 Ciclo salvar -> encerrar -> reabrir -> carregar (versão simplificada do cenário PER-01)

Usuário Ana (saldo inicial 1000.00) com a movimentação "Salario" (entrada, 2000.00) e a despesa "Luz" (12.50, vence 10/12/2026), que cria o registro 2 como saída Pendente.

| Passo | Operação | Estado em memória | Arquivo `dados_financas.txt` |
| :--- | :--- | :--- | :--- |
| 1 | Sessão 1: cadastros feitos | `qtdUsuarios = 1`; `qtdRegistros = 2`; `qtdDespesas = 1`; `despesas[0].indiceRegistroRelatorio = 1` | ainda não existe |
| 2 | Sair > relatório geral: Não > salvar: **Sim** | `salvarUsuariosArquivo` percorre os 1 usuário(s) | `VERSAO=1`, `QTD_USUARIOS=1`, bloco `USUARIO=1 ... FIM_USUARIO=1`, com `QTD_REGISTROS=2`, `REG_DESCRICAO=Salario`, `REG_VALOR=2000.00`, `QTD_DESPESAS=1`, `DES_PRAZO_PAGAMENTO=10/12/2026`, `DES_STATUS=PENDENTE`, `DES_DATA_PAGAMENTO=00/00/0000`, `DES_INDICE_REGISTRO=1` e a última linha `FIM_ARQUIVO=1` |
| 3 | Programa encerra | memória liberada | arquivo permanece em disco |
| 4 | Sessão 2: `carregarDadosAoIniciar` | `carregarUsuariosArquivo` lê `VERSAO=1`, `QTD_USUARIOS=1`, depois o bloco do usuário e `FIM_ARQUIVO=1` -> `CARREGAR_OK`; `qtdUsuarios = 1` | lido sem alterações |
| 5 | Login e Relatório > texto | `registros[0]` = Salario/entrada/2000.00; `registros[1]` = Luz/saida/Pendente/12.50; `despesas[0].paga = 0` | — |
| Resultado final | | Entradas 2000.00, saídas 12.50, saldo 2987.50 | O relatório da sessão 2 é idêntico ao da sessão 1 (conferido por comparação de texto no teste PER-01) |

## 7. Limitações e observações fora do escopo (não alteradas)

| ID | Observação |
| :--- | :--- |
| L-01 | **Fim da entrada (Ctrl+Z / Ctrl+D) no meio de um cadastro trava o programa** (EOF-02): os laços de validação repetem o prompt para sempre. Em menus não ocorre: `lerInt` devolve 0, e todos os menus têm a opção 0 (EOF-01 aprovado). Corrigir exigiria tratar o fim da entrada nas 17 chamadas de `fgets` que seguem sem verificar o retorno. Não foi feito para não alterar a estrutura de leitura de outros módulos |
| L-02 | `atoi`/`atof` aceitam texto parcial ("12abc" vira 12) e devolvem 0 para texto inválido em: saldo inicial, valor atual do investimento, taxa de evolução, dia/mês/ano da evolução. Onde 0 é recusado (agência, conta, valor inicial, saque) o erro aparece; nos demais, 0 é aceito |
| L-03 | `intervaloDias` e `intervaloMeses` de despesa fixa não têm limite superior: valores como 2.000.000.000 deixam `somarDiasData` muito lenta (laço dia a dia) ou estouram `int` em `adicionarMesesData` |
| L-04 | `calcularTotais` soma toda saída, inclusive despesas "Pendente"; o saldo diminui no cadastro da despesa, não no pagamento. É regra de projeto das etapas anteriores, não foi alterada |
| L-05 | O relatório bancário em texto lista movimentações e investimentos; as despesas aparecem só como movimentações (não há seção própria de prazo/pagamento) |
| L-06 | O `.txt` grava valores com 2 casas decimais: um valor com mais casas (103.333) volta como 103.33 após salvar/carregar. É o formato documentado e não foi alterado |
| L-07 | `salvarUsuariosArquivo` abre o arquivo em modo `"w"` (trunca antes de gravar); uma falha no meio da gravação perderia o arquivo anterior. O erro de abertura e de gravação é detectado e informado (ARQ-14) |
| L-08 | A senha fica em texto puro no `.txt` (limitação já registrada em `FORMATO_ARQUIVO_TXT.md`) |
| L-09 | Com `-Wwrite-strings`, aparecem alertas por passar literais a parâmetros `char[]`. Em C89 isso é válido; mudar exigiria alterar protótipos |

## 8. Conclusão

- **Validado:** cadastro, login e remoção de usuário; movimentações; despesas (comum, fixa, prazo, pagamento, data de pagamento e avisos de 7 dias); investimentos (cadastro, exibição, evolução, rendimento e saque); relatório bancário e relatório geral; limites de todos os vetores; salvar/carregar `.txt` (ciclo completo, não salvar, salvar agora, falha de gravação) e 13 variações de arquivo ausente, vazio, truncado e corrompido.
- **Corrigido:** 8 erros reais (E-01 a E-08), mais 2 itens de revisão de bibliotecas (P-01 e P-02).
- **Resultado:** 42 de 43 cenários aprovados depois das correções, sem nenhum erro de memória nos sanitizers; o único cenário restante é a limitação L-01.
- **Compilação:** `gcc -std=c89 -Wall -Wextra -pedantic` com 0 erros e 0 alertas (também limpo em `gnu89`, `c99`, `gnu99` e `c11`).
- **Windows/Dev-C++:** execução adiada na Etapa B e realizada na Finalização Técnica, conforme a seção 9.

## 9. Revalidação da Finalização Técnica (02/12/2026)

A revisão de nomes e comentários foi validada no Windows com GCC 4.9.2 (TDM64 do Dev-C++). Foram compiladas a base anterior à revisão (`51d2fdc`), a versão integrada (`137fa8b`) e a cópia local com as duas edições preexistentes.

```powershell
gcc -std=c89 -Wall -Wextra -pedantic -Werror "controleFinanças.c" -o controleFinancas.exe
```

Cada versão compilou com zero erros e zero avisos. Quatro sessões do console por versão foram executadas com entradas roteirizadas e dados fictícios em diretórios temporários. As datas de vencimento foram calculadas a partir da data local da execução.

| Verificação | Resultado observado |
| :--- | :--- |
| Menus e conta | Opção inválida rejeitada. Primeiro cadastro, criação e remoção de segundo usuário, rejeição de senha incorreta, login e logout aprovados. |
| Movimentações, despesas e investimentos | Entrada, saída com vírgula decimal, despesa comum, despesa fixa mensal e pagamento aprovados. O investimento evoluiu de R$ 500,00 para R$ 600,00 e o saque parcial de R$ 50,00 foi lançado como entrada. |
| Avisos de vencimento | Despesas pendentes vencidas, de hoje e de sete dias foram exibidas no submenu e após o login. A despesa paga e as de oito ou mais dias ficaram fora dos avisos. |
| Relatórios | Resumo, relatório completo e relatório de encerramento foram exibidos. Com saldo inicial de R$ 1.000,00, entradas de R$ 2.050,00 e saídas de R$ 610,50, o saldo final foi R$ 2.439,50. |
| Persistência VERSAO=1 | Salvar ao sair, carregar em nova execução, salvar pelo menu e descartar alterações foram aprovados. O relatório completo e o arquivo salvo foram idênticos entre as três versões. A regravação e a saída sem salvar preservaram o arquivo byte a byte. |

As 12 sessões terminaram com código de saída 0. A captura da saída valida o texto e os fluxos do console, com inspeção visual da limpeza de tela reservada para a demonstração.
