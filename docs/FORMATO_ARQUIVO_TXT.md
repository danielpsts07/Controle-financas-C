# Formato do Arquivo `.txt` de Persistência (`dados_financas.txt`)

## Objetivo

Definir o formato textual estruturado utilizado por `controleFinanças.c` para salvar e carregar todos os dados dos usuários entre execuções do sistema, compatível com as estruturas `Usuario`, `ContaBancaria`, `RegistroRelatorio`, `Investimento`, `HistoricoInvestimento`, `Despesa` e `Data`.

## Regras Gerais

- **Formato:** uma informação por linha no padrão `CHAVE=valor` (separada pelo primeiro `=`).
- **Comentários e linhas em branco:** linhas vazias (ou contendo apenas espaços/tabulações) e linhas iniciadas por `#` são ignoradas na leitura.
- **Ordem estrita:** a leitura é sequencial e exige que as chaves apareçam na ordem exata definida abaixo.
- **Textos:** valores textuais vão até o fim da linha e podem conter espaços.
- **Datas:** representadas como `DD/MM/AAAA`. Quando não há data associada (como em despesa ainda não paga), grava-se `00/00/0000`.
- **Valores decimais:** gravados com ponto decimal e duas casas (`%.2f`), utilizando `stdio.h` (`fprintf` / `sscanf`).
- **Status de pagamento da despesa:** `DES_STATUS=PAGA` (`Despesa.paga = 1`) ou `DES_STATUS=PENDENTE` (`Despesa.paga = 0`).
- **Arquivo padrão:** `dados_financas.txt`, gravado e lido no diretório atual de execução do programa.

> **Limitação conhecida (projeto acadêmico):** a senha do usuário (`SENHA=...`) é armazenada em texto puro no arquivo `.txt`. Por isso, `dados_financas.txt` e `dados_financas_danificado.txt` estão listados no `.gitignore` para não serem versionados.

---

## Mapeamento de Chaves para Estruturas em C

### Cabeçalho e Rodapé do Arquivo

| Chave | Tipo / Valor | Descrição |
| :--- | :--- | :--- |
| `VERSAO` | `int` (`1`) | Versão do formato (`VERSAO_ARQUIVO`). |
| `QTD_USUARIOS` | `int` (`0..MAX_USUARIOS`) | Quantidade de usuários gravados no arquivo (`totalUsuariosCadastrados`). |
| `FIM_ARQUIVO` | `int` (`1`) | Marcador obrigatório de fim de arquivo íntegro. |

### `Usuario` e `ContaBancaria`

| Chave | Campo na struct | Descrição |
| :--- | :--- | :--- |
| `USUARIO` | *(índice 1-based)* | Início do bloco do usuário `k`. |
| `NOME` | `Usuario.nome` | Nome do usuário. |
| `SENHA` | `Usuario.senha` | Senha do usuário. |
| `CONTA_TIPO` | `Usuario.conta.tipo` | Tipo da conta (`Corrente`, `Poupanca`, `Salario`). |
| `CONTA_NUMERO` | `Usuario.conta.numeroConta` | Número da conta bancária. |
| `CONTA_AGENCIA` | `Usuario.conta.agencia` | Número da agência. |
| `CONTA_DINHEIRO_INICIAL` | `Usuario.conta.dinheiroInicial` | Saldo inicial da conta. |
| `FIM_USUARIO` | *(índice 1-based)* | Marcador de encerramento do bloco do usuário `k`. |

### `RegistroRelatorio` (`Usuario.registros[]`)

| Chave | Campo na struct | Descrição |
| :--- | :--- | :--- |
| `QTD_REGISTROS` | `Usuario.qtdRegistros` | Quantidade de registros (`0..MAX_REGISTROS`). |
| `REGISTRO` | *(índice 1-based)* | Início do registro `i`. |
| `REG_DESCRICAO` | `RegistroRelatorio.descricao` | Descrição da movimentação. |
| `REG_TIPO` | `RegistroRelatorio.tipo` | Tipo (`entrada` ou `saida`). |
| `REG_STATUS` | `RegistroRelatorio.status` | Status (`Pago`, `Pendente`, etc.). |
| `REG_VALOR` | `RegistroRelatorio.valor` | Valor da movimentação. |

### `Investimento` (`Usuario.investimentos[]`)

| Chave | Campo na struct | Descrição |
| :--- | :--- | :--- |
| `QTD_INVESTIMENTOS` | `Usuario.qtdInvestimentos` | Quantidade de investimentos (`0..MAX_INVESTIMENTOS`). |
| `INVESTIMENTO` | *(índice 1-based)* | Início do investimento `i`. |
| `INV_NOME` | `Investimento.nome` | Nome do investimento. |
| `INV_TIPO` | `Investimento.tipo` | Tipo (`CDB`, `Tesouro`, `Acoes`, etc.). |
| `INV_STATUS` | `Investimento.status` | Status (`Ativo`, `Saque Parcial`, `Resgatado`). |
| `INV_VALOR_INICIAL` | `Investimento.valorInicial` | Valor inicialmente aplicado. |
| `INV_VALOR_ATUAL` | `Investimento.valorAtual` | Valor atual do investimento. |
| `INV_RENDIMENTO` | `Investimento.rendimento` | Rendimento acumulado. |

### `HistoricoInvestimento` (`Usuario.historicos[]`)

| Chave | Campo na struct | Descrição |
| :--- | :--- | :--- |
| `QTD_HISTORICOS` | `Usuario.qtdHistoricos` | Quantidade de históricos (`0..MAX_HISTORICOS`). |
| `HISTORICO` | *(índice 1-based)* | Início do histórico `i`. |
| `HIS_NOME_INVESTIMENTO` | `HistoricoInvestimento.nomeInvestimento` | Nome do investimento relacionado. |
| `HIS_PERIODO` | `HistoricoInvestimento.periodo` | Data da atualização (`DD/MM/AAAA`). |
| `HIS_VALOR_ANTERIOR` | `HistoricoInvestimento.valorAnterior` | Valor antes da atualização. |
| `HIS_VALOR_ATUALIZADO` | `HistoricoInvestimento.valorAtualizado` | Valor após a atualização. |
| `HIS_EVOLUCAO` | `HistoricoInvestimento.evolucao` | Variação monetária no período. |

### `Despesa` (`Usuario.despesas[]`)

| Chave | Campo na struct | Descrição |
| :--- | :--- | :--- |
| `QTD_DESPESAS` | `Usuario.qtdDespesas` | Quantidade de despesas (`0..MAX_DESPESAS`). |
| `DESPESA` | *(índice 1-based)* | Início da despesa `i`. |
| `DES_ID` | `Despesa.id` | Identificador da despesa. |
| `DES_DESCRICAO` | `Despesa.descricao` | Descrição da despesa. |
| `DES_VALOR` | `Despesa.valor` | Valor da despesa. |
| `DES_PRAZO_PAGAMENTO` | `Despesa.prazoPagamento` | Prazo de vencimento (`DD/MM/AAAA`). |
| `DES_STATUS` | `Despesa.paga` | `PAGA` (`1`) ou `PENDENTE` (`0`). |
| `DES_DATA_PAGAMENTO` | `Despesa.dataPagamento` | Data em que foi paga (`00/00/0000` se pendente). |
| `DES_INDICE_REGISTRO` | `Despesa.indiceRegistroRelatorio` | Índice em `registros[]` (`-1` se sem vínculo). |
| `DES_FIXA` | `Despesa.fixa` | `1` se despesa fixa recorrente, `0` caso contrário. |
| `DES_INTERVALO_DIAS` | `Despesa.intervaloDias` | Intervalo de repetição em dias. |
| `DES_INTERVALO_MESES` | `Despesa.intervaloMeses` | Intervalo de repetição em meses. |
| `DES_PROXIMO_VENCIMENTO` | `Despesa.proximoVencimento` | Próxima data prevista de vencimento (`DD/MM/AAAA`). |

---

## Exemplo Completo (1 Usuário)

```text
# SISTEMA DE GESTAO FINANCEIRA - ARQUIVO DE DADOS
# Gerado automaticamente pelo programa. Nao edite manualmente.
# Datas: DD/MM/AAAA (00/00/0000 = sem data). Valores com ponto decimal.
VERSAO=1
QTD_USUARIOS=1

USUARIO=1
NOME=Maria Teste
SENHA=abcd
CONTA_TIPO=Corrente
CONTA_NUMERO=123
CONTA_AGENCIA=1
CONTA_DINHEIRO_INICIAL=1000.00
QTD_REGISTROS=1
REGISTRO=1
REG_DESCRICAO=Conta de luz
REG_TIPO=saida
REG_STATUS=Pago
REG_VALOR=120.50
QTD_INVESTIMENTOS=1
INVESTIMENTO=1
INV_NOME=CDB Banco
INV_TIPO=CDB
INV_STATUS=Ativo
INV_VALOR_INICIAL=500.00
INV_VALOR_ATUAL=530.40
INV_RENDIMENTO=30.40
QTD_HISTORICOS=1
HISTORICO=1
HIS_NOME_INVESTIMENTO=CDB Banco
HIS_PERIODO=01/12/2026
HIS_VALOR_ANTERIOR=520.00
HIS_VALOR_ATUALIZADO=530.40
HIS_EVOLUCAO=10.40
QTD_DESPESAS=1
DESPESA=1
DES_ID=1
DES_DESCRICAO=Conta de luz
DES_VALOR=120.50
DES_PRAZO_PAGAMENTO=10/12/2026
DES_STATUS=PAGA
DES_DATA_PAGAMENTO=05/12/2026
DES_INDICE_REGISTRO=0
DES_FIXA=0
DES_INTERVALO_DIAS=0
DES_INTERVALO_MESES=0
DES_PROXIMO_VENCIMENTO=10/12/2026
FIM_USUARIO=1

FIM_ARQUIVO=1
```

---

## Comportamento do Carregamento (`load`)

1. **Arquivo inexistente (`CARREGAR_SEM_ARQUIVO`):** inicializa com `totalUsuariosCadastrados = 0` sem exibir erro e segue direto para a tela `BEM-VINDO` para o primeiro cadastro.
2. **Arquivo vazio ou `QTD_USUARIOS=0` (`CARREGAR_VAZIO`):** tratado sem falhas da mesma forma que arquivo inexistente.
3. **Arquivo válido (`CARREGAR_OK`):** carrega todos os usuários na abertura do sistema, exibe a tela `BEM-VINDO DE VOLTA!` com a quantidade de pessoas cadastradas e aguarda `ENTER`.
4. **Arquivo danificado ou versão incompatível (`CARREGAR_ERRO`):**
   - Mantém em memória apenas os usuários lidos integralmente antes do ponto de erro (recuperação parcial segura).
   - Remove eventual cópia anterior de `dados_financas_danificado.txt` e renomeia o arquivo corrompido para `dados_financas_danificado.txt`.
   - Exibe uma tela `ATENCAO` em linguagem simples informando quantas pessoas foram recuperadas e onde a cópia foi guardada.
