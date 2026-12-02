/*
 * Sistema de Gestão Financeira
 * Programação Estruturada — UNEB Campus II
 * Aplicação de console em C89, com módulos lógicos em um único arquivo.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <limits.h>

#define MAX_USUARIOS 10
#define MAX_REGISTROS 50
#define MAX_DESPESAS MAX_REGISTROS
#define MAX_INVESTIMENTOS 30
#define MAX_HISTORICOS 50
#define TAM_TEXTO 100
#define ARQUIVO_DADOS       "dados_financas.txt"
#define ARQUIVO_DANIFICADO  "dados_financas_danificado.txt"
#define VERSAO_ARQUIVO      1
#define TAM_LINHA_ARQUIVO   256

/* Códigos de retorno de carregarUsuariosArquivo. */
#define CARREGAR_ERRO        -1
#define CARREGAR_SEM_ARQUIVO  0
#define CARREGAR_OK           1
#define CARREGAR_VAZIO        2

/* ========================== Tipos de dados ========================== */
typedef struct {
    char descricao[TAM_TEXTO];
    char tipo[20];
    char status[30];
    double valor;
} RegistroRelatorio;

typedef struct {
    char nome[TAM_TEXTO];
    char tipo[30];
    char status[30];
    double valorInicial;
    double valorAtual;
    double rendimento;
} Investimento;

typedef struct {
    int dia;
    int mes;
    int ano;
} Data;

typedef struct {
    int id;
    char descricao[TAM_TEXTO];
    double valor;
    Data prazoPagamento;
    int paga;
    Data dataPagamento;
    int indiceRegistroRelatorio;
    int fixa;
    int intervaloDias;
    int intervaloMeses;
    Data proximoVencimento;
} Despesa;

typedef struct {
    char nomeInvestimento[TAM_TEXTO];
    Data periodo;
    double valorAnterior;
    double valorAtualizado;
    double evolucao;
} HistoricoInvestimento;

typedef struct {
    char tipo[30];
    int numeroConta;
    int agencia;
    double dinheiroInicial;
} ContaBancaria;

typedef struct {
    char nome[TAM_TEXTO];
    char senha[30];
    ContaBancaria conta;
    RegistroRelatorio registros[MAX_REGISTROS];
    int qtdRegistros;
    Investimento investimentos[MAX_INVESTIMENTOS];
    int qtdInvestimentos;
    HistoricoInvestimento historicos[MAX_HISTORICOS];
    int qtdHistoricos;
    Despesa despesas[MAX_DESPESAS];
    int qtdDespesas;
} Usuario;

/* ======================= Estado compartilhado ======================= */
/* As posições de 0 a totalUsuariosCadastrados - 1 concentram os dados ativos.
   Os menus selecionam um usuário por índice e passam seu endereço às operações. */
Usuario usuariosCadastrados[MAX_USUARIOS];
int totalUsuariosCadastrados = 0;

/* ====================== Tipo de opção de menu ======================= */
struct MenuOpcao {
    int codigo;    /* Número aceito pelo menu. */
    char nome[60]; /* Rótulo exibido ao usuário. */
};

/* ============================ Protótipos ============================ */

/* --- 1. Entrada e calendário --- */
int    lerInt(char mensagem[]);
int    lerLinha(char prompt[], char destino[], int capacidade);
void   lerTexto(char prompt[], char destino[], int capacidade);
int    lerDescricaoObrigatoria(char prompt[], char destino[], int capacidade);
int    lerDataObrigatoria(char prompt[], int *dia, int *mes, int *ano);
int    lerDouble(char prompt[], double *destino, int permiteNegativo, int permiteZero);
double lerValorPositivo(char prompt[]);
void   trocarVirgulaPorPonto(char texto[]);
int    interpretarData(char texto[], int *dia, int *mes, int *ano);
int    dataValida(Data data);
long   diaSerial(Data data);
int    compararDatas(Data primeiraData, Data segundaData);
int    dataAtualLocal(int *dia, int *mes, int *ano);
int    diasNoMes(int mes, int ano);
Data   somarDiasData(Data base, int dias);
Data   adicionarMesesData(Data base, int meses);
Data   calcularProximoVencimento(Data base, int intervaloMeses, int intervaloDias);

/* --- 2. Interface e navegação --- */
void limparTela(void);
void pausa(void);
void cabecalho(char titulo[], char subtitulo[], const ContaBancaria *conta);
int  opcaoExiste(struct MenuOpcao opcoes[], int quantidadeOpcoes, int escolha);
int  escolherOpcao(struct MenuOpcao opcoes[], char titulo[], char subtitulo[],
                   const ContaBancaria *conta, int quantidadeOpcoes);
int  perguntarSimNao(char pergunta[]);
void menuInvestimentos(int indiceUsuario);
void menuDespesas(int indiceUsuario);
void menuRelatorio(int indiceUsuario);
void areaUsuario(int indiceUsuario);
void menuConfigUsuarios(void);

/* --- 3. Cadastro e autenticação --- */
void lerNomeUsuario(char nome[], int capacidade);
void lerTipoConta(char tipo[]);
void lerSenhaUsuario(char senha[], int capacidade);
void cadastrarUsuario(void);
void removerUsuario(void);
int  fazerLogin(void);

/* --- 4. Movimentações --- */
void cadastrarMovimentacao(Usuario *usuario);
void exibirMovimentacoes(const Usuario *usuario);

/* --- 5. Despesas --- */
void atualizarDespesasFixas(Usuario *usuario, Data hoje);
void cadastrarDespesaComTipo(Usuario *usuario, int despesaFixa);
void cadastrarDespesa(Usuario *usuario);
void cadastrarDespesaFixa(Usuario *usuario);
void exibirDespesas(Usuario *usuario);
void exibirAvisos(Usuario *usuario, Data hoje);
void pagarDespesa(Usuario *usuario);

/* --- 6. Investimentos --- */
void   lerDataAtualizacao(Data *periodo);
void   cadastrarInvestimento(Usuario *usuario);
void   calcularRendimentos(Usuario *usuario);
void   exibirInvestimentos(Usuario *usuario);
void   evolucaoInvestimento(Usuario *usuario);
void   sacarInvestimento(Usuario *usuario);
void   listarInvestimentosParaEscolha(const Usuario *usuario);
double calcularRendimentoInvestimento(Investimento investimento);

/* --- 7. Relatório bancário --- */
void   resumoBancario(const Usuario *usuario);
void   gerarRelatorioTexto(Usuario *usuario);
void   relatorioGeralEncerramento(void);
void   calcularTotais(const Usuario *usuario, double *totalEntradas, double *totalSaidas);
double calcularSaldo(double dinheiroInicial, double totalEntradas, double totalSaidas);

/* --- 8. Persistência em arquivo .txt --- */
int  lerCampoArquivo(FILE *arquivo, const char chave[], char valor[], int capacidade);
int  lerInteiroArquivo(FILE *arquivo, const char chave[], int *destino);
int  lerDoubleArquivo(FILE *arquivo, const char chave[], double *destino);
int  lerDataArquivo(FILE *arquivo, const char chave[], Data *destino);
void escreverDataArquivo(FILE *arquivo, const char chave[], Data data);
void salvarUsuarioArquivo(FILE *arquivo, const Usuario *usuario, int numero);
int  salvarUsuariosArquivo(const char nomeArquivo[], const Usuario listaUsuarios[], int quantidadeUsuarios);
int  carregarUsuarioArquivo(FILE *arquivo, Usuario *usuario);
int  carregarUsuariosArquivo(const char nomeArquivo[], Usuario listaUsuarios[], int *quantidadeCarregada);
void carregarDadosAoIniciar(void);
int  salvarDadosComAviso(void);
void perguntarSalvarAoSair(void);

/* ======================= Entrada e calendário ======================= */

int lerInt(char mensagem[])
{
    char entrada[64];
    int indiceCaractere, inicioNumero, fimNumero, numeroValido, resultadoLeitura;
    long valorLongo;
    char *fimConversao;

    for (;;) {
        resultadoLeitura = lerLinha(mensagem, entrada, sizeof entrada);
        if (resultadoLeitura == 0)
            return 0;

        if (resultadoLeitura < 0) {
            printf("Entrada invalida. Digite apenas numeros.\n");
            continue;
        }

        inicioNumero = 0;
        fimNumero = (int)strlen(entrada);
        while (inicioNumero < fimNumero && isspace((unsigned char)entrada[inicioNumero]))
            inicioNumero++;
        while (fimNumero > inicioNumero && isspace((unsigned char)entrada[fimNumero - 1]))
            fimNumero--;

        numeroValido = 1;
        if (inicioNumero == fimNumero) {
            numeroValido = 0;
        } else {
            indiceCaractere = inicioNumero;
            if (entrada[indiceCaractere] == '-' || entrada[indiceCaractere] == '+')
                indiceCaractere++;
            if (indiceCaractere == fimNumero) {
                numeroValido = 0;
            } else {
                while (indiceCaractere < fimNumero) {
                    if (!isdigit((unsigned char)entrada[indiceCaractere]))
                        numeroValido = 0;
                    indiceCaractere++;
                }
            }
        }

        if (numeroValido) {
            entrada[fimNumero] = '\0';
            valorLongo = strtol(&entrada[inicioNumero], &fimConversao, 10);
            if (*fimConversao == '\0' && valorLongo >= INT_MIN && valorLongo <= INT_MAX)
                return (int)valorLongo;
        }

        printf("Entrada invalida. Digite um numero inteiro valido.\n");
    }
}

int dataValida(Data data)
{
    int diasPorMes[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int ultimoDiaDoMes;

    if (data.ano < 1 || data.mes < 1 || data.mes > 12 || data.dia < 1)
        return 0;

    ultimoDiaDoMes = diasPorMes[data.mes - 1];
    if (data.mes == 2 &&
        (data.ano % 400 == 0 ||
         (data.ano % 4 == 0 && data.ano % 100 != 0))) {
        ultimoDiaDoMes = 29;
    }
    return data.dia <= ultimoDiaDoMes;
}

/* Converte uma data válida em contagem de dias para calcular intervalos. */
long diaSerial(Data data)
{
    int diasPorMes[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    long totalDias = 0;
    int anoAnterior, mesAnterior;

    for (anoAnterior = 1; anoAnterior < data.ano; anoAnterior++) {
        if (anoAnterior % 400 == 0 || (anoAnterior % 4 == 0 && anoAnterior % 100 != 0))
            totalDias += 366;
        else
            totalDias += 365;
    }

    for (mesAnterior = 1; mesAnterior < data.mes; mesAnterior++) {
        totalDias += diasPorMes[mesAnterior - 1];
        if (mesAnterior == 2 &&
            (data.ano % 400 == 0 ||
             (data.ano % 4 == 0 && data.ano % 100 != 0))) {
            totalDias += 1;
        }
    }

    totalDias += data.dia;
    return totalDias;
}

int compararDatas(Data primeiraData, Data segundaData)
{
    if (primeiraData.ano != segundaData.ano)
        return primeiraData.ano < segundaData.ano ? -1 : 1;
    if (primeiraData.mes != segundaData.mes)
        return primeiraData.mes < segundaData.mes ? -1 : 1;
    if (primeiraData.dia != segundaData.dia)
        return primeiraData.dia < segundaData.dia ? -1 : 1;
    return 0;
}

int dataAtualLocal(int *dia, int *mes, int *ano)
{
    time_t agora;
    struct tm *dataLocal;

    agora = time(NULL);
    dataLocal = localtime(&agora);
    if (dataLocal == NULL)
        return 0;

    *dia = dataLocal->tm_mday;
    *mes = dataLocal->tm_mon + 1;
    *ano = dataLocal->tm_year + 1900;
    return 1;
}

int diasNoMes(int mes, int ano)
{
    int diasPorMes[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int ultimoDiaDoMes;

    if (mes < 1 || mes > 12)
        return 30;
    ultimoDiaDoMes = diasPorMes[mes - 1];
    if (mes == 2 && (ano % 400 == 0 || (ano % 4 == 0 && ano % 100 != 0)))
        ultimoDiaDoMes = 29;
    return ultimoDiaDoMes;
}

Data somarDiasData(Data base, int dias)
{
    Data res = base;
    int limite;

    while (dias > 0) {
        limite = diasNoMes(res.mes, res.ano);
        res.dia++;
        if (res.dia > limite) {
            res.dia = 1;
            res.mes++;
            if (res.mes > 12) {
                res.mes = 1;
                res.ano++;
            }
        }
        dias--;
    }
    return res;
}

/* Se o mês de destino for mais curto, usa seu último dia. */
Data adicionarMesesData(Data base, int meses)
{
    Data res = base;
    int totalMeses;
    int limite;

    totalMeses = (res.ano * 12) + (res.mes - 1) + meses;
    res.ano = totalMeses / 12;
    res.mes = (totalMeses % 12) + 1;
    limite = diasNoMes(res.mes, res.ano);
    if (res.dia > limite)
        res.dia = limite;
    return res;
}

Data calcularProximoVencimento(Data base, int intervaloMeses, int intervaloDias)
{
    if (intervaloMeses > 0)
        return adicionarMesesData(base, intervaloMeses);
    if (intervaloDias > 0)
        return somarDiasData(base, intervaloDias);
    return base;
}

/* Retorna 1 com a linha lida, 0 se a leitura falhar e -1 se a linha exceder
   o espaço disponível. No último caso, descarta o restante da linha. */
int lerLinha(char prompt[], char destino[], int capacidade)
{
    int tamanho;
    int proximoCaractere;
    char *quebraDeLinha;

    if (capacidade < 2)
        return 0;
    printf("%s", prompt);
    if (fgets(destino, capacidade, stdin) == NULL)
        return 0;

    quebraDeLinha = strchr(destino, '\n');
    if (quebraDeLinha == NULL) {
        proximoCaractere = getchar();
        if (proximoCaractere != '\n' && proximoCaractere != EOF) {
            while (proximoCaractere != '\n' && proximoCaractere != EOF)
                proximoCaractere = getchar();
            return -1;
        }
    }

    tamanho = (int)strcspn(destino, "\r\n");
    destino[tamanho] = '\0';
    return 1;
}

int lerDescricaoObrigatoria(char prompt[], char destino[], int capacidade)
{
    int resultadoLeitura;
    int inicio;
    int fim;
    int indiceCaractere;

    for (;;) {
        resultadoLeitura = lerLinha(prompt, destino, capacidade);
        if (resultadoLeitura == 0)
            return 0;
        if (resultadoLeitura < 0) {
            printf("Descricao muito longa. Use ate %d caracteres.\n",
                   capacidade - 1);
        } else {
            inicio = 0;
            fim = (int)strlen(destino);
            while (inicio < fim && isspace((unsigned char)destino[inicio]))
                inicio++;
            while (fim > inicio && isspace((unsigned char)destino[fim - 1]))
                fim--;

            if (inicio == fim) {
                printf("A descricao nao pode ficar vazia.\n");
            } else {
                for (indiceCaractere = 0; indiceCaractere < fim - inicio; indiceCaractere++) {
                    destino[indiceCaractere] = destino[inicio + indiceCaractere];
                }
                destino[fim - inicio] = '\0';
                return 1;
            }
        }
    }
}

int interpretarData(char texto[], int *dia, int *mes, int *ano)
{
    int tamanho;
    int indiceCaractere;
    Data dataInformada;

    tamanho = (int)strlen(texto);
    if (tamanho != 10 || texto[2] != '/' || texto[5] != '/')
        return 0;

    for (indiceCaractere = 0; indiceCaractere < 10; indiceCaractere++) {
        if (indiceCaractere != 2 && indiceCaractere != 5 && !isdigit((unsigned char)texto[indiceCaractere]))
            return 0;
    }

    dataInformada.dia = (texto[0] - '0') * 10 + (texto[1] - '0');
    dataInformada.mes = (texto[3] - '0') * 10 + (texto[4] - '0');
    dataInformada.ano = (texto[6] - '0') * 1000 +
                    (texto[7] - '0') * 100 +
                    (texto[8] - '0') * 10 +
                    (texto[9] - '0');

    if (!dataValida(dataInformada))
        return 0;
    *dia = dataInformada.dia;
    *mes = dataInformada.mes;
    *ano = dataInformada.ano;
    return 1;
}

int lerDataObrigatoria(char prompt[], int *dia, int *mes, int *ano)
{
    char entrada[32];
    int resultadoLeitura;

    for (;;) {
        resultadoLeitura = lerLinha(prompt, entrada, sizeof entrada);
        if (resultadoLeitura == 0)
            return 0;
        if (resultadoLeitura < 0 || !interpretarData(entrada, dia, mes, ano)) {
            printf("Data invalida. Informe uma data real no formato DD/MM/AAAA.\n");
        } else {
            return 1;
        }
    }
}

int lerDouble(char prompt[], double *destino, int permiteNegativo, int permiteZero)
{
    char entrada[64];
    int resultadoLeitura;
    int indiceCaractere, inicioNumero, fimNumero;
    int separadoresDecimais, temDigito, numeroValido;
    double valorConvertido;

    for (;;) {
        resultadoLeitura = lerLinha(prompt, entrada, sizeof entrada);
        if (resultadoLeitura == 0)
            return 0;

        if (resultadoLeitura < 0) {
            printf("Valor invalido. Informe um numero valido.\n");
            continue;
        }

        inicioNumero = 0;
        fimNumero = (int)strlen(entrada);
        while (inicioNumero < fimNumero && isspace((unsigned char)entrada[inicioNumero]))
            inicioNumero++;
        while (fimNumero > inicioNumero && isspace((unsigned char)entrada[fimNumero - 1]))
            fimNumero--;

        separadoresDecimais = 0;
        temDigito = 0;
        numeroValido = 1;

        if (inicioNumero == fimNumero) {
            numeroValido = 0;
        } else {
            indiceCaractere = inicioNumero;
            if (entrada[indiceCaractere] == '-' || entrada[indiceCaractere] == '+') {
                if (entrada[indiceCaractere] == '-' && !permiteNegativo)
                    numeroValido = 0;
                indiceCaractere++;
            }

            while (indiceCaractere < fimNumero) {
                if (entrada[indiceCaractere] == ',')
                    entrada[indiceCaractere] = '.';

                if (entrada[indiceCaractere] == '.') {
                    separadoresDecimais++;
                    if (separadoresDecimais > 1)
                        numeroValido = 0;
                } else if (isdigit((unsigned char)entrada[indiceCaractere])) {
                    temDigito = 1;
                } else {
                    numeroValido = 0;
                }
                indiceCaractere++;
            }
        }

        if (numeroValido && temDigito) {
            entrada[fimNumero] = '\0';
            valorConvertido = atof(&entrada[inicioNumero]);
            if ((permiteNegativo || valorConvertido >= 0.0) &&
                (permiteZero || valorConvertido > 0.0 || (permiteNegativo && valorConvertido < 0.0))) {
                *destino = valorConvertido;
                return 1;
            }
        }

        if (!permiteNegativo && !permiteZero)
            printf("Valor invalido. Informe um numero positivo.\n");
        else if (!permiteNegativo)
            printf("Valor invalido. Informe um numero maior ou igual a zero.\n");
        else
            printf("Valor invalido. Informe um numero valido.\n");
    }
}

double lerValorPositivo(char prompt[])
{
    double valor;
    if (!lerDouble(prompt, &valor, 0, 0))
        return -1.0;
    return valor;
}

void lerTexto(char prompt[], char destino[], int capacidade)
{
    int caractereDescartado;

    printf("%s", prompt);
    if (fgets(destino, capacidade, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    if (strchr(destino, '\n') == NULL) {
        caractereDescartado = getchar();
        while (caractereDescartado != '\n' && caractereDescartado != EOF)
            caractereDescartado = getchar();
    }
    destino[strcspn(destino, "\r\n")] = '\0';
}

void trocarVirgulaPorPonto(char texto[])
{
    int indiceCaractere;
    for (indiceCaractere = 0; texto[indiceCaractere] != '\0'; indiceCaractere++) {
        if (texto[indiceCaractere] == ',') texto[indiceCaractere] = '.';
    }
}

/* ======================= Interface de console ======================= */
void limparTela(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausa(void)
{
    int caractereLido;
    printf("\nPressione ENTER para continuar...");
    caractereLido = getchar();
    while (caractereLido != '\n' && caractereLido != EOF)
        caractereLido = getchar();
}

void cabecalho(char titulo[], char subtitulo[], const ContaBancaria *conta)
{
    printf("==========================================\n");
    printf("   SISTEMA DE GESTAO FINANCEIRA\n");
    printf("==========================================\n");
    printf("  %s\n", titulo);
    if (conta != NULL) {
        printf("  Conta %s: %d | Ag: %d\n",
               conta->tipo,
               conta->numeroConta,
               conta->agencia);
    } else if (subtitulo[0] != '\0') {
        printf("  %s\n", subtitulo);
    }
    printf("------------------------------------------\n");
}

int opcaoExiste(struct MenuOpcao opcoes[], int quantidadeOpcoes, int escolha)
{
    int indiceOpcao;
    for (indiceOpcao = 0; indiceOpcao < quantidadeOpcoes; indiceOpcao++)
        if (opcoes[indiceOpcao].codigo == escolha)
            return 1;
    return 0;
}

int escolherOpcao(struct MenuOpcao opcoes[], char titulo[], char subtitulo[],
                  const ContaBancaria *conta, int quantidadeOpcoes)
{
    int indiceOpcao, escolha;

    for (;;) {
        limparTela();
        cabecalho(titulo, subtitulo, conta);
        for (indiceOpcao = 0; indiceOpcao < quantidadeOpcoes; indiceOpcao++)
            printf("  [%d] %s\n", opcoes[indiceOpcao].codigo, opcoes[indiceOpcao].nome);
        printf("------------------------------------------\n");

        escolha = lerInt("Escolha uma opcao: ");
        if (opcaoExiste(opcoes, quantidadeOpcoes, escolha))
            return escolha;

        printf("Opcao invalida! Tente novamente.\n");
        pausa();
    }
}

/* Usa o primeiro caractere após os espaços iniciais. Retorna 1 para
   1/S/s e 0 para 2/N/n ou quando a leitura termina. */
int perguntarSimNao(char pergunta[])
{
    char entrada[64];
    int indiceResposta, caractereResposta;
    for (;;) {
        printf("%s\n", pergunta);
        printf("  [1] Sim\n");
        printf("  [2] Nao\n");
        printf("Digite 1 ou 2 e aperte ENTER: ");
        if (fgets(entrada, sizeof entrada, stdin) == NULL)
            return 0;
        if (strchr(entrada, '\n') == NULL) {
            caractereResposta = getchar();
            while (caractereResposta != '\n' && caractereResposta != EOF)
                caractereResposta = getchar();
        }
        indiceResposta = 0;
        while (entrada[indiceResposta] != '\0' && isspace((unsigned char)entrada[indiceResposta]))
            indiceResposta++;
        if (entrada[indiceResposta] == '1' || entrada[indiceResposta] == 's' || entrada[indiceResposta] == 'S')
            return 1;
        if (entrada[indiceResposta] == '2' || entrada[indiceResposta] == 'n' || entrada[indiceResposta] == 'N')
            return 0;
        printf("\nNao entendi sua resposta. Digite 1 para SIM ou 2 para NAO.\n\n");
    }
}

/* ===================== Cadastro e autenticação ====================== */

void lerNomeUsuario(char nome[], int capacidade)
{
    int indiceUsuario;
    int nomeRepetido;

    do {
        nomeRepetido = 0;
        if (!lerDescricaoObrigatoria("\nNome de usuario: ", nome, capacidade)) {
            nome[0] = '\0';
            return;
        }

        for (indiceUsuario = 0; indiceUsuario < totalUsuariosCadastrados; indiceUsuario++) {
            if (strcmp(usuariosCadastrados[indiceUsuario].nome, nome) == 0) {
                printf("Erro: Nome de usuario ja existe!\n");
                nomeRepetido = 1;
                break;
            }
        }
    } while (nomeRepetido == 1);
}

void lerTipoConta(char tipo[])
{
    int opcaoTipo;

    do {
        printf("\nTipo de Conta Bancaria:\n");
        printf("1 - Conta Corrente\n");
        printf("2 - Conta Poupanca\n");
        printf("3 - Conta Salario\n");
        opcaoTipo = lerInt("Opcao: ");

        if (opcaoTipo == 1) {
            strcpy(tipo, "Corrente");
        } else if (opcaoTipo == 2) {
            strcpy(tipo, "Poupanca");
        } else if (opcaoTipo == 3) {
            strcpy(tipo, "Salario");
        } else {
            printf("Erro: Opcao invalida! Escolha 1, 2 ou 3.\n");
        }
    } while (opcaoTipo < 1 || opcaoTipo > 3);
}

void lerSenhaUsuario(char senha[], int capacidade)
{
    int indiceCaractere;
    int senhaValida;
    int resultadoLeitura;

    do {
        int temEspaco = 0;
        int qtdCaracteres = 0;
        senhaValida = 1;

        resultadoLeitura = lerLinha("Crie uma senha (minimo 4 caracteres, sem espacos): ",
                          senha, capacidade);
        if (resultadoLeitura == 0) {
            senha[0] = '\0';
            return;
        }
        if (resultadoLeitura < 0) {
            printf("Erro: Senha muito longa! Use ate %d caracteres.\n",
                   capacidade - 1);
            senhaValida = 0;
            continue;
        }

        for (indiceCaractere = 0; senha[indiceCaractere] != '\0'; indiceCaractere++) {
            if (isspace((unsigned char)senha[indiceCaractere])) {
                temEspaco = 1;
            }
            qtdCaracteres++;
        }

        if (qtdCaracteres < 4) {
            printf("Erro: A senha deve ter pelo menos 4 caracteres!\n");
            senhaValida = 0;
        } else if (temEspaco == 1) {
            printf("Erro: A senha nao pode conter espacos!\n");
            senhaValida = 0;
        }
    } while (senhaValida == 0);
}

/* Só inclui a conta no total de usuários após validar os dados do cadastro. */
void cadastrarUsuario(void)
{
    int indiceUsuario;
    int contaRepetida;
    int primeiroCadastro = (totalUsuariosCadastrados == 0);

    if (totalUsuariosCadastrados >= MAX_USUARIOS) {
        printf("\nLimite maximo de usuarios atingido!\n");
        return;
    }

    lerNomeUsuario(usuariosCadastrados[totalUsuariosCadastrados].nome, TAM_TEXTO);
    if (usuariosCadastrados[totalUsuariosCadastrados].nome[0] == '\0')
        return;

    if (!lerDouble("Quantidade de dinheiro total inicial (ex: 1000, 0 ou -50): R$ ",
                   &usuariosCadastrados[totalUsuariosCadastrados].conta.dinheiroInicial, 1, 1)) {
        return;
    }

    do {
        usuariosCadastrados[totalUsuariosCadastrados].conta.agencia = lerInt("Numero da agencia: ");
        if (usuariosCadastrados[totalUsuariosCadastrados].conta.agencia <= 0) {
            printf("Erro: Informe uma agencia maior que zero!\n");
        }
    } while (usuariosCadastrados[totalUsuariosCadastrados].conta.agencia <= 0);

    do {
        contaRepetida = 0;
        usuariosCadastrados[totalUsuariosCadastrados].conta.numeroConta = lerInt("Numero da conta bancaria: ");

        if (usuariosCadastrados[totalUsuariosCadastrados].conta.numeroConta <= 0) {
            printf("Erro: O numero da conta deve ser maior que zero!\n");
            contaRepetida = 1;
        } else {
            for (indiceUsuario = 0; indiceUsuario < totalUsuariosCadastrados; indiceUsuario++) {
                if (usuariosCadastrados[indiceUsuario].conta.numeroConta ==
                    usuariosCadastrados[totalUsuariosCadastrados].conta.numeroConta) {
                    printf("Erro: Numero de conta ja existe!\n");
                    contaRepetida = 1;
                    break;
                }
            }
        }
    } while (contaRepetida == 1);

    lerTipoConta(usuariosCadastrados[totalUsuariosCadastrados].conta.tipo);
    lerSenhaUsuario(usuariosCadastrados[totalUsuariosCadastrados].senha, 30);
    if (usuariosCadastrados[totalUsuariosCadastrados].senha[0] == '\0')
        return;

    usuariosCadastrados[totalUsuariosCadastrados].qtdRegistros = 0;
    usuariosCadastrados[totalUsuariosCadastrados].qtdInvestimentos = 0;
    usuariosCadastrados[totalUsuariosCadastrados].qtdHistoricos = 0;
    usuariosCadastrados[totalUsuariosCadastrados].qtdDespesas = 0;
    totalUsuariosCadastrados++;

    if (primeiroCadastro)
        printf("\nPrimeiro usuario criado com sucesso!\n");
    else
        printf("\nUsuario cadastrado com sucesso!\n");
}

void removerUsuario(void)
{
    int indiceUsuario;
    int indiceUsuarioRemovido;
    int resultadoLeitura;
    char senhaConfirmacao[30];

    if (totalUsuariosCadastrados == 0) {
        printf("\nNenhum usuario para remover.\n");
        return;
    }

    printf("\n--- REMOVER USUARIO ---\n");
    for (indiceUsuario = 0; indiceUsuario < totalUsuariosCadastrados; indiceUsuario++) {
        printf("%d - %s\n", indiceUsuario + 1, usuariosCadastrados[indiceUsuario].nome);
    }
    printf("0 - Cancelar\n");
    indiceUsuarioRemovido = lerInt("\nEscolha o usuario que deseja remover: ") - 1;

    if (indiceUsuarioRemovido >= 0 && indiceUsuarioRemovido < totalUsuariosCadastrados) {
        printf("Digite a senha do usuario '%s' para confirmar a remocao: ",
               usuariosCadastrados[indiceUsuarioRemovido].nome);
        resultadoLeitura = lerLinha("", senhaConfirmacao, sizeof senhaConfirmacao);
        if (resultadoLeitura <= 0) {
            printf("\nErro: Senha incorreta! O usuario nao foi removido.\n");
            return;
        }

        if (strcmp(usuariosCadastrados[indiceUsuarioRemovido].senha, senhaConfirmacao) == 0) {
            for (indiceUsuario = indiceUsuarioRemovido; indiceUsuario < totalUsuariosCadastrados - 1; indiceUsuario++) {
                usuariosCadastrados[indiceUsuario] = usuariosCadastrados[indiceUsuario + 1];
            }
            totalUsuariosCadastrados--;
            printf("\nUsuario removido com sucesso!\n");
        } else {
            printf("\nErro: Senha incorreta! O usuario nao foi removido.\n");
        }
    } else if (indiceUsuarioRemovido != -1) {
        printf("\nUsuario invalido!\n");
    }
}

/* Retorna o índice do usuário autenticado ou -1 se o login não ocorrer. */
int fazerLogin(void)
{
    int indiceUsuario;
    int indiceUsuarioSelecionado;
    int resultadoLeitura;
    char senhaTentativa[30];

    printf("\n--- ESCOLHA O USUARIO PARA LOGIN ---\n");
    for (indiceUsuario = 0; indiceUsuario < totalUsuariosCadastrados; indiceUsuario++) {
        printf("%d - %s (Conta %s: %d)\n",
               indiceUsuario + 1,
               usuariosCadastrados[indiceUsuario].nome,
               usuariosCadastrados[indiceUsuario].conta.tipo,
               usuariosCadastrados[indiceUsuario].conta.numeroConta);
    }
    printf("0 - Cancelar\n");
    indiceUsuarioSelecionado = lerInt("\nUsuario: ") - 1;

    if (indiceUsuarioSelecionado >= 0 && indiceUsuarioSelecionado < totalUsuariosCadastrados) {
        printf("Digite a senha de '%s': ", usuariosCadastrados[indiceUsuarioSelecionado].nome);
        resultadoLeitura = lerLinha("", senhaTentativa, sizeof senhaTentativa);
        if (resultadoLeitura <= 0) {
            printf("\nErro: Senha incorreta!\n");
            pausa();
            return -1;
        }

        if (strcmp(usuariosCadastrados[indiceUsuarioSelecionado].senha, senhaTentativa) == 0) {
            printf("\nLogin realizado com sucesso! Bem-vindo(a), %s.\n",
                   usuariosCadastrados[indiceUsuarioSelecionado].nome);
            return indiceUsuarioSelecionado;
        } else {
            printf("\nErro: Senha incorreta!\n");
            pausa();
        }
    } else if (indiceUsuarioSelecionado != -1) {
        printf("\nUsuario invalido!\n");
        pausa();
    }
    return -1;
}

/* ========================== Movimentações =========================== */
void cadastrarMovimentacao(Usuario *usuario)
{
    int indiceCaractere;
    double valorLido;
    int indiceRegistro;

    if (usuario->qtdRegistros < MAX_REGISTROS) {
        indiceRegistro = usuario->qtdRegistros;

        if (!lerDescricaoObrigatoria("\nDescricao: ",
                                     usuario->registros[indiceRegistro].descricao, TAM_TEXTO)) {
            return;
        }

        do {
            if (!lerDescricaoObrigatoria("Tipo (Entrada ou Saida): ",
                                         usuario->registros[indiceRegistro].tipo, 20)) {
                return;
            }

            for (indiceCaractere = 0; usuario->registros[indiceRegistro].tipo[indiceCaractere] != '\0'; indiceCaractere++) {
                usuario->registros[indiceRegistro].tipo[indiceCaractere] =
                    (char)tolower((unsigned char)usuario->registros[indiceRegistro].tipo[indiceCaractere]);
            }

            if (strcmp(usuario->registros[indiceRegistro].tipo, "entrada") != 0 &&
                strcmp(usuario->registros[indiceRegistro].tipo, "saida") != 0) {
                printf("Erro: Tipo invalido! Digite Entrada ou Saida.\n");
            }
        } while (strcmp(usuario->registros[indiceRegistro].tipo, "entrada") != 0 &&
                 strcmp(usuario->registros[indiceRegistro].tipo, "saida") != 0);

        if (!lerDescricaoObrigatoria("Status (Pago, Pendente etc.): ",
                                     usuario->registros[indiceRegistro].status, 30)) {
            return;
        }

        valorLido = lerValorPositivo("Valor: R$ ");
        if (valorLido <= 0.0) return;
        usuario->registros[indiceRegistro].valor = valorLido;

        usuario->qtdRegistros++;

        printf("\nMovimentacao cadastrada!\n");

    } else {
        printf("\nLimite de registros atingido!\n");
    }
}

void exibirMovimentacoes(const Usuario *usuario)
{
    int indiceRegistro;
    if (usuario->qtdRegistros == 0) {
        printf("\nNenhuma movimentacao cadastrada.\n");
    } else {
        printf("\n===== MOVIMENTACOES DE %s =====\n", usuario->nome);

        for (indiceRegistro = 0; indiceRegistro < usuario->qtdRegistros; indiceRegistro++) {
            printf("\nRegistro %d\n", indiceRegistro + 1);
            printf("Descricao: %s\n", usuario->registros[indiceRegistro].descricao);
            printf("Tipo: %s\n", usuario->registros[indiceRegistro].tipo);
            printf("Status: %s\n", usuario->registros[indiceRegistro].status);
            printf("Valor: R$ %.2f\n", usuario->registros[indiceRegistro].valor);
        }
    }
}

/* ====================== Despesas e vencimentos ====================== */
/* Reabre uma despesa fixa paga após seu prazo. Se faltar espaço no
   histórico de movimentações, o novo ciclo fica com vínculo -1. */
void atualizarDespesasFixas(Usuario *usuario, Data hoje)
{
    int indiceDespesa;
    int indiceNovoRegistro;
    Despesa *despesa;

    if (!dataValida(hoje)) return;

    for (indiceDespesa = 0; indiceDespesa < usuario->qtdDespesas; indiceDespesa++) {
        despesa = &usuario->despesas[indiceDespesa];
        if (despesa->fixa && despesa->paga && compararDatas(hoje, despesa->prazoPagamento) > 0) {
            despesa->prazoPagamento = despesa->proximoVencimento;
            despesa->proximoVencimento =
                calcularProximoVencimento(despesa->prazoPagamento,
                                          despesa->intervaloMeses, despesa->intervaloDias);
            despesa->paga = 0;
            despesa->dataPagamento.dia = 0;
            despesa->dataPagamento.mes = 0;
            despesa->dataPagamento.ano = 0;

            if (usuario->qtdRegistros < MAX_REGISTROS) {
                indiceNovoRegistro = usuario->qtdRegistros;
                despesa->indiceRegistroRelatorio = indiceNovoRegistro;
                strcpy(usuario->registros[indiceNovoRegistro].descricao, despesa->descricao);
                strcpy(usuario->registros[indiceNovoRegistro].tipo, "saida");
                strcpy(usuario->registros[indiceNovoRegistro].status, "Pendente");
                usuario->registros[indiceNovoRegistro].valor = despesa->valor;
                usuario->qtdRegistros++;
            } else {
                despesa->indiceRegistroRelatorio = -1;
            }
        }
    }
}

/* Registra a despesa e a saída pendente vinculada após validar os campos. */
void cadastrarDespesaComTipo(Usuario *usuario, int despesaFixa)
{
    Despesa novaDespesa;
    int indiceRegistro;
    int ehMensal;
    int unidadeIntervalo;
    int intervalo;
    double valorLido;

    if (usuario->qtdDespesas >= MAX_DESPESAS ||
        usuario->qtdRegistros >= MAX_REGISTROS) {
        printf("\nLimite de despesas ou movimentacoes atingido!\n");
        return;
    }

    novaDespesa.id = 0;
    novaDespesa.descricao[0] = '\0';
    novaDespesa.valor = 0.0;
    novaDespesa.prazoPagamento.dia = 0;
    novaDespesa.prazoPagamento.mes = 0;
    novaDespesa.prazoPagamento.ano = 0;
    novaDespesa.paga = 0;
    novaDespesa.dataPagamento.dia = 0;
    novaDespesa.dataPagamento.mes = 0;
    novaDespesa.dataPagamento.ano = 0;
    novaDespesa.indiceRegistroRelatorio = -1;
    novaDespesa.fixa = despesaFixa ? 1 : 0;
    novaDespesa.intervaloDias = 0;
    novaDespesa.intervaloMeses = 0;
    novaDespesa.proximoVencimento.dia = 0;
    novaDespesa.proximoVencimento.mes = 0;
    novaDespesa.proximoVencimento.ano = 0;

    if (!lerDescricaoObrigatoria("\nDescricao da despesa: ",
                                 novaDespesa.descricao, sizeof novaDespesa.descricao)) {
        return;
    }

    valorLido = lerValorPositivo("Valor: R$ ");
    if (valorLido <= 0.0) return;
    novaDespesa.valor = valorLido;

    if (!lerDataObrigatoria("Prazo de pagamento (DD/MM/AAAA): ",
                            &novaDespesa.prazoPagamento.dia,
                            &novaDespesa.prazoPagamento.mes,
                            &novaDespesa.prazoPagamento.ano)) {
        return;
    }

    if (novaDespesa.fixa) {
        do {
            ehMensal = lerInt("A cobranca e mensal? (1 - Sim / 2 - Nao): ");
            if (ehMensal != 1 && ehMensal != 2)
                printf("Opcao invalida. Digite 1 ou 2.\n");
        } while (ehMensal != 1 && ehMensal != 2);

        if (ehMensal == 1) {
            novaDespesa.intervaloMeses = 1;
        } else {
            do {
                unidadeIntervalo = lerInt("Intervalo em (1 - Dias / 2 - Meses): ");
                if (unidadeIntervalo != 1 && unidadeIntervalo != 2)
                    printf("Opcao invalida. Digite 1 ou 2.\n");
            } while (unidadeIntervalo != 1 && unidadeIntervalo != 2);

            do {
                intervalo = lerInt("Informe o intervalo (maior que 0): ");
                if (intervalo <= 0 ||
                    (unidadeIntervalo == 1 && intervalo > 3650) ||
                    (unidadeIntervalo == 2 && intervalo > 120)) {
                    printf("Intervalo invalido. Informe um valor entre 1 e %d.\n",
                           unidadeIntervalo == 1 ? 3650 : 120);
                }
            } while (intervalo <= 0 ||
                     (unidadeIntervalo == 1 && intervalo > 3650) ||
                     (unidadeIntervalo == 2 && intervalo > 120));

            if (unidadeIntervalo == 1)
                novaDespesa.intervaloDias = intervalo;
            else
                novaDespesa.intervaloMeses = intervalo;
        }
        novaDespesa.proximoVencimento =
            calcularProximoVencimento(novaDespesa.prazoPagamento,
                                      novaDespesa.intervaloMeses, novaDespesa.intervaloDias);
    } else {
        novaDespesa.proximoVencimento = novaDespesa.prazoPagamento;
    }

    novaDespesa.id = usuario->qtdDespesas + 1;
    novaDespesa.paga = 0;
    indiceRegistro = usuario->qtdRegistros;
    novaDespesa.indiceRegistroRelatorio = indiceRegistro;

    usuario->despesas[usuario->qtdDespesas] = novaDespesa;
    strcpy(usuario->registros[indiceRegistro].descricao, novaDespesa.descricao);
    strcpy(usuario->registros[indiceRegistro].tipo, "saida");
    strcpy(usuario->registros[indiceRegistro].status, "Pendente");
    usuario->registros[indiceRegistro].valor = novaDespesa.valor;

    usuario->qtdDespesas++;
    usuario->qtdRegistros++;

    if (novaDespesa.fixa) {
        printf("\nDespesa fixa cadastrada com vencimento em %02d/%02d/%04d.\n",
               novaDespesa.prazoPagamento.dia,
               novaDespesa.prazoPagamento.mes,
               novaDespesa.prazoPagamento.ano);
        printf("Proximo ciclo previsto: %02d/%02d/%04d.\n",
               novaDespesa.proximoVencimento.dia,
               novaDespesa.proximoVencimento.mes,
               novaDespesa.proximoVencimento.ano);
    } else {
        printf("\nDespesa cadastrada com vencimento em %02d/%02d/%04d.\n",
               novaDespesa.prazoPagamento.dia,
               novaDespesa.prazoPagamento.mes,
               novaDespesa.prazoPagamento.ano);
    }
}

void cadastrarDespesa(Usuario *usuario)
{
    cadastrarDespesaComTipo(usuario, 0);
}

void cadastrarDespesaFixa(Usuario *usuario)
{
    cadastrarDespesaComTipo(usuario, 1);
}

void exibirDespesas(Usuario *usuario)
{
    int indiceDespesa;
    Data hoje;
    Despesa despesa;

    if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
        atualizarDespesasFixas(usuario, hoje);

    if (usuario->qtdDespesas == 0) {
        printf("\nNenhuma despesa com vencimento cadastrada.\n");
        return;
    }

    printf("\n===== DESPESAS DE %s =====\n", usuario->nome);
    for (indiceDespesa = 0; indiceDespesa < usuario->qtdDespesas; indiceDespesa++) {
        despesa = usuario->despesas[indiceDespesa];
        printf("\nID: %d | %s | R$ %.2f",
               despesa.id,
               despesa.descricao,
               despesa.valor);
        if (despesa.fixa) {
            if (despesa.intervaloMeses == 1)
                printf(" [FIXA - Mensal]\n");
            else if (despesa.intervaloMeses > 1)
                printf(" [FIXA - A cada %d meses]\n", despesa.intervaloMeses);
            else
                printf(" [FIXA - A cada %d dias]\n", despesa.intervaloDias);
        } else {
            printf("\n");
        }
        printf("Vencimento: %02d/%02d/%04d\n",
               despesa.prazoPagamento.dia,
               despesa.prazoPagamento.mes,
               despesa.prazoPagamento.ano);
        if (despesa.paga) {
            printf("Status: [PAGO] | Data de pagamento: %02d/%02d/%04d\n",
                   despesa.dataPagamento.dia,
                   despesa.dataPagamento.mes,
                   despesa.dataPagamento.ano);
            if (despesa.fixa) {
                printf("Proximo pagamento: %02d/%02d/%04d\n",
                       despesa.proximoVencimento.dia,
                       despesa.proximoVencimento.mes,
                       despesa.proximoVencimento.ano);
            }
        } else {
            printf("Status: Pendente\n");
        }
    }
}

/* Depois de atualizar as despesas fixas, lista somente as pendentes
   vencidas, as de hoje e as dos próximos sete dias corridos. */
void exibirAvisos(Usuario *usuario, Data hoje)
{
    int indiceDespesa;
    int exibiuAviso;
    int comparacaoVencimento;
    int diasAteVencimento;
    long diferencaEmDias;
    long serialHoje;

    if (!dataValida(hoje)) {
        printf("\nNao foi possivel obter uma data atual valida para os avisos.\n");
        return;
    }

    atualizarDespesasFixas(usuario, hoje);

    exibiuAviso = 0;
    serialHoje = diaSerial(hoje);
    printf("\n===== AVISOS DE VENCIMENTO =====\n");
    for (indiceDespesa = 0; indiceDespesa < usuario->qtdDespesas; indiceDespesa++) {
        if (usuario->despesas[indiceDespesa].paga == 0) {
            comparacaoVencimento = compararDatas(usuario->despesas[indiceDespesa].prazoPagamento, hoje);
            diferencaEmDias = diaSerial(usuario->despesas[indiceDespesa].prazoPagamento) - serialHoje;

            if (!(comparacaoVencimento > 0 && diferencaEmDias > 7)) {
                exibiuAviso = 1;
                if (comparacaoVencimento < 0) {
                    printf("VENCIDA | ");
                } else if (comparacaoVencimento == 0) {
                    printf("VENCE HOJE | ");
                } else {
                    diasAteVencimento = (int)diferencaEmDias;
                    printf("VENCE EM %d DIA(S) | ", diasAteVencimento);
                }
                printf("ID: %d | %s | R$ %.2f | Prazo: %02d/%02d/%04d\n",
                       usuario->despesas[indiceDespesa].id,
                       usuario->despesas[indiceDespesa].descricao,
                       usuario->despesas[indiceDespesa].valor,
                       usuario->despesas[indiceDespesa].prazoPagamento.dia,
                       usuario->despesas[indiceDespesa].prazoPagamento.mes,
                       usuario->despesas[indiceDespesa].prazoPagamento.ano);
            }
        }
    }

    if (!exibiuAviso)
        printf("Nenhuma despesa pendente vence nos proximos sete dias.\n");
}

/* Registra a data de pagamento e marca a saída vinculada como paga,
   quando o índice da movimentação for válido. */
void pagarDespesa(Usuario *usuario)
{
    int idDespesa;
    int indiceDespesa;
    int indiceRegistro;
    Data dataPagamento;

    if (usuario->qtdDespesas == 0) {
        printf("\nNenhuma despesa cadastrada para pagar.\n");
        return;
    }

    exibirDespesas(usuario);
    idDespesa = lerInt("\nID da despesa a pagar (0 para cancelar): ");
    if (idDespesa == 0) return;
    if (idDespesa < 1 || idDespesa > usuario->qtdDespesas) {
        printf("\nID de despesa invalido.\n");
        return;
    }

    indiceDespesa = idDespesa - 1;
    if (usuario->despesas[indiceDespesa].paga) {
        printf("\nEssa despesa ja foi paga em %02d/%02d/%04d.\n",
               usuario->despesas[indiceDespesa].dataPagamento.dia,
               usuario->despesas[indiceDespesa].dataPagamento.mes,
               usuario->despesas[indiceDespesa].dataPagamento.ano);
        if (usuario->despesas[indiceDespesa].fixa) {
            printf("Proximo pagamento: %02d/%02d/%04d.\n",
                   usuario->despesas[indiceDespesa].proximoVencimento.dia,
                   usuario->despesas[indiceDespesa].proximoVencimento.mes,
                   usuario->despesas[indiceDespesa].proximoVencimento.ano);
        }
        return;
    }

    if (!lerDataObrigatoria("Data do pagamento (DD/MM/AAAA): ",
                            &dataPagamento.dia,
                            &dataPagamento.mes,
                            &dataPagamento.ano)) {
        return;
    }

    usuario->despesas[indiceDespesa].dataPagamento = dataPagamento;
    usuario->despesas[indiceDespesa].paga = 1;
    if (usuario->despesas[indiceDespesa].fixa) {
        usuario->despesas[indiceDespesa].proximoVencimento =
            calcularProximoVencimento(usuario->despesas[indiceDespesa].prazoPagamento,
                                      usuario->despesas[indiceDespesa].intervaloMeses,
                                      usuario->despesas[indiceDespesa].intervaloDias);
    }

    indiceRegistro = usuario->despesas[indiceDespesa].indiceRegistroRelatorio;
    if (indiceRegistro >= 0 && indiceRegistro < usuario->qtdRegistros)
        strcpy(usuario->registros[indiceRegistro].status, "Pago");

    printf("\nDespesa \"%s\" marcada como [PAGO] em %02d/%02d/%04d.\n",
           usuario->despesas[indiceDespesa].descricao,
           dataPagamento.dia,
           dataPagamento.mes,
           dataPagamento.ano);
    if (usuario->despesas[indiceDespesa].fixa) {
        printf("Proximo pagamento previsto: %02d/%02d/%04d.\n",
               usuario->despesas[indiceDespesa].proximoVencimento.dia,
               usuario->despesas[indiceDespesa].proximoVencimento.mes,
               usuario->despesas[indiceDespesa].proximoVencimento.ano);
    }
}

/* ========================== Investimentos =========================== */

double calcularRendimentoInvestimento(Investimento investimento)
{
    return investimento.valorAtual - investimento.valorInicial;
}

/* A evolução e o saque usam a mesma numeração, iniciada em 1 na tela. */
void listarInvestimentosParaEscolha(const Usuario *usuario)
{
    int indiceInvestimento;
    for (indiceInvestimento = 0; indiceInvestimento < usuario->qtdInvestimentos; indiceInvestimento++) {
        printf("%d - %s | Tipo: %s | Valor Atual: R$ %.2f | Status: %s\n",
               indiceInvestimento + 1,
               usuario->investimentos[indiceInvestimento].nome,
               usuario->investimentos[indiceInvestimento].tipo,
               usuario->investimentos[indiceInvestimento].valorAtual,
               usuario->investimentos[indiceInvestimento].status);
    }
}

void cadastrarInvestimento(Usuario *usuario)
{
    int indiceInvestimento, indiceNovoInvestimento;
    double valorLido;

    if (usuario->qtdInvestimentos < MAX_INVESTIMENTOS) {
        int invalido;
        indiceNovoInvestimento = usuario->qtdInvestimentos;

        do {
            invalido = 0;
            if (!lerDescricaoObrigatoria("\nNome do investimento: ",
                                         usuario->investimentos[indiceNovoInvestimento].nome, TAM_TEXTO)) {
                return;
            }

            for (indiceInvestimento = 0; indiceInvestimento < usuario->qtdInvestimentos; indiceInvestimento++) {
                if (strcmp(usuario->investimentos[indiceInvestimento].nome,
                           usuario->investimentos[indiceNovoInvestimento].nome) == 0) {
                    printf("Erro: Investimento ja cadastrado!\n");
                    invalido = 1;
                    break;
                }
            }
        } while (invalido == 1);

        if (!lerDescricaoObrigatoria("Tipo do investimento (ex: CDB, Tesouro, Acoes): ",
                                     usuario->investimentos[indiceNovoInvestimento].tipo, 30)) {
            return;
        }

        valorLido = lerValorPositivo("Valor inicial: R$ ");
        if (valorLido <= 0.0) return;
        usuario->investimentos[indiceNovoInvestimento].valorInicial = valorLido;

        if (!lerDouble("Valor atual: R$ ", &usuario->investimentos[indiceNovoInvestimento].valorAtual, 0, 1))
            return;

        usuario->investimentos[indiceNovoInvestimento].rendimento = 0;
        strcpy(usuario->investimentos[indiceNovoInvestimento].status, "Ativo");

        usuario->qtdInvestimentos++;

        printf("\nInvestimento cadastrado!\n");

    } else {
        printf("\nLimite de investimentos atingido!\n");
    }
}

void calcularRendimentos(Usuario *usuario)
{
    int indiceInvestimento;
    if (usuario->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== RENDIMENTOS (%s) =====\n", usuario->nome);

        for (indiceInvestimento = 0; indiceInvestimento < usuario->qtdInvestimentos; indiceInvestimento++) {
            usuario->investimentos[indiceInvestimento].rendimento =
                calcularRendimentoInvestimento(usuario->investimentos[indiceInvestimento]);

            printf("\nInvestimento: %s\n", usuario->investimentos[indiceInvestimento].nome);
            printf("Valor inicial: R$ %.2f\n", usuario->investimentos[indiceInvestimento].valorInicial);
            printf("Valor atual: R$ %.2f\n", usuario->investimentos[indiceInvestimento].valorAtual);
            printf("Rendimento: R$ %.2f\n", usuario->investimentos[indiceInvestimento].rendimento);
        }
    }
}

void exibirInvestimentos(Usuario *usuario)
{
    int indiceInvestimento;
    if (usuario->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== EXIBIR INVESTIMENTOS (%s) =====\n", usuario->nome);
        for (indiceInvestimento = 0; indiceInvestimento < usuario->qtdInvestimentos; indiceInvestimento++) {
            usuario->investimentos[indiceInvestimento].rendimento =
                calcularRendimentoInvestimento(usuario->investimentos[indiceInvestimento]);

            printf("\nInvestimento %d\n", indiceInvestimento + 1);
            printf("Nome: %s\n", usuario->investimentos[indiceInvestimento].nome);
            printf("Tipo: %s\n", usuario->investimentos[indiceInvestimento].tipo);
            printf("Status: %s\n", usuario->investimentos[indiceInvestimento].status);
            printf("Valor Inicial: R$ %.2f\n", usuario->investimentos[indiceInvestimento].valorInicial);
            printf("Valor Atual: R$ %.2f\n", usuario->investimentos[indiceInvestimento].valorAtual);
            printf("Rendimento: R$ %.2f\n", usuario->investimentos[indiceInvestimento].rendimento);
        }
    }
}

void lerDataAtualizacao(Data *periodo)
{
    do {
        do {
            periodo->dia = lerInt("Dia da atualizacao (1 a 31): ");
            if (periodo->dia < 1 || periodo->dia > 31)
                printf("Erro: Dia invalido!\n");
        } while (periodo->dia < 1 || periodo->dia > 31);

        do {
            periodo->mes = lerInt("Mes da atualizacao (1 a 12): ");
            if (periodo->mes < 1 || periodo->mes > 12)
                printf("Erro: Mes invalido!\n");
        } while (periodo->mes < 1 || periodo->mes > 12);

        do {
            periodo->ano = lerInt("Ano da atualizacao (ex: 2026): ");
            if (periodo->ano < 1900 || periodo->ano > 9999)
                printf("Erro: Ano invalido! Informe entre 1900 e 9999.\n");
        } while (periodo->ano < 1900 || periodo->ano > 9999);

        if (!dataValida(*periodo))
            printf("Erro: Essa data nao existe no calendario. Informe novamente.\n");
    } while (!dataValida(*periodo));
}

/* Aplica a taxa ao valor atual e guarda os valores anterior e atualizado
   no histórico da data informada. */
void evolucaoInvestimento(Usuario *usuario)
{
    int indiceHistorico;
    double somaEvolucao;

    if (usuario->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else if (usuario->qtdHistoricos >= MAX_HISTORICOS) {
        printf("\nLimite de registros de historico atingido!\n");
    } else {
        int indiceInvestimento;
        int indiceNovoHistorico;
        double taxaVariacao;

        printf("\n===== ACAO DO INVESTIMENTO NO TEMPO =====\n");
        listarInvestimentosParaEscolha(usuario);

        printf("\nEscolha o investimento (1 a %d): ", usuario->qtdInvestimentos);
        indiceInvestimento = lerInt("") - 1;

        if (indiceInvestimento >= 0 && indiceInvestimento < usuario->qtdInvestimentos) {
            indiceNovoHistorico = usuario->qtdHistoricos;

            lerDataAtualizacao(&usuario->historicos[indiceNovoHistorico].periodo);

            do {
                if (!lerDouble("Taxa de variacao no periodo (em %%): ", &taxaVariacao, 1, 1))
                    return;
                if (taxaVariacao <= -100.0)
                    printf("Erro: A taxa deve ser maior que -100%%.\n");
            } while (taxaVariacao <= -100.0);

            strcpy(usuario->historicos[indiceNovoHistorico].nomeInvestimento,
                   usuario->investimentos[indiceInvestimento].nome);
            usuario->historicos[indiceNovoHistorico].valorAnterior =
                usuario->investimentos[indiceInvestimento].valorAtual;
            usuario->historicos[indiceNovoHistorico].evolucao =
                usuario->investimentos[indiceInvestimento].valorAtual * (taxaVariacao / 100.0);
            usuario->historicos[indiceNovoHistorico].valorAtualizado =
                usuario->historicos[indiceNovoHistorico].valorAnterior +
                usuario->historicos[indiceNovoHistorico].evolucao;

            usuario->investimentos[indiceInvestimento].valorAtual =
                usuario->historicos[indiceNovoHistorico].valorAtualizado;
            usuario->investimentos[indiceInvestimento].rendimento =
                usuario->investimentos[indiceInvestimento].valorAtual -
                usuario->investimentos[indiceInvestimento].valorInicial;

            usuario->qtdHistoricos++;

            printf("\n--- HISTORICO DE EVOLUCAO DOS INVESTIMENTOS ---\n");
            somaEvolucao = 0;
            for (indiceHistorico = 0; indiceHistorico < usuario->qtdHistoricos; indiceHistorico++) {
                printf("Data: %02d/%02d/%04d | Investimento: %s | Antes: R$ %.2f | Depois: R$ %.2f | Evolucao: R$ %.2f\n",
                       usuario->historicos[indiceHistorico].periodo.dia,
                       usuario->historicos[indiceHistorico].periodo.mes,
                       usuario->historicos[indiceHistorico].periodo.ano,
                       usuario->historicos[indiceHistorico].nomeInvestimento,
                       usuario->historicos[indiceHistorico].valorAnterior,
                       usuario->historicos[indiceHistorico].valorAtualizado,
                       usuario->historicos[indiceHistorico].evolucao);
                somaEvolucao = somaEvolucao + usuario->historicos[indiceHistorico].evolucao;
            }
            printf("Evolucao total acumulada: R$ %.2f\n", somaEvolucao);

        } else {
            printf("\nInvestimento invalido!\n");
        }
    }
}

/* Um resgate gera uma entrada. A tolerância de meio centavo permite
   sacar o valor exibido, arredondado para duas casas. */
void sacarInvestimento(Usuario *usuario)
{
    if (usuario->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        int indiceInvestimento;
        int indiceRegistroSaque;
        double valorSaque;

        printf("\n===== REMOVER / SACAR INVESTIMENTO =====\n");
        listarInvestimentosParaEscolha(usuario);

        printf("\nEscolha o investimento para sacar (1 a %d): ", usuario->qtdInvestimentos);
        indiceInvestimento = lerInt("") - 1;

        if (indiceInvestimento >= 0 && indiceInvestimento < usuario->qtdInvestimentos) {
            if (strcmp(usuario->investimentos[indiceInvestimento].status, "Resgatado") == 0 ||
                usuario->investimentos[indiceInvestimento].valorAtual <= 0) {
                printf("\nErro: Este investimento ja foi totalmente resgatado/removido!\n");
            } else if (usuario->qtdRegistros >= MAX_REGISTROS) {
                printf("\nErro: Limite de movimentacoes atingido. Nao e possivel registrar o saque!\n");
            } else {
                printf("Maximo disponivel para saque: R$ %.2f\n",
                       usuario->investimentos[indiceInvestimento].valorAtual);
                valorSaque = lerValorPositivo("Informe o valor que deseja sacar: R$ ");
                if (valorSaque <= 0.0)
                    return;

                if (valorSaque > usuario->investimentos[indiceInvestimento].valorAtual + 0.005) {
                    printf("\nErro: Saldo insuficiente no investimento para esse saque!\n");
                } else {
                    usuario->investimentos[indiceInvestimento].valorAtual =
                        usuario->investimentos[indiceInvestimento].valorAtual - valorSaque;

                    if (usuario->investimentos[indiceInvestimento].valorAtual < 0.005) {
                        usuario->investimentos[indiceInvestimento].valorAtual = 0.0;
                        strcpy(usuario->investimentos[indiceInvestimento].status, "Resgatado");
                    } else {
                        strcpy(usuario->investimentos[indiceInvestimento].status, "Saque Parcial");
                    }

                    if (usuario->qtdRegistros < MAX_REGISTROS) {
                        indiceRegistroSaque = usuario->qtdRegistros;
                        strcpy(usuario->registros[indiceRegistroSaque].descricao, "Saque Investimento: ");
                        strncat(usuario->registros[indiceRegistroSaque].descricao,
                                usuario->investimentos[indiceInvestimento].nome,
                                sizeof usuario->registros[indiceRegistroSaque].descricao -
                                strlen(usuario->registros[indiceRegistroSaque].descricao) - 1);
                        strcpy(usuario->registros[indiceRegistroSaque].tipo, "entrada");
                        strcpy(usuario->registros[indiceRegistroSaque].status, "Pago");
                        usuario->registros[indiceRegistroSaque].valor = valorSaque;
                        usuario->qtdRegistros++;
                    }

                    printf("\nSaque de R$ %.2f realizado com sucesso!\n", valorSaque);
                    printf("Investimento: %s | Novo Valor Atual: R$ %.2f | Novo Status: %s\n",
                           usuario->investimentos[indiceInvestimento].nome,
                           usuario->investimentos[indiceInvestimento].valorAtual,
                           usuario->investimentos[indiceInvestimento].status);
                }
            }
        } else {
            printf("\nOpcao de investimento invalida!\n");
        }
    }
}

/* ======================== Relatório bancário ======================== */

/* Preenche os totais por referência. As saídas pendentes já entram na
   soma, pois a despesa gera uma movimentação no cadastro. */
void calcularTotais(const Usuario *usuario, double *totalEntradas, double *totalSaidas)
{
    int indiceRegistro;
    *totalEntradas = 0.0;
    *totalSaidas = 0.0;
    for (indiceRegistro = 0; indiceRegistro < usuario->qtdRegistros; indiceRegistro++) {
        if (strcmp(usuario->registros[indiceRegistro].tipo, "entrada") == 0)
            *totalEntradas += usuario->registros[indiceRegistro].valor;
        else if (strcmp(usuario->registros[indiceRegistro].tipo, "saida") == 0)
            *totalSaidas += usuario->registros[indiceRegistro].valor;
    }
}

double calcularSaldo(double dinheiroInicial, double totalEntradas, double totalSaidas)
{
    return dinheiroInicial + totalEntradas - totalSaidas;
}

void resumoBancario(const Usuario *usuario)
{
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    calcularTotais(usuario, &totalEntradas, &totalSaidas);
    saldo = calcularSaldo(usuario->conta.dinheiroInicial, totalEntradas, totalSaidas);

    printf("\n===== RESUMO BANCARIO (%s) =====\n", usuario->nome);
    printf("Dinheiro inicial da conta: R$ %.2f\n", usuario->conta.dinheiroInicial);
    printf("Total de entradas: R$ %.2f\n", totalEntradas);
    printf("Total de saidas: R$ %.2f\n", totalSaidas);
    printf("Saldo atual: R$ %.2f\n", saldo);
}

void gerarRelatorioTexto(Usuario *usuario)
{
    int i;
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    printf("\n===== RELATORIO BANCARIO DO USUARIO: %s =====\n", usuario->nome);
    printf("Conta %s: %d | Agencia: %d | Dinheiro Inicial: R$ %.2f\n\n",
           usuario->conta.tipo,
           usuario->conta.numeroConta,
           usuario->conta.agencia,
           usuario->conta.dinheiroInicial);

    printf("--- MOVIMENTACOES ---\n");
    for (i = 0; i < usuario->qtdRegistros; i++) {
        printf("Descricao: %s | Tipo: %s | Status: %s | Valor: R$ %.2f\n",
               usuario->registros[i].descricao,
               usuario->registros[i].tipo,
               usuario->registros[i].status,
               usuario->registros[i].valor);
    }

    printf("\n--- INVESTIMENTOS ---\n");
    for (i = 0; i < usuario->qtdInvestimentos; i++) {
        usuario->investimentos[i].rendimento =
            calcularRendimentoInvestimento(usuario->investimentos[i]);

        printf("Nome: %s | Tipo: %s | Status: %s | Inicial: R$ %.2f | Atual: R$ %.2f | Rendimento: R$ %.2f\n",
               usuario->investimentos[i].nome,
               usuario->investimentos[i].tipo,
               usuario->investimentos[i].status,
               usuario->investimentos[i].valorInicial,
               usuario->investimentos[i].valorAtual,
               usuario->investimentos[i].rendimento);
    }

    calcularTotais(usuario, &totalEntradas, &totalSaidas);
    saldo = calcularSaldo(usuario->conta.dinheiroInicial, totalEntradas, totalSaidas);

    printf("\n--- RESUMO ---\n");
    printf("Dinheiro Inicial: R$ %.2f | Entradas: R$ %.2f | Saidas: R$ %.2f | Saldo Final: R$ %.2f\n",
           usuario->conta.dinheiroInicial, totalEntradas, totalSaidas, saldo);
}

void relatorioGeralEncerramento(void)
{
    int indiceUsuario, indiceInvestimento;
    int gerarAntesDeSair;
    double totalEntradas;
    double totalSaidas;
    double saldo;

    if (totalUsuariosCadastrados <= 0)
        return;

    gerarAntesDeSair = perguntarSimNao("\nDeseja gerar um relatorio geral antes de fechar?");

    if (gerarAntesDeSair == 1) {
        printf("\n========== RELATORIO GERAL DE ENCERRAMENTO ==========\n");

        for (indiceUsuario = 0; indiceUsuario < totalUsuariosCadastrados; indiceUsuario++) {
            calcularTotais(&usuariosCadastrados[indiceUsuario], &totalEntradas, &totalSaidas);
            saldo = calcularSaldo(usuariosCadastrados[indiceUsuario].conta.dinheiroInicial, totalEntradas, totalSaidas);

            printf("\nUSUARIO %d: %s | Conta %s: %d (Ag: %d)\n",
                   indiceUsuario + 1,
                   usuariosCadastrados[indiceUsuario].nome,
                   usuariosCadastrados[indiceUsuario].conta.tipo,
                   usuariosCadastrados[indiceUsuario].conta.numeroConta,
                   usuariosCadastrados[indiceUsuario].conta.agencia);
            printf("Dinheiro Inicial: R$ %.2f | Entradas: R$ %.2f | Saidas: R$ %.2f | Saldo Final: R$ %.2f\n",
                   usuariosCadastrados[indiceUsuario].conta.dinheiroInicial,
                   totalEntradas, totalSaidas, saldo);

            for (indiceInvestimento = 0; indiceInvestimento < usuariosCadastrados[indiceUsuario].qtdInvestimentos; indiceInvestimento++) {
                usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].rendimento =
                    calcularRendimentoInvestimento(usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento]);

                printf("   [Investimento] %s (%s) | Status: %s | Atual: R$ %.2f | Rendimento: R$ %.2f\n",
                       usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].nome,
                       usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].tipo,
                       usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].status,
                       usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].valorAtual,
                       usuariosCadastrados[indiceUsuario].investimentos[indiceInvestimento].rendimento);
            }
        }

        printf("\n");
    }
}

/* =================== Persistência em arquivo .txt =================== */

/* Lê o próximo campo CHAVE=valor e ignora linhas em branco ou iniciadas
   por '#'. Retorna 1 se a chave corresponder, 0 se a linha for inválida
   ou tiver outra chave, e -1 se fgets não ler outra linha. */
int lerCampoArquivo(FILE *arquivo, const char chave[], char valor[], int capacidade)
{
    char linha[TAM_LINHA_ARQUIVO];
    char *separadorChaveValor;
    size_t tamanhoChave;
    size_t indiceCaractere;
    int linhaEmBranco;

    tamanhoChave = strlen(chave);

    for (;;) {
        if (fgets(linha, sizeof linha, arquivo) == NULL)
            return -1;

        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '#')
            continue;

        linhaEmBranco = 1;
        for (indiceCaractere = 0; linha[indiceCaractere] != '\0'; indiceCaractere++) {
            if (linha[indiceCaractere] != ' ' && linha[indiceCaractere] != '\t') {
                linhaEmBranco = 0;
                break;
            }
        }
        if (linhaEmBranco)
            continue;

        separadorChaveValor = strchr(linha, '=');
        if (separadorChaveValor == NULL)
            return 0;

        if ((size_t)(separadorChaveValor - linha) != tamanhoChave ||
            strncmp(linha, chave, tamanhoChave) != 0)
            return 0;

        if (capacidade > 0) {
            strncpy(valor, separadorChaveValor + 1, (size_t)(capacidade - 1));
            valor[capacidade - 1] = '\0';
        }
        return 1;
    }
}

int lerInteiroArquivo(FILE *arquivo, const char chave[], int *destino)
{
    char valor[64];
    char caractereExtra;

    if (lerCampoArquivo(arquivo, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %d %c", destino, &caractereExtra) != 1)
        return 0;
    return 1;
}

int lerDoubleArquivo(FILE *arquivo, const char chave[], double *destino)
{
    char valor[64];
    char caractereExtra;

    if (lerCampoArquivo(arquivo, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %lf %c", destino, &caractereExtra) != 1)
        return 0;
    return 1;
}

int lerDataArquivo(FILE *arquivo, const char chave[], Data *destino)
{
    char valor[32];
    char caractereExtra;

    if (lerCampoArquivo(arquivo, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %d/%d/%d %c",
               &destino->dia, &destino->mes, &destino->ano, &caractereExtra) != 3)
        return 0;
    return 1;
}

void escreverDataArquivo(FILE *arquivo, const char chave[], Data data)
{
    fprintf(arquivo, "%s=%02d/%02d/%04d\n", chave, data.dia, data.mes, data.ano);
}

void salvarUsuarioArquivo(FILE *arquivo, const Usuario *usuario, int numero)
{
    int indiceItem;
    const RegistroRelatorio *registro;
    const Investimento *investimento;
    const HistoricoInvestimento *historico;
    const Despesa *despesa;

    fprintf(arquivo, "\nUSUARIO=%d\n", numero);
    fprintf(arquivo, "NOME=%s\n", usuario->nome);
    fprintf(arquivo, "SENHA=%s\n", usuario->senha);
    fprintf(arquivo, "CONTA_TIPO=%s\n", usuario->conta.tipo);
    fprintf(arquivo, "CONTA_NUMERO=%d\n", usuario->conta.numeroConta);
    fprintf(arquivo, "CONTA_AGENCIA=%d\n", usuario->conta.agencia);
    fprintf(arquivo, "CONTA_DINHEIRO_INICIAL=%.2f\n", usuario->conta.dinheiroInicial);

    fprintf(arquivo, "QTD_REGISTROS=%d\n", usuario->qtdRegistros);
    for (indiceItem = 0; indiceItem < usuario->qtdRegistros; indiceItem++) {
        registro = &usuario->registros[indiceItem];
        fprintf(arquivo, "REGISTRO=%d\n", indiceItem + 1);
        fprintf(arquivo, "REG_DESCRICAO=%s\n", registro->descricao);
        fprintf(arquivo, "REG_TIPO=%s\n", registro->tipo);
        fprintf(arquivo, "REG_STATUS=%s\n", registro->status);
        fprintf(arquivo, "REG_VALOR=%.2f\n", registro->valor);
    }

    fprintf(arquivo, "QTD_INVESTIMENTOS=%d\n", usuario->qtdInvestimentos);
    for (indiceItem = 0; indiceItem < usuario->qtdInvestimentos; indiceItem++) {
        investimento = &usuario->investimentos[indiceItem];
        fprintf(arquivo, "INVESTIMENTO=%d\n", indiceItem + 1);
        fprintf(arquivo, "INV_NOME=%s\n", investimento->nome);
        fprintf(arquivo, "INV_TIPO=%s\n", investimento->tipo);
        fprintf(arquivo, "INV_STATUS=%s\n", investimento->status);
        fprintf(arquivo, "INV_VALOR_INICIAL=%.2f\n", investimento->valorInicial);
        fprintf(arquivo, "INV_VALOR_ATUAL=%.2f\n", investimento->valorAtual);
        fprintf(arquivo, "INV_RENDIMENTO=%.2f\n", investimento->rendimento);
    }

    fprintf(arquivo, "QTD_HISTORICOS=%d\n", usuario->qtdHistoricos);
    for (indiceItem = 0; indiceItem < usuario->qtdHistoricos; indiceItem++) {
        historico = &usuario->historicos[indiceItem];
        fprintf(arquivo, "HISTORICO=%d\n", indiceItem + 1);
        fprintf(arquivo, "HIS_NOME_INVESTIMENTO=%s\n", historico->nomeInvestimento);
        escreverDataArquivo(arquivo, "HIS_PERIODO", historico->periodo);
        fprintf(arquivo, "HIS_VALOR_ANTERIOR=%.2f\n", historico->valorAnterior);
        fprintf(arquivo, "HIS_VALOR_ATUALIZADO=%.2f\n", historico->valorAtualizado);
        fprintf(arquivo, "HIS_EVOLUCAO=%.2f\n", historico->evolucao);
    }

    fprintf(arquivo, "QTD_DESPESAS=%d\n", usuario->qtdDespesas);
    for (indiceItem = 0; indiceItem < usuario->qtdDespesas; indiceItem++) {
        despesa = &usuario->despesas[indiceItem];
        fprintf(arquivo, "DESPESA=%d\n", indiceItem + 1);
        fprintf(arquivo, "DES_ID=%d\n", despesa->id);
        fprintf(arquivo, "DES_DESCRICAO=%s\n", despesa->descricao);
        fprintf(arquivo, "DES_VALOR=%.2f\n", despesa->valor);
        escreverDataArquivo(arquivo, "DES_PRAZO_PAGAMENTO", despesa->prazoPagamento);
        fprintf(arquivo, "DES_STATUS=%s\n", despesa->paga ? "PAGA" : "PENDENTE");
        escreverDataArquivo(arquivo, "DES_DATA_PAGAMENTO", despesa->dataPagamento);
        fprintf(arquivo, "DES_INDICE_REGISTRO=%d\n", despesa->indiceRegistroRelatorio);
        fprintf(arquivo, "DES_FIXA=%d\n", despesa->fixa ? 1 : 0);
        fprintf(arquivo, "DES_INTERVALO_DIAS=%d\n", despesa->intervaloDias);
        fprintf(arquivo, "DES_INTERVALO_MESES=%d\n", despesa->intervaloMeses);
        escreverDataArquivo(arquivo, "DES_PROXIMO_VENCIMENTO", despesa->proximoVencimento);
    }

    fprintf(arquivo, "FIM_USUARIO=%d\n", numero);
}

int salvarUsuariosArquivo(const char nomeArquivo[], const Usuario listaUsuarios[], int quantidadeUsuarios)
{
    FILE *arquivo;
    int indiceUsuario;
    int gravacaoBemSucedida;

    arquivo = fopen(nomeArquivo, "w");
    if (arquivo == NULL)
        return 0;

    fprintf(arquivo, "# SISTEMA DE GESTAO FINANCEIRA - ARQUIVO DE DADOS\n");
    fprintf(arquivo, "# Gerado automaticamente pelo programa. Nao edite manualmente.\n");
    fprintf(arquivo, "# Datas: DD/MM/AAAA (00/00/0000 = sem data). Valores com ponto decimal.\n");
    fprintf(arquivo, "VERSAO=%d\n", VERSAO_ARQUIVO);
    fprintf(arquivo, "QTD_USUARIOS=%d\n", quantidadeUsuarios);

    for (indiceUsuario = 0; indiceUsuario < quantidadeUsuarios; indiceUsuario++)
        salvarUsuarioArquivo(arquivo, &listaUsuarios[indiceUsuario], indiceUsuario + 1);

    fprintf(arquivo, "\nFIM_ARQUIVO=1\n");

    gravacaoBemSucedida = !ferror(arquivo);
    if (fclose(arquivo) != 0)
        gravacaoBemSucedida = 0;
    return gravacaoBemSucedida;
}

int carregarUsuarioArquivo(FILE *arquivo, Usuario *usuario)
{
    char textoCampo[64];
    int indiceItem;
    int quantidadeItens;
    RegistroRelatorio *registro;
    Investimento *investimento;
    HistoricoInvestimento *historico;
    Despesa *despesa;

    usuario->qtdRegistros = 0;
    usuario->qtdInvestimentos = 0;
    usuario->qtdHistoricos = 0;
    usuario->qtdDespesas = 0;

    if (!lerInteiroArquivo(arquivo, "USUARIO", &indiceItem))
        return 0;
    if (lerCampoArquivo(arquivo, "NOME", usuario->nome, sizeof usuario->nome) != 1 || usuario->nome[0] == '\0')
        return 0;
    if (lerCampoArquivo(arquivo, "SENHA", usuario->senha, sizeof usuario->senha) != 1 || usuario->senha[0] == '\0')
        return 0;
    if (lerCampoArquivo(arquivo, "CONTA_TIPO", usuario->conta.tipo, sizeof usuario->conta.tipo) != 1)
        return 0;
    if (!lerInteiroArquivo(arquivo, "CONTA_NUMERO", &usuario->conta.numeroConta) || usuario->conta.numeroConta <= 0)
        return 0;
    if (!lerInteiroArquivo(arquivo, "CONTA_AGENCIA", &usuario->conta.agencia) || usuario->conta.agencia <= 0)
        return 0;
    if (!lerDoubleArquivo(arquivo, "CONTA_DINHEIRO_INICIAL", &usuario->conta.dinheiroInicial))
        return 0;

    if (!lerInteiroArquivo(arquivo, "QTD_REGISTROS", &quantidadeItens) ||
        quantidadeItens < 0 || quantidadeItens > MAX_REGISTROS)
        return 0;
    for (indiceItem = 0; indiceItem < quantidadeItens; indiceItem++) {
        registro = &usuario->registros[indiceItem];
        if (lerCampoArquivo(arquivo, "REGISTRO", textoCampo, sizeof textoCampo) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "REG_DESCRICAO", registro->descricao, sizeof registro->descricao) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "REG_TIPO", registro->tipo, sizeof registro->tipo) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "REG_STATUS", registro->status, sizeof registro->status) != 1)
            return 0;
        if (!lerDoubleArquivo(arquivo, "REG_VALOR", &registro->valor) || registro->valor < 0.0)
            return 0;
    }
    usuario->qtdRegistros = quantidadeItens;

    if (!lerInteiroArquivo(arquivo, "QTD_INVESTIMENTOS", &quantidadeItens) ||
        quantidadeItens < 0 || quantidadeItens > MAX_INVESTIMENTOS)
        return 0;
    for (indiceItem = 0; indiceItem < quantidadeItens; indiceItem++) {
        investimento = &usuario->investimentos[indiceItem];
        if (lerCampoArquivo(arquivo, "INVESTIMENTO", textoCampo, sizeof textoCampo) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "INV_NOME", investimento->nome, sizeof investimento->nome) != 1 || investimento->nome[0] == '\0')
            return 0;
        if (lerCampoArquivo(arquivo, "INV_TIPO", investimento->tipo, sizeof investimento->tipo) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "INV_STATUS", investimento->status, sizeof investimento->status) != 1)
            return 0;
        if (!lerDoubleArquivo(arquivo, "INV_VALOR_INICIAL", &investimento->valorInicial) || investimento->valorInicial <= 0.0)
            return 0;
        if (!lerDoubleArquivo(arquivo, "INV_VALOR_ATUAL", &investimento->valorAtual) || investimento->valorAtual < 0.0)
            return 0;
        if (!lerDoubleArquivo(arquivo, "INV_RENDIMENTO", &investimento->rendimento))
            return 0;
    }
    usuario->qtdInvestimentos = quantidadeItens;

    if (!lerInteiroArquivo(arquivo, "QTD_HISTORICOS", &quantidadeItens) ||
        quantidadeItens < 0 || quantidadeItens > MAX_HISTORICOS)
        return 0;
    for (indiceItem = 0; indiceItem < quantidadeItens; indiceItem++) {
        historico = &usuario->historicos[indiceItem];
        if (lerCampoArquivo(arquivo, "HISTORICO", textoCampo, sizeof textoCampo) != 1)
            return 0;
        if (lerCampoArquivo(arquivo, "HIS_NOME_INVESTIMENTO", historico->nomeInvestimento, sizeof historico->nomeInvestimento) != 1)
            return 0;
        if (!lerDataArquivo(arquivo, "HIS_PERIODO", &historico->periodo))
            return 0;
        if (!dataValida(historico->periodo) || historico->periodo.ano > 9999)
            return 0;
        if (!lerDoubleArquivo(arquivo, "HIS_VALOR_ANTERIOR", &historico->valorAnterior))
            return 0;
        if (!lerDoubleArquivo(arquivo, "HIS_VALOR_ATUALIZADO", &historico->valorAtualizado))
            return 0;
        if (!lerDoubleArquivo(arquivo, "HIS_EVOLUCAO", &historico->evolucao))
            return 0;
    }
    usuario->qtdHistoricos = quantidadeItens;

    if (!lerInteiroArquivo(arquivo, "QTD_DESPESAS", &quantidadeItens) ||
        quantidadeItens < 0 || quantidadeItens > MAX_DESPESAS)
        return 0;
    for (indiceItem = 0; indiceItem < quantidadeItens; indiceItem++) {
        despesa = &usuario->despesas[indiceItem];
        if (lerCampoArquivo(arquivo, "DESPESA", textoCampo, sizeof textoCampo) != 1)
            return 0;
        if (!lerInteiroArquivo(arquivo, "DES_ID", &despesa->id) || despesa->id <= 0)
            return 0;
        if (lerCampoArquivo(arquivo, "DES_DESCRICAO", despesa->descricao, sizeof despesa->descricao) != 1)
            return 0;
        if (!lerDoubleArquivo(arquivo, "DES_VALOR", &despesa->valor) || despesa->valor <= 0.0)
            return 0;
        if (!lerDataArquivo(arquivo, "DES_PRAZO_PAGAMENTO", &despesa->prazoPagamento))
            return 0;
        if (!dataValida(despesa->prazoPagamento) || despesa->prazoPagamento.ano > 9999)
            return 0;
        if (lerCampoArquivo(arquivo, "DES_STATUS", textoCampo, sizeof textoCampo) != 1)
            return 0;
        if (strcmp(textoCampo, "PAGA") == 0)
            despesa->paga = 1;
        else if (strcmp(textoCampo, "PENDENTE") == 0)
            despesa->paga = 0;
        else
            return 0;
        if (!lerDataArquivo(arquivo, "DES_DATA_PAGAMENTO", &despesa->dataPagamento))
            return 0;
        if (despesa->paga == 1 && (!dataValida(despesa->dataPagamento) || despesa->dataPagamento.ano > 9999))
            return 0;
        if (!lerInteiroArquivo(arquivo, "DES_INDICE_REGISTRO", &despesa->indiceRegistroRelatorio))
            return 0;
        if (despesa->indiceRegistroRelatorio < -1 || despesa->indiceRegistroRelatorio >= usuario->qtdRegistros)
            despesa->indiceRegistroRelatorio = -1;
        if (!lerInteiroArquivo(arquivo, "DES_FIXA", &despesa->fixa) || (despesa->fixa != 0 && despesa->fixa != 1))
            return 0;
        if (!lerInteiroArquivo(arquivo, "DES_INTERVALO_DIAS", &despesa->intervaloDias) || despesa->intervaloDias < 0)
            return 0;
        if (!lerInteiroArquivo(arquivo, "DES_INTERVALO_MESES", &despesa->intervaloMeses) || despesa->intervaloMeses < 0)
            return 0;
        if (!lerDataArquivo(arquivo, "DES_PROXIMO_VENCIMENTO", &despesa->proximoVencimento))
            return 0;
        if (!dataValida(despesa->proximoVencimento) || despesa->proximoVencimento.ano > 9999)
            return 0;
    }
    usuario->qtdDespesas = quantidadeItens;

    if (!lerInteiroArquivo(arquivo, "FIM_USUARIO", &indiceItem))
        return 0;
    return 1;
}

/* Atualiza quantidadeCarregada somente após ler um bloco inteiro.
   Uma falha posterior permite recuperar os usuários já carregados. */
int carregarUsuariosArquivo(const char nomeArquivo[], Usuario listaUsuarios[], int *quantidadeCarregada)
{
    FILE *arquivo;
    char valor[64];
    char caractereExtra;
    int resultadoLeitura;
    int versaoLida;
    int totalUsuariosNoArquivo;
    int indiceUsuario;
    int marcadorFim;

    *quantidadeCarregada = 0;
    arquivo = fopen(nomeArquivo, "r");
    if (arquivo == NULL)
        return CARREGAR_SEM_ARQUIVO;

    resultadoLeitura = lerCampoArquivo(arquivo, "VERSAO", valor, sizeof valor);
    if (resultadoLeitura == -1) {
        fclose(arquivo);
        return CARREGAR_VAZIO;
    }
    if (resultadoLeitura != 1 || sscanf(valor, " %d %c", &versaoLida, &caractereExtra) != 1 ||
        versaoLida != VERSAO_ARQUIVO) {
        fclose(arquivo);
        return CARREGAR_ERRO;
    }

    if (!lerInteiroArquivo(arquivo, "QTD_USUARIOS", &totalUsuariosNoArquivo) ||
        totalUsuariosNoArquivo < 0 || totalUsuariosNoArquivo > MAX_USUARIOS) {
        fclose(arquivo);
        return CARREGAR_ERRO;
    }

    for (indiceUsuario = 0; indiceUsuario < totalUsuariosNoArquivo; indiceUsuario++) {
        if (!carregarUsuarioArquivo(arquivo, &listaUsuarios[indiceUsuario])) {
            fclose(arquivo);
            return CARREGAR_ERRO;
        }
        *quantidadeCarregada = indiceUsuario + 1;
    }

    if (!lerInteiroArquivo(arquivo, "FIM_ARQUIVO", &marcadorFim) || marcadorFim != 1) {
        fclose(arquivo);
        return CARREGAR_ERRO;
    }

    fclose(arquivo);
    if (totalUsuariosNoArquivo == 0)
        return CARREGAR_VAZIO;
    return CARREGAR_OK;
}

void carregarDadosAoIniciar(void)
{
    int resultadoCarregamento;
    int arquivoRenomeado;

    resultadoCarregamento = carregarUsuariosArquivo(ARQUIVO_DADOS, usuariosCadastrados,
                                                    &totalUsuariosCadastrados);

    if (resultadoCarregamento == CARREGAR_OK) {
        limparTela();
        cabecalho("BEM-VINDO DE VOLTA!", "", NULL);
        printf("  Seus dados foram carregados com sucesso.\n");
        printf("  Pessoas cadastradas: %d\n", totalUsuariosCadastrados);
        pausa();
    } else if (resultadoCarregamento == CARREGAR_ERRO) {
        remove(ARQUIVO_DANIFICADO);
        arquivoRenomeado = (rename(ARQUIVO_DADOS, ARQUIVO_DANIFICADO) == 0);
        limparTela();
        cabecalho("ATENCAO", "", NULL);
        printf("  O arquivo de dados (%s) parece danificado.\n", ARQUIVO_DADOS);
        if (totalUsuariosCadastrados > 0)
            printf("  Conseguimos recuperar %d pessoa(s) salva(s) antes do erro.\n",
                   totalUsuariosCadastrados);
        else
            printf("  Nao foi possivel recuperar os cadastros salvos.\n");
        if (arquivoRenomeado)
            printf("  Uma copia foi guardada com o nome: %s\n", ARQUIVO_DANIFICADO);
        pausa();
    }
    /* Arquivo ausente ou vazio leva à tela de primeiro cadastro. */
}

int salvarDadosComAviso(void)
{
    printf("\n");
    if (salvarUsuariosArquivo(ARQUIVO_DADOS, usuariosCadastrados, totalUsuariosCadastrados)) {
        printf("  Pronto! Seus dados foram guardados com seguranca.\n");
        printf("  Arquivo: %s\n", ARQUIVO_DADOS);
        return 1;
    }
    printf("  ERRO: nao foi possivel salvar os dados no arquivo %s.\n", ARQUIVO_DADOS);
    printf("  Verifique se a pasta permite gravar arquivos.\n");
    return 0;
}

void perguntarSalvarAoSair(void)
{
    printf("\n==========================================\n");
    printf("  ANTES DE SAIR\n");
    printf("==========================================\n");
    printf("Voce quer guardar as alteracoes feitas hoje?\n");
    printf("(Se escolher NAO, o que foi feito agora sera perdido.)\n\n");

    if (perguntarSimNao("Deseja salvar as alteracoes?")) {
        while (!salvarDadosComAviso()) {
            if (!perguntarSimNao("\nDeseja tentar salvar de novo?")) {
                printf("\nOs dados NAO foram salvos.\n");
                break;
            }
        }
    } else {
        printf("\nTudo bem. Nada foi salvo nesta vez.\n");
        printf("Os dados guardados anteriormente continuam como estavam.\n");
    }
}

/* =================== Navegação e área autenticada =================== */
void menuInvestimentos(int indiceUsuario)
{
    int quantidadeOpcoes = 6;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1;
        strcpy(opcoes[0].nome, "Cadastrar investimento");
        opcoes[1].codigo = 2;
        strcpy(opcoes[1].nome, "Exibir investimentos detalhados");
        opcoes[2].codigo = 3;
        strcpy(opcoes[2].nome, "Calcular rendimentos");
        opcoes[3].codigo = 4;
        strcpy(opcoes[3].nome, "Evolucao do investimento no tempo");
        opcoes[4].codigo = 5;
        strcpy(opcoes[4].nome, "Remover / sacar investimento");
        opcoes[5].codigo = 0;
        strcpy(opcoes[5].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "GERENCIAMENTO DE INVESTIMENTOS", "", NULL, quantidadeOpcoes);
        if (escolha == 1) {
            cadastrarInvestimento(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 2) {
            exibirInvestimentos(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 3) {
            calcularRendimentos(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 4) {
            evolucaoInvestimento(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 5) {
            sacarInvestimento(&usuariosCadastrados[indiceUsuario]);
            pausa();
        }
    } while (escolha != 0);
}

void menuDespesas(int indiceUsuario)
{
    int quantidadeOpcoes = 8;
    int escolha;
    Data hoje;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1;
        strcpy(opcoes[0].nome, "Cadastrar movimentacao");
        opcoes[1].codigo = 2;
        strcpy(opcoes[1].nome, "Exibir movimentacoes");
        opcoes[2].codigo = 3;
        strcpy(opcoes[2].nome, "Cadastrar despesa com vencimento");
        opcoes[3].codigo = 4;
        strcpy(opcoes[3].nome, "Cadastrar despesa fixa (ex: conta de luz)");
        opcoes[4].codigo = 5;
        strcpy(opcoes[4].nome, "Listar despesas com prazo");
        opcoes[5].codigo = 6;
        strcpy(opcoes[5].nome, "Registrar pagamento de despesa");
        opcoes[6].codigo = 7;
        strcpy(opcoes[6].nome, "Avisos de vencimento");
        opcoes[7].codigo = 0;
        strcpy(opcoes[7].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "GERENCIAMENTO DE DESPESAS", "", NULL, quantidadeOpcoes);
        if (escolha == 1) {
            cadastrarMovimentacao(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 2) {
            exibirMovimentacoes(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 3) {
            cadastrarDespesa(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 4) {
            cadastrarDespesaFixa(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 5) {
            exibirDespesas(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 6) {
            pagarDespesa(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 7) {
            if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
                exibirAvisos(&usuariosCadastrados[indiceUsuario], hoje);
            else
                printf("\nNao foi possivel obter a data local atual.\n");
            pausa();
        }
    } while (escolha != 0);
}

void menuRelatorio(int indiceUsuario)
{
    int quantidadeOpcoes = 3;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1;
        strcpy(opcoes[0].nome, "Resumo bancario");
        opcoes[1].codigo = 2;
        strcpy(opcoes[1].nome, "Relatorio completo em texto");
        opcoes[2].codigo = 0;
        strcpy(opcoes[2].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "RELATORIO BANCARIO", "", NULL, quantidadeOpcoes);
        if (escolha == 1) {
            resumoBancario(&usuariosCadastrados[indiceUsuario]);
            pausa();
        } else if (escolha == 2) {
            gerarRelatorioTexto(&usuariosCadastrados[indiceUsuario]);
            pausa();
        }
    } while (escolha != 0);
}

/* Mostra os avisos antes do menu quando o usuário tem despesas cadastradas. */
void areaUsuario(int indiceUsuario)
{
    int quantidadeOpcoes = 4;
    int escolha;
    char titulo[TAM_TEXTO + 30];
    size_t espacoNoTitulo;
    Data hoje;
    struct MenuOpcao opcoes[10];

    strcpy(titulo, "AREA DO USUARIO - ");
    espacoNoTitulo = sizeof titulo - strlen(titulo) - 1;
    strncat(titulo, usuariosCadastrados[indiceUsuario].nome, espacoNoTitulo);

    if (usuariosCadastrados[indiceUsuario].qtdDespesas > 0) {
        limparTela();
        cabecalho("AVISOS DE DESPESAS", "", NULL);
        if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
            exibirAvisos(&usuariosCadastrados[indiceUsuario], hoje);
        else
            printf("Nao foi possivel obter a data local atual.\n");
        pausa();
    }

    do {
        opcoes[0].codigo = 1;
        strcpy(opcoes[0].nome, "Gerenciar investimentos");
        opcoes[1].codigo = 2;
        strcpy(opcoes[1].nome, "Gerenciar despesas");
        opcoes[2].codigo = 3;
        strcpy(opcoes[2].nome, "Relatorio bancario");
        opcoes[3].codigo = 0;
        strcpy(opcoes[3].nome, "Sair da conta (deslogar)");

        escolha = escolherOpcao(opcoes, titulo, "",
                                 &usuariosCadastrados[indiceUsuario].conta, quantidadeOpcoes);
        if (escolha == 1) {
            menuInvestimentos(indiceUsuario);
        } else if (escolha == 2) {
            menuDespesas(indiceUsuario);
        } else if (escolha == 3) {
            menuRelatorio(indiceUsuario);
        }
    } while (escolha != 0);

    printf("\nSaindo da conta de %s...\n", usuariosCadastrados[indiceUsuario].nome);
    pausa();
}

void menuConfigUsuarios(void)
{
    int quantidadeOpcoes = 3;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1;
        strcpy(opcoes[0].nome, "Cadastrar usuario");
        opcoes[1].codigo = 2;
        strcpy(opcoes[1].nome, "Remover usuario");
        opcoes[2].codigo = 0;
        strcpy(opcoes[2].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "CONFIGURACOES DE USUARIOS", "", NULL, quantidadeOpcoes);
        if (escolha == 1) {
            cadastrarUsuario();
            pausa();
        } else if (escolha == 2) {
            removerUsuario();
            pausa();
            if (totalUsuariosCadastrados == 0)
                escolha = 0;
        }
    } while (escolha != 0);
}

/* ======================== Programa principal ======================== */
int main(void)
{
    int opcaoInicial;
    int indiceUsuarioLogado;
    struct MenuOpcao opcoes[10];

    carregarDadosAoIniciar();

    do {
        if (totalUsuariosCadastrados == 0) {
            opcoes[0].codigo = 1;
            strcpy(opcoes[0].nome, "Criar meu primeiro usuario");
            opcoes[1].codigo = 0;
            strcpy(opcoes[1].nome, "Sair do programa");

            opcaoInicial = escolherOpcao(opcoes, "BEM-VINDO",
                                         "Ainda nao ha ninguem cadastrado. Vamos comecar?",
                                         NULL, 2);
            if (opcaoInicial == 1) {
                cadastrarUsuario();
                pausa();
            }
        } else {
            opcoes[0].codigo = 1;
            strcpy(opcoes[0].nome, "Entrar na minha conta");
            opcoes[1].codigo = 2;
            strcpy(opcoes[1].nome, "Cadastrar ou remover pessoas");
            opcoes[2].codigo = 3;
            strcpy(opcoes[2].nome, "Salvar meus dados agora");
            opcoes[3].codigo = 0;
            strcpy(opcoes[3].nome, "Sair do programa");

            opcaoInicial = escolherOpcao(opcoes, "TELA INICIAL",
                                         "Digite o numero da opcao e aperte ENTER",
                                         NULL, 4);
            if (opcaoInicial == 1) {
                indiceUsuarioLogado = fazerLogin();
                if (indiceUsuarioLogado != -1)
                    areaUsuario(indiceUsuarioLogado);
            } else if (opcaoInicial == 2) {
                menuConfigUsuarios();
            } else if (opcaoInicial == 3) {
                salvarDadosComAviso();
                pausa();
            }
        }
    } while (opcaoInicial != 0);

    relatorioGeralEncerramento();
    perguntarSalvarAoSair();
    printf("\nEncerrando o sistema... Ate logo!\n");
    return 0;
}
