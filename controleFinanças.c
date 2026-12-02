/*
 * SISTEMA DE GESTAO FINANCEIRA - VERSAO INTEGRADA
 * Programacao Estruturada - UNEB Campus II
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

/* Resultados possiveis do carregamento do arquivo .txt */
#define CARREGAR_ERRO        -1
#define CARREGAR_SEM_ARQUIVO  0
#define CARREGAR_OK           1
#define CARREGAR_VAZIO        2

/* ================================================================== */
/* ESTRUTURAS DO GRUPO*/
/* ================================================================== */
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

/* Dados do sistema mantidos globais: usuarios[] e qtdUsuarios representam o
   estado central compartilhado entre cadastro, login, menus, movimentacoes,
   despesas, investimentos e relatorios; mante-los globais evita propagar
   dois parametros extras em dezenas de funcoes de menu e operacao. */
Usuario usuarios[MAX_USUARIOS];
int qtdUsuarios = 0;

/* ================================================================== */
/* MENU: estrutura e funcoes de apoio                                  */
/* ================================================================== */
struct MenuOpcao {
    int codigo;      /* numero que o usuario digita */
    char nome[60];   /* texto mostrado na tela */
};

/* ================================================================== */
/* PROTOTIPOS DAS FUNCOES — agrupados por secao logica                 */
/* ================================================================== */

/* --- 1. Utilitarios / Entrada / Data --- */
int    lerInt(char msg[]);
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
int    compararDatas(Data a, Data b);
int    dataAtualLocal(int *dia, int *mes, int *ano);
int    diasNoMes(int mes, int ano);
Data   somarDiasData(Data base, int dias);
Data   adicionarMesesData(Data base, int meses);
Data   calcularProximoVencimento(Data base, int intervaloMeses, int intervaloDias);

/* --- 2. Menu / Interface --- */
void limparTela(void);
void pausa(void);
void cabecalho(char titulo[], char subtitulo[], const ContaBancaria *conta);
int  opcaoExiste(struct MenuOpcao opcoes[], int n, int escolha);
int  escolherOpcao(struct MenuOpcao opcoes[], char titulo[], char subtitulo[], const ContaBancaria *conta, int n);
int  perguntarSimNao(char pergunta[]);
void menuInvestimentos(int idx);
void menuDespesas(int idx);
void menuRelatorio(int idx);
void areaUsuario(int idx);
void menuConfigUsuarios(void);

/* --- 3. Usuarios --- */
void lerNomeUsuario(char nome[], int capacidade);
void lerTipoConta(char tipo[]);
void lerSenhaUsuario(char senha[], int capacidade);
void cadastrarUsuario(void);
void removerUsuario(void);
int  fazerLogin(void);

/* --- 4. Movimentacoes --- */
void cadastrarMovimentacao(Usuario *u);
void exibirMovimentacoes(const Usuario *u);

/* --- 5. Despesas --- */
void atualizarDespesasFixas(Usuario *u, Data hoje);
void cadastrarDespesaComTipo(Usuario *u, int fixa);
void cadastrarDespesa(Usuario *u);
void cadastrarDespesaFixa(Usuario *u);
void exibirDespesas(Usuario *u);
void exibirAvisos(Usuario *u, Data hoje);
void pagarDespesa(Usuario *u);

/* --- 6. Investimentos --- */
void   lerDataAtualizacao(Data *periodo);
void   cadastrarInvestimento(Usuario *u);
void   calcularRendimentos(Usuario *u);
void   exibirInvestimentos(Usuario *u);
void   evolucaoInvestimento(Usuario *u);
void   sacarInvestimento(Usuario *u);
void   listarInvestimentosParaEscolha(const Usuario *u);
double calcularRendimentoInvestimento(Investimento inv);

/* --- 7. Relatorios --- */
void   resumoBancario(const Usuario *u);
void   gerarRelatorioTexto(Usuario *u);
void   relatorioGeralEncerramento(void);
void   calcularTotais(const Usuario *u, double *totalEntradas, double *totalSaidas);
double calcularSaldo(double dinheiroInicial, double totalEntradas, double totalSaidas);

/* --- 8. Persistencia (.txt) --- */
int  lerCampoArquivo(FILE *arq, const char chave[], char valor[], int capacidade);
int  lerInteiroArquivo(FILE *arq, const char chave[], int *destino);
int  lerDoubleArquivo(FILE *arq, const char chave[], double *destino);
int  lerDataArquivo(FILE *arq, const char chave[], Data *destino);
void escreverDataArquivo(FILE *arq, const char chave[], Data data);
void salvarUsuarioArquivo(FILE *arq, const Usuario *u, int numero);
int  salvarUsuariosArquivo(const char nomeArquivo[], const Usuario lista[], int quantidade);
int  carregarUsuarioArquivo(FILE *arq, Usuario *u);
int  carregarUsuariosArquivo(const char nomeArquivo[], Usuario lista[], int *quantidade);
void carregarDadosAoIniciar(void);
int  salvarDadosComAviso(void);
void perguntarSalvarAoSair(void);

/* ================================================================== */

int lerInt(char msg[])
{
    char buf[64];
    int i, inicio, fim, valido, estado;
    long valorLongo;
    char *fimPtr;

    for (;;) {
        estado = lerLinha(msg, buf, sizeof buf);
        if (estado == 0) return 0;

        if (estado < 0) {
            printf("Entrada invalida. Digite apenas numeros.\n");
            continue;
        }

        inicio = 0;
        fim = (int)strlen(buf);
        while (inicio < fim && isspace((unsigned char)buf[inicio]))
            inicio++;
        while (fim > inicio && isspace((unsigned char)buf[fim - 1]))
            fim--;

        valido = 1;
        if (inicio == fim) {
            valido = 0;
        } else {
            i = inicio;
            if (buf[i] == '-' || buf[i] == '+')
                i++;
            if (i == fim) {
                valido = 0;
            } else {
                while (i < fim) {
                    if (!isdigit((unsigned char)buf[i]))
                        valido = 0;
                    i++;
                }
            }
        }

        if (valido) {
            buf[fim] = '\0';
            valorLongo = strtol(&buf[inicio], &fimPtr, 10);
            if (*fimPtr == '\0' && valorLongo >= INT_MIN && valorLongo <= INT_MAX)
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
    int limite;

    if (data.ano < 1 || data.mes < 1 || data.mes > 12 || data.dia < 1)
        return 0;

    limite = diasPorMes[data.mes - 1];
    if (data.mes == 2 &&
        (data.ano % 400 == 0 ||
         (data.ano % 4 == 0 && data.ano % 100 != 0))) {
        limite = 29;
    }
    return data.dia <= limite;
}

long diaSerial(Data data)
{
    int diasPorMes[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    long total = 0;
    int a, m;

    for (a = 1; a < data.ano; a++) {
        if (a % 400 == 0 || (a % 4 == 0 && a % 100 != 0))
            total += 366;
        else
            total += 365;
    }

    for (m = 1; m < data.mes; m++) {
        total += diasPorMes[m - 1];
        if (m == 2 &&
            (data.ano % 400 == 0 ||
             (data.ano % 4 == 0 && data.ano % 100 != 0))) {
            total += 1;
        }
    }

    total += data.dia;
    return total;
}

int compararDatas(Data a, Data b)
{
    if (a.ano != b.ano) return a.ano < b.ano ? -1 : 1;
    if (a.mes != b.mes) return a.mes < b.mes ? -1 : 1;
    if (a.dia != b.dia) return a.dia < b.dia ? -1 : 1;
    return 0;
}

int dataAtualLocal(int *dia, int *mes, int *ano)
{
    time_t agora;
    struct tm *local;

    agora = time(NULL);
    local = localtime(&agora);
    if (local == NULL) return 0;

    *dia = local->tm_mday;
    *mes = local->tm_mon + 1;
    *ano = local->tm_year + 1900;
    return 1;
}

int diasNoMes(int mes, int ano)
{
    int diasPorMes[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int limite;

    if (mes < 1 || mes > 12) return 30;
    limite = diasPorMes[mes - 1];
    if (mes == 2 && (ano % 400 == 0 || (ano % 4 == 0 && ano % 100 != 0)))
        limite = 29;
    return limite;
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

/* Retorna 1 quando leu a linha, 0 no fim da entrada e -1 se ela excedeu o limite. */
int lerLinha(char prompt[], char destino[], int capacidade)
{
    int tamanho;
    int proximo;
    char *quebra;

    if (capacidade < 2) return 0;
    printf("%s", prompt);
    if (fgets(destino, capacidade, stdin) == NULL) return 0;

    quebra = strchr(destino, '\n');
    if (quebra == NULL) {
        proximo = getchar();
        if (proximo != '\n' && proximo != EOF) {
            while (proximo != '\n' && proximo != EOF)
                proximo = getchar();
            return -1;
        }
    }

    tamanho = (int)strcspn(destino, "\r\n");
    destino[tamanho] = '\0';
    return 1;
}

int lerDescricaoObrigatoria(char prompt[], char destino[], int capacidade)
{
    int estado;
    int inicio;
    int fim;
    int i;

    for (;;) {
        estado = lerLinha(prompt, destino, capacidade);
        if (estado == 0) return 0;
        if (estado < 0) {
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
                for (i = 0; i < fim - inicio; i++) {
                    destino[i] = destino[inicio + i];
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
    int i;
    Data candidata;

    tamanho = (int)strlen(texto);
    if (tamanho != 10 || texto[2] != '/' || texto[5] != '/')
        return 0;

    for (i = 0; i < 10; i++) {
        if (i != 2 && i != 5 && !isdigit((unsigned char)texto[i]))
            return 0;
    }

    candidata.dia = (texto[0] - '0') * 10 + (texto[1] - '0');
    candidata.mes = (texto[3] - '0') * 10 + (texto[4] - '0');
    candidata.ano = (texto[6] - '0') * 1000 +
                    (texto[7] - '0') * 100 +
                    (texto[8] - '0') * 10 +
                    (texto[9] - '0');

    if (!dataValida(candidata)) return 0;
    *dia = candidata.dia;
    *mes = candidata.mes;
    *ano = candidata.ano;
    return 1;
}

int lerDataObrigatoria(char prompt[], int *dia, int *mes, int *ano)
{
    char entrada[32];
    int estado;

    for (;;) {
        estado = lerLinha(prompt, entrada, sizeof entrada);
        if (estado == 0) return 0;
        if (estado < 0 || !interpretarData(entrada, dia, mes, ano)) {
            printf("Data invalida. Informe uma data real no formato DD/MM/AAAA.\n");
        } else {
            return 1;
        }
    }
}

int lerDouble(char prompt[], double *destino, int permiteNegativo, int permiteZero)
{
    char entrada[64];
    int estado;
    int i, inicio, fim;
    int pontos, temDigito, valido;
    double valor;

    for (;;) {
        estado = lerLinha(prompt, entrada, sizeof entrada);
        if (estado == 0) return 0;

        if (estado < 0) {
            printf("Valor invalido. Informe um numero valido.\n");
            continue;
        }

        inicio = 0;
        fim = (int)strlen(entrada);
        while (inicio < fim && isspace((unsigned char)entrada[inicio]))
            inicio++;
        while (fim > inicio && isspace((unsigned char)entrada[fim - 1]))
            fim--;

        pontos = 0;
        temDigito = 0;
        valido = 1;

        if (inicio == fim) {
            valido = 0;
        } else {
            i = inicio;
            if (entrada[i] == '-' || entrada[i] == '+') {
                if (entrada[i] == '-' && !permiteNegativo)
                    valido = 0;
                i++;
            }

            while (i < fim) {
                if (entrada[i] == ',')
                    entrada[i] = '.';

                if (entrada[i] == '.') {
                    pontos++;
                    if (pontos > 1)
                        valido = 0;
                } else if (isdigit((unsigned char)entrada[i])) {
                    temDigito = 1;
                } else {
                    valido = 0;
                }
                i++;
            }
        }

        if (valido && temDigito) {
            entrada[fim] = '\0';
            valor = atof(&entrada[inicio]);
            if ((permiteNegativo || valor >= 0.0) &&
                (permiteZero || valor > 0.0 || (permiteNegativo && valor < 0.0))) {
                *destino = valor;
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
    int c;

    printf("%s", prompt);
    if (fgets(destino, capacidade, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    if (strchr(destino, '\n') == NULL) {   /* linha maior que o campo: descarta o resto */
        c = getchar();
        while (c != '\n' && c != EOF)
            c = getchar();
    }
    destino[strcspn(destino, "\r\n")] = '\0';
}

void trocarVirgulaPorPonto(char texto[])
{
    int k;
    for (k = 0; texto[k] != '\0'; k++) {
        if (texto[k] == ',') texto[k] = '.';
    }
}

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
    int c;
    printf("\nPressione ENTER para continuar...");
    c = getchar();
    while (c != '\n' && c != EOF)
        c = getchar();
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

/* Confere se o codigo digitado existe no vetor de opcoes */
int opcaoExiste(struct MenuOpcao opcoes[], int n, int escolha)
{
    int i;
    for (i = 0; i < n; i++)
        if (opcoes[i].codigo == escolha)
            return 1;
    return 0;
}

/* Mostra as opcoes com laco e repete a leitura ate a escolha ser valida */
int escolherOpcao(struct MenuOpcao opcoes[], char titulo[], char subtitulo[], const ContaBancaria *conta, int n)
{
    int i, escolha;

    for (;;) {
        limparTela();
        cabecalho(titulo, subtitulo, conta);
        for (i = 0; i < n; i++)
            printf("  [%d] %s\n", opcoes[i].codigo, opcoes[i].nome);
        printf("------------------------------------------\n");

        escolha = lerInt("Escolha uma opcao: ");
        if (opcaoExiste(opcoes, n, escolha))
            return escolha;

        printf("Opcao invalida! Tente novamente.\n");
        pausa();
    }
}

/* Pergunta Sim/Nao de forma simples. Aceita 1, S, Sim, 2, N, Nao.
   Retorna 1 para Sim e 0 para Nao (ou fim da entrada). */
int perguntarSimNao(char pergunta[])
{
    char entrada[64];
    int i, c;
    for (;;) {
        printf("%s\n", pergunta);
        printf("  [1] Sim\n");
        printf("  [2] Nao\n");
        printf("Digite 1 ou 2 e aperte ENTER: ");
        if (fgets(entrada, sizeof entrada, stdin) == NULL) return 0;
        if (strchr(entrada, '\n') == NULL) {            /* descarta o excesso */
            c = getchar();
            while (c != '\n' && c != EOF) c = getchar();
        }
        i = 0;
        while (entrada[i] != '\0' && isspace((unsigned char)entrada[i])) i++;
        if (entrada[i] == '1' || entrada[i] == 's' || entrada[i] == 'S') return 1;
        if (entrada[i] == '2' || entrada[i] == 'n' || entrada[i] == 'N') return 0;
        printf("\nNao entendi sua resposta. Digite 1 para SIM ou 2 para NAO.\n\n");
    }
}

/* ================================================================== */
/* USUARIOS (cadastro usuario)                                         */
/* ================================================================== */

void lerNomeUsuario(char nome[], int capacidade)
{
    int i;
    int nomeRepetido;

    do {
        nomeRepetido = 0;
        if (!lerDescricaoObrigatoria("\nNome de usuario: ", nome, capacidade)) {
            nome[0] = '\0';
            return;
        }

        for (i = 0; i < qtdUsuarios; i++) {
            if (strcmp(usuarios[i].nome, nome) == 0) {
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
    int i;
    int senhaValida;
    int estado;

    do {
        int temEspaco = 0;
        int qtdCaracteres = 0;
        senhaValida = 1;

        estado = lerLinha("Crie uma senha (minimo 4 caracteres, sem espacos): ",
                          senha, capacidade);
        if (estado == 0) {
            senha[0] = '\0';
            return;
        }
        if (estado < 0) {
            printf("Erro: Senha muito longa! Use ate %d caracteres.\n",
                   capacidade - 1);
            senhaValida = 0;
            continue;
        }

        for (i = 0; senha[i] != '\0'; i++) {
            if (isspace((unsigned char)senha[i])) {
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

/* Cadastra um usuario. Serve tanto para o primeiro usuario quanto para os
   seguintes (as checagens de nome/conta repetidos so atuam se ja houver
   usuarios cadastrados). */
void cadastrarUsuario(void)
{
    int i;
    int contaRepetida;
    int primeiro = (qtdUsuarios == 0);

    if (qtdUsuarios >= MAX_USUARIOS) {
        printf("\nLimite maximo de usuarios atingido!\n");
        return;
    }

    lerNomeUsuario(usuarios[qtdUsuarios].nome, TAM_TEXTO);
    if (usuarios[qtdUsuarios].nome[0] == '\0')
        return;

    if (!lerDouble("Quantidade de dinheiro total inicial (ex: 1000, 0 ou -50): R$ ",
                   &usuarios[qtdUsuarios].conta.dinheiroInicial, 1, 1)) {
        return;
    }

    do {
        usuarios[qtdUsuarios].conta.agencia = lerInt("Numero da agencia: ");
        if (usuarios[qtdUsuarios].conta.agencia <= 0) {
            printf("Erro: Informe uma agencia maior que zero!\n");
        }
    } while (usuarios[qtdUsuarios].conta.agencia <= 0);

    do {
        contaRepetida = 0;
        usuarios[qtdUsuarios].conta.numeroConta = lerInt("Numero da conta bancaria: ");

        if (usuarios[qtdUsuarios].conta.numeroConta <= 0) {
            printf("Erro: O numero da conta deve ser maior que zero!\n");
            contaRepetida = 1;
        } else {
            for (i = 0; i < qtdUsuarios; i++) {
                if (usuarios[i].conta.numeroConta ==
                    usuarios[qtdUsuarios].conta.numeroConta) {
                    printf("Erro: Numero de conta ja existe!\n");
                    contaRepetida = 1;
                    break;
                }
            }
        }
    } while (contaRepetida == 1);

    lerTipoConta(usuarios[qtdUsuarios].conta.tipo);
    lerSenhaUsuario(usuarios[qtdUsuarios].senha, 30);
    if (usuarios[qtdUsuarios].senha[0] == '\0')
        return;

    usuarios[qtdUsuarios].qtdRegistros = 0;
    usuarios[qtdUsuarios].qtdInvestimentos = 0;
    usuarios[qtdUsuarios].qtdHistoricos = 0;
    usuarios[qtdUsuarios].qtdDespesas = 0;
    qtdUsuarios++;

    if (primeiro)
        printf("\nPrimeiro usuario criado com sucesso!\n");
    else
        printf("\nUsuario cadastrado com sucesso!\n");
}

void removerUsuario(void)
{
    int i;
    int idxRemover;
    int estado;
    char senhaConfirmacao[30];

    if (qtdUsuarios == 0) {
        printf("\nNenhum usuario para remover.\n");
        return;
    }

    printf("\n--- REMOVER USUARIO ---\n");
    for (i = 0; i < qtdUsuarios; i++) {
        printf("%d - %s\n", i + 1, usuarios[i].nome);
    }
    printf("0 - Cancelar\n");
    idxRemover = lerInt("\nEscolha o usuario que deseja remover: ") - 1;

    if (idxRemover >= 0 && idxRemover < qtdUsuarios) {
        printf("Digite a senha do usuario '%s' para confirmar a remocao: ",
               usuarios[idxRemover].nome);
        estado = lerLinha("", senhaConfirmacao, sizeof senhaConfirmacao);
        if (estado <= 0) {
            printf("\nErro: Senha incorreta! O usuario nao foi removido.\n");
            return;
        }

        if (strcmp(usuarios[idxRemover].senha, senhaConfirmacao) == 0) {
            for (i = idxRemover; i < qtdUsuarios - 1; i++) {
                usuarios[i] = usuarios[i + 1];
            }
            qtdUsuarios--;
            printf("\nUsuario removido com sucesso!\n");
        } else {
            printf("\nErro: Senha incorreta! O usuario nao foi removido.\n");
        }
    } else if (idxRemover != -1) {
        printf("\nUsuario invalido!\n");
    }
}

/* Devolve o indice do usuario logado, ou -1 se o login nao ocorrer */
int fazerLogin(void)
{
    int i;
    int idxLogin;
    int estado;
    char senhaTentativa[30];

    printf("\n--- ESCOLHA O USUARIO PARA LOGIN ---\n");
    for (i = 0; i < qtdUsuarios; i++) {
        printf("%d - %s (Conta %s: %d)\n",
               i + 1,
               usuarios[i].nome,
               usuarios[i].conta.tipo,
               usuarios[i].conta.numeroConta);
    }
    printf("0 - Cancelar\n");
    idxLogin = lerInt("\nUsuario: ") - 1;

    if (idxLogin >= 0 && idxLogin < qtdUsuarios) {
        printf("Digite a senha de '%s': ", usuarios[idxLogin].nome);
        estado = lerLinha("", senhaTentativa, sizeof senhaTentativa);
        if (estado <= 0) {
            printf("\nErro: Senha incorreta!\n");
            pausa();
            return -1;
        }

        if (strcmp(usuarios[idxLogin].senha, senhaTentativa) == 0) {
            printf("\nLogin realizado com sucesso! Bem-vindo(a), %s.\n",
                   usuarios[idxLogin].nome);
            return idxLogin;
        } else {
            printf("\nErro: Senha incorreta!\n");
            pausa();
        }
    } else if (idxLogin != -1) {
        printf("\nUsuario invalido!\n");
        pausa();
    }
    return -1;
}

/* ================================================================== */
/* MOVIMENTACOES / DESPESAS                                            */
/* ================================================================== */
void cadastrarMovimentacao(Usuario *u)
{
    int k;
    double valorLido;
    int pos;

    if (u->qtdRegistros < MAX_REGISTROS) {
        pos = u->qtdRegistros;

        if (!lerDescricaoObrigatoria("\nDescricao: ",
                                     u->registros[pos].descricao, TAM_TEXTO)) {
            return;
        }

        do {
            if (!lerDescricaoObrigatoria("Tipo (Entrada ou Saida): ",
                                         u->registros[pos].tipo, 20)) {
                return;
            }

            for (k = 0; u->registros[pos].tipo[k] != '\0'; k++) {
                u->registros[pos].tipo[k] =
                    (char)tolower((unsigned char)u->registros[pos].tipo[k]);
            }

            if (strcmp(u->registros[pos].tipo, "entrada") != 0 &&
                strcmp(u->registros[pos].tipo, "saida") != 0) {
                printf("Erro: Tipo invalido! Digite Entrada ou Saida.\n");
            }
        } while (strcmp(u->registros[pos].tipo, "entrada") != 0 &&
                 strcmp(u->registros[pos].tipo, "saida") != 0);

        if (!lerDescricaoObrigatoria("Status (Pago, Pendente etc.): ",
                                     u->registros[pos].status, 30)) {
            return;
        }

        valorLido = lerValorPositivo("Valor: R$ ");
        if (valorLido <= 0.0) return;
        u->registros[pos].valor = valorLido;

        u->qtdRegistros++;

        printf("\nMovimentacao cadastrada!\n");

    } else {
        printf("\nLimite de registros atingido!\n");
    }
}

void exibirMovimentacoes(const Usuario *u)
{
    int i;
    if (u->qtdRegistros == 0) {
        printf("\nNenhuma movimentacao cadastrada.\n");
    } else {
        printf("\n===== MOVIMENTACOES DE %s =====\n", u->nome);

        for (i = 0; i < u->qtdRegistros; i++) {
            printf("\nRegistro %d\n", i + 1);
            printf("Descricao: %s\n", u->registros[i].descricao);
            printf("Tipo: %s\n", u->registros[i].tipo);
            printf("Status: %s\n", u->registros[i].status);
            printf("Valor: R$ %.2f\n", u->registros[i].valor);
        }
    }
}

void atualizarDespesasFixas(Usuario *u, Data hoje)
{
    int i;
    int novoReg;
    Despesa *d;

    if (!dataValida(hoje)) return;

    for (i = 0; i < u->qtdDespesas; i++) {
        d = &u->despesas[i];
        if (d->fixa && d->paga && compararDatas(hoje, d->prazoPagamento) > 0) {
            d->prazoPagamento = d->proximoVencimento;
            d->proximoVencimento = calcularProximoVencimento(d->prazoPagamento, d->intervaloMeses, d->intervaloDias);
            d->paga = 0;
            d->dataPagamento.dia = 0;
            d->dataPagamento.mes = 0;
            d->dataPagamento.ano = 0;

            if (u->qtdRegistros < MAX_REGISTROS) {
                novoReg = u->qtdRegistros;
                d->indiceRegistroRelatorio = novoReg;
                strcpy(u->registros[novoReg].descricao, d->descricao);
                strcpy(u->registros[novoReg].tipo, "saida");
                strcpy(u->registros[novoReg].status, "Pendente");
                u->registros[novoReg].valor = d->valor;
                u->qtdRegistros++;
            } else {
                d->indiceRegistroRelatorio = -1;
            }
        }
    }
}

void cadastrarDespesaComTipo(Usuario *u, int fixa)
{
    Despesa nova;
    int indiceRegistro;
    int ehMensal;
    int unidade;
    int intervalo;
    double valorLido;

    if (u->qtdDespesas >= MAX_DESPESAS ||
        u->qtdRegistros >= MAX_REGISTROS) {
        printf("\nLimite de despesas ou movimentacoes atingido!\n");
        return;
    }

    nova.id = 0;
    nova.descricao[0] = '\0';
    nova.valor = 0.0;
    nova.prazoPagamento.dia = 0;
    nova.prazoPagamento.mes = 0;
    nova.prazoPagamento.ano = 0;
    nova.paga = 0;
    nova.dataPagamento.dia = 0;
    nova.dataPagamento.mes = 0;
    nova.dataPagamento.ano = 0;
    nova.indiceRegistroRelatorio = -1;
    nova.fixa = fixa ? 1 : 0;
    nova.intervaloDias = 0;
    nova.intervaloMeses = 0;
    nova.proximoVencimento.dia = 0;
    nova.proximoVencimento.mes = 0;
    nova.proximoVencimento.ano = 0;

    if (!lerDescricaoObrigatoria("\nDescricao da despesa: ",
                                 nova.descricao, sizeof nova.descricao)) {
        return;
    }

    valorLido = lerValorPositivo("Valor: R$ ");
    if (valorLido <= 0.0) return;
    nova.valor = valorLido;

    if (!lerDataObrigatoria("Prazo de pagamento (DD/MM/AAAA): ",
                            &nova.prazoPagamento.dia,
                            &nova.prazoPagamento.mes,
                            &nova.prazoPagamento.ano)) {
        return;
    }

    if (nova.fixa) {
        do {
            ehMensal = lerInt("A cobranca e mensal? (1 - Sim / 2 - Nao): ");
            if (ehMensal != 1 && ehMensal != 2)
                printf("Opcao invalida. Digite 1 ou 2.\n");
        } while (ehMensal != 1 && ehMensal != 2);

        if (ehMensal == 1) {
            nova.intervaloMeses = 1;
        } else {
            do {
                unidade = lerInt("Intervalo em (1 - Dias / 2 - Meses): ");
                if (unidade != 1 && unidade != 2)
                    printf("Opcao invalida. Digite 1 ou 2.\n");
            } while (unidade != 1 && unidade != 2);

            do {
                intervalo = lerInt("Informe o intervalo (maior que 0): ");
                if (intervalo <= 0 ||
                    (unidade == 1 && intervalo > 3650) ||
                    (unidade == 2 && intervalo > 120)) {
                    printf("Intervalo invalido. Informe um valor entre 1 e %d.\n",
                           unidade == 1 ? 3650 : 120);
                }
            } while (intervalo <= 0 ||
                     (unidade == 1 && intervalo > 3650) ||
                     (unidade == 2 && intervalo > 120));

            if (unidade == 1)
                nova.intervaloDias = intervalo;
            else
                nova.intervaloMeses = intervalo;
        }
        nova.proximoVencimento = calcularProximoVencimento(nova.prazoPagamento, nova.intervaloMeses, nova.intervaloDias);
    } else {
        nova.proximoVencimento = nova.prazoPagamento;
    }

    nova.id = u->qtdDespesas + 1;
    nova.paga = 0;
    indiceRegistro = u->qtdRegistros;
    nova.indiceRegistroRelatorio = indiceRegistro;

    u->despesas[u->qtdDespesas] = nova;
    strcpy(u->registros[indiceRegistro].descricao, nova.descricao);
    strcpy(u->registros[indiceRegistro].tipo, "saida");
    strcpy(u->registros[indiceRegistro].status, "Pendente");
    u->registros[indiceRegistro].valor = nova.valor;

    u->qtdDespesas++;
    u->qtdRegistros++;

    if (nova.fixa) {
        printf("\nDespesa fixa cadastrada com vencimento em %02d/%02d/%04d.\n",
               nova.prazoPagamento.dia,
               nova.prazoPagamento.mes,
               nova.prazoPagamento.ano);
        printf("Proximo ciclo previsto: %02d/%02d/%04d.\n",
               nova.proximoVencimento.dia,
               nova.proximoVencimento.mes,
               nova.proximoVencimento.ano);
    } else {
        printf("\nDespesa cadastrada com vencimento em %02d/%02d/%04d.\n",
               nova.prazoPagamento.dia,
               nova.prazoPagamento.mes,
               nova.prazoPagamento.ano);
    }
}

void cadastrarDespesa(Usuario *u)
{
    cadastrarDespesaComTipo(u, 0);
}

void cadastrarDespesaFixa(Usuario *u)
{
    cadastrarDespesaComTipo(u, 1);
}

void exibirDespesas(Usuario *u)
{
    int i;
    Data hoje;
    Despesa d;

    if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
        atualizarDespesasFixas(u, hoje);

    if (u->qtdDespesas == 0) {
        printf("\nNenhuma despesa com vencimento cadastrada.\n");
        return;
    }

    printf("\n===== DESPESAS DE %s =====\n", u->nome);
    for (i = 0; i < u->qtdDespesas; i++) {
        d = u->despesas[i];
        printf("\nID: %d | %s | R$ %.2f",
               d.id,
               d.descricao,
               d.valor);
        if (d.fixa) {
            if (d.intervaloMeses == 1)
                printf(" [FIXA - Mensal]\n");
            else if (d.intervaloMeses > 1)
                printf(" [FIXA - A cada %d meses]\n", d.intervaloMeses);
            else
                printf(" [FIXA - A cada %d dias]\n", d.intervaloDias);
        } else {
            printf("\n");
        }
        printf("Vencimento: %02d/%02d/%04d\n",
               d.prazoPagamento.dia,
               d.prazoPagamento.mes,
               d.prazoPagamento.ano);
        if (d.paga) {
            printf("Status: [PAGO] | Data de pagamento: %02d/%02d/%04d\n",
                   d.dataPagamento.dia,
                   d.dataPagamento.mes,
                   d.dataPagamento.ano);
            if (d.fixa) {
                printf("Proximo pagamento: %02d/%02d/%04d\n",
                       d.proximoVencimento.dia,
                       d.proximoVencimento.mes,
                       d.proximoVencimento.ano);
            }
        } else {
            printf("Status: Pendente\n");
        }
    }
}

void exibirAvisos(Usuario *u, Data hoje)
{
    int i;
    int encontrou;
    int comparacao;
    int dias;
    long diferenca;
    long serialHoje;

    if (!dataValida(hoje)) {
        printf("\nNao foi possivel obter uma data atual valida para os avisos.\n");
        return;
    }

    atualizarDespesasFixas(u, hoje);

    encontrou = 0;
    serialHoje = diaSerial(hoje);
    printf("\n===== AVISOS DE VENCIMENTO =====\n");
    for (i = 0; i < u->qtdDespesas; i++) {
        if (u->despesas[i].paga == 0) {
            comparacao = compararDatas(u->despesas[i].prazoPagamento, hoje);
            diferenca = diaSerial(u->despesas[i].prazoPagamento) - serialHoje;

            if (!(comparacao > 0 && diferenca > 7)) {
                encontrou = 1;
                if (comparacao < 0) {
                    printf("VENCIDA | ");
                } else if (comparacao == 0) {
                    printf("VENCE HOJE | ");
                } else {
                    dias = (int)diferenca;
                    printf("VENCE EM %d DIA(S) | ", dias);
                }
                printf("ID: %d | %s | R$ %.2f | Prazo: %02d/%02d/%04d\n",
                       u->despesas[i].id,
                       u->despesas[i].descricao,
                       u->despesas[i].valor,
                       u->despesas[i].prazoPagamento.dia,
                       u->despesas[i].prazoPagamento.mes,
                       u->despesas[i].prazoPagamento.ano);
            }
        }
    }

    if (!encontrou)
        printf("Nenhuma despesa pendente vence nos proximos sete dias.\n");
}

void pagarDespesa(Usuario *u)
{
    int id;
    int indice;
    int indiceRegistro;
    Data dataPagamento;

    if (u->qtdDespesas == 0) {
        printf("\nNenhuma despesa cadastrada para pagar.\n");
        return;
    }

    exibirDespesas(u);
    id = lerInt("\nID da despesa a pagar (0 para cancelar): ");
    if (id == 0) return;
    if (id < 1 || id > u->qtdDespesas) {
        printf("\nID de despesa invalido.\n");
        return;
    }

    indice = id - 1;
    if (u->despesas[indice].paga) {
        printf("\nEssa despesa ja foi paga em %02d/%02d/%04d.\n",
               u->despesas[indice].dataPagamento.dia,
               u->despesas[indice].dataPagamento.mes,
               u->despesas[indice].dataPagamento.ano);
        if (u->despesas[indice].fixa) {
            printf("Proximo pagamento: %02d/%02d/%04d.\n",
                   u->despesas[indice].proximoVencimento.dia,
                   u->despesas[indice].proximoVencimento.mes,
                   u->despesas[indice].proximoVencimento.ano);
        }
        return;
    }

    if (!lerDataObrigatoria("Data do pagamento (DD/MM/AAAA): ",
                            &dataPagamento.dia,
                            &dataPagamento.mes,
                            &dataPagamento.ano)) {
        return;
    }

    u->despesas[indice].dataPagamento = dataPagamento;
    u->despesas[indice].paga = 1;
    if (u->despesas[indice].fixa) {
        u->despesas[indice].proximoVencimento =
            calcularProximoVencimento(u->despesas[indice].prazoPagamento,
                                      u->despesas[indice].intervaloMeses,
                                      u->despesas[indice].intervaloDias);
    }

    indiceRegistro = u->despesas[indice].indiceRegistroRelatorio;
    if (indiceRegistro >= 0 && indiceRegistro < u->qtdRegistros)
        strcpy(u->registros[indiceRegistro].status, "Pago");

    printf("\nDespesa \"%s\" marcada como [PAGO] em %02d/%02d/%04d.\n",
           u->despesas[indice].descricao,
           dataPagamento.dia,
           dataPagamento.mes,
           dataPagamento.ano);
    if (u->despesas[indice].fixa) {
        printf("Proximo pagamento previsto: %02d/%02d/%04d.\n",
               u->despesas[indice].proximoVencimento.dia,
               u->despesas[indice].proximoVencimento.mes,
               u->despesas[indice].proximoVencimento.ano);
    }
}

/* ================================================================== */
/* INVESTIMENTOS                                                       */
/* ================================================================== */

/* Calcula o rendimento de um investimento (valorAtual - valorInicial).
   Recebe por valor pois apenas le os campos. */
double calcularRendimentoInvestimento(Investimento inv)
{
    return inv.valorAtual - inv.valorInicial;
}

/* Exibe a lista numerada de investimentos do usuario para o usuario
   escolher um (compartilhada por evolucaoInvestimento e sacarInvestimento). */
void listarInvestimentosParaEscolha(const Usuario *u)
{
    int i;
    for (i = 0; i < u->qtdInvestimentos; i++) {
        printf("%d - %s | Tipo: %s | Valor Atual: R$ %.2f | Status: %s\n",
               i + 1,
               u->investimentos[i].nome,
               u->investimentos[i].tipo,
               u->investimentos[i].valorAtual,
               u->investimentos[i].status);
    }
}

void cadastrarInvestimento(Usuario *u)
{
    int i, pos;
    double valorLido;

    if (u->qtdInvestimentos < MAX_INVESTIMENTOS) {
        int invalido;
        pos = u->qtdInvestimentos;

        do {
            invalido = 0;
            if (!lerDescricaoObrigatoria("\nNome do investimento: ",
                                         u->investimentos[pos].nome, TAM_TEXTO)) {
                return;
            }

            for (i = 0; i < u->qtdInvestimentos; i++) {
                if (strcmp(u->investimentos[i].nome,
                           u->investimentos[pos].nome) == 0) {
                    printf("Erro: Investimento ja cadastrado!\n");
                    invalido = 1;
                    break;
                }
            }
        } while (invalido == 1);

        if (!lerDescricaoObrigatoria("Tipo do investimento (ex: CDB, Tesouro, Acoes): ",
                                     u->investimentos[pos].tipo, 30)) {
            return;
        }

        valorLido = lerValorPositivo("Valor inicial: R$ ");
        if (valorLido <= 0.0) return;
        u->investimentos[pos].valorInicial = valorLido;

        if (!lerDouble("Valor atual: R$ ", &u->investimentos[pos].valorAtual, 0, 1))
            return;

        u->investimentos[pos].rendimento = 0;
        strcpy(u->investimentos[pos].status, "Ativo");

        u->qtdInvestimentos++;

        printf("\nInvestimento cadastrado!\n");

    } else {
        printf("\nLimite de investimentos atingido!\n");
    }
}

void calcularRendimentos(Usuario *u)
{
    int i;
    if (u->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== RENDIMENTOS (%s) =====\n", u->nome);

        for (i = 0; i < u->qtdInvestimentos; i++) {
            u->investimentos[i].rendimento =
                calcularRendimentoInvestimento(u->investimentos[i]);

            printf("\nInvestimento: %s\n", u->investimentos[i].nome);
            printf("Valor inicial: R$ %.2f\n", u->investimentos[i].valorInicial);
            printf("Valor atual: R$ %.2f\n", u->investimentos[i].valorAtual);
            printf("Rendimento: R$ %.2f\n", u->investimentos[i].rendimento);
        }
    }
}

void exibirInvestimentos(Usuario *u)
{
    int i;
    if (u->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== EXIBIR INVESTIMENTOS (%s) =====\n", u->nome);
        for (i = 0; i < u->qtdInvestimentos; i++) {
            u->investimentos[i].rendimento =
                calcularRendimentoInvestimento(u->investimentos[i]);

            printf("\nInvestimento %d\n", i + 1);
            printf("Nome: %s\n", u->investimentos[i].nome);
            printf("Tipo: %s\n", u->investimentos[i].tipo);
            printf("Status: %s\n", u->investimentos[i].status);
            printf("Valor Inicial: R$ %.2f\n", u->investimentos[i].valorInicial);
            printf("Valor Atual: R$ %.2f\n", u->investimentos[i].valorAtual);
            printf("Rendimento: R$ %.2f\n", u->investimentos[i].rendimento);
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

void evolucaoInvestimento(Usuario *u)
{
    int i;
    double somaEvolucao;

    if (u->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else if (u->qtdHistoricos >= MAX_HISTORICOS) {
        printf("\nLimite de registros de historico atingido!\n");
    } else {
        int idxInv;
        int posHist;
        double taxa;

        printf("\n===== ACAO DO INVESTIMENTO NO TEMPO =====\n");
        listarInvestimentosParaEscolha(u);

        printf("\nEscolha o investimento (1 a %d): ", u->qtdInvestimentos);
        idxInv = lerInt("") - 1;

        if (idxInv >= 0 && idxInv < u->qtdInvestimentos) {
            posHist = u->qtdHistoricos;

            lerDataAtualizacao(&u->historicos[posHist].periodo);

            do {
                if (!lerDouble("Taxa de variacao no periodo (em %%): ", &taxa, 1, 1))
                    return;
                if (taxa <= -100.0)
                    printf("Erro: A taxa deve ser maior que -100%%.\n");
            } while (taxa <= -100.0);

            strcpy(u->historicos[posHist].nomeInvestimento,
                   u->investimentos[idxInv].nome);
            u->historicos[posHist].valorAnterior =
                u->investimentos[idxInv].valorAtual;
            u->historicos[posHist].evolucao =
                u->investimentos[idxInv].valorAtual * (taxa / 100.0);
            u->historicos[posHist].valorAtualizado =
                u->historicos[posHist].valorAnterior +
                u->historicos[posHist].evolucao;

            u->investimentos[idxInv].valorAtual =
                u->historicos[posHist].valorAtualizado;
            u->investimentos[idxInv].rendimento =
                u->investimentos[idxInv].valorAtual -
                u->investimentos[idxInv].valorInicial;

            u->qtdHistoricos++;

            printf("\n--- HISTORICO DE EVOLUCAO DOS INVESTIMENTOS ---\n");
            somaEvolucao = 0;
            for (i = 0; i < u->qtdHistoricos; i++) {
                printf("Data: %02d/%02d/%04d | Investimento: %s | Antes: R$ %.2f | Depois: R$ %.2f | Evolucao: R$ %.2f\n",
                       u->historicos[i].periodo.dia,
                       u->historicos[i].periodo.mes,
                       u->historicos[i].periodo.ano,
                       u->historicos[i].nomeInvestimento,
                       u->historicos[i].valorAnterior,
                       u->historicos[i].valorAtualizado,
                       u->historicos[i].evolucao);
                somaEvolucao = somaEvolucao + u->historicos[i].evolucao;
            }
            printf("Evolucao total acumulada: R$ %.2f\n", somaEvolucao);

        } else {
            printf("\nInvestimento invalido!\n");
        }
    }
}

void sacarInvestimento(Usuario *u)
{
    if (u->qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        int idxInv;
        int posReg;
        double valorSaque;

        printf("\n===== REMOVER / SACAR INVESTIMENTO =====\n");
        listarInvestimentosParaEscolha(u);

        printf("\nEscolha o investimento para sacar (1 a %d): ", u->qtdInvestimentos);
        idxInv = lerInt("") - 1;

        if (idxInv >= 0 && idxInv < u->qtdInvestimentos) {
            if (strcmp(u->investimentos[idxInv].status, "Resgatado") == 0 ||
                u->investimentos[idxInv].valorAtual <= 0) {
                printf("\nErro: Este investimento ja foi totalmente resgatado/removido!\n");
            } else if (u->qtdRegistros >= MAX_REGISTROS) {
                printf("\nErro: Limite de movimentacoes atingido. Nao e possivel registrar o saque!\n");
            } else {
                printf("Maximo disponivel para saque: R$ %.2f\n",
                       u->investimentos[idxInv].valorAtual);
                valorSaque = lerValorPositivo("Informe o valor que deseja sacar: R$ ");
                if (valorSaque <= 0.0)
                    return;

                if (valorSaque > u->investimentos[idxInv].valorAtual + 0.005) {
                    printf("\nErro: Saldo insuficiente no investimento para esse saque!\n");
                } else {
                    u->investimentos[idxInv].valorAtual =
                        u->investimentos[idxInv].valorAtual - valorSaque;

                    if (u->investimentos[idxInv].valorAtual < 0.005) {
                        u->investimentos[idxInv].valorAtual = 0.0;
                        strcpy(u->investimentos[idxInv].status, "Resgatado");
                    } else {
                        strcpy(u->investimentos[idxInv].status, "Saque Parcial");
                    }

                    if (u->qtdRegistros < MAX_REGISTROS) {
                        posReg = u->qtdRegistros;
                        strcpy(u->registros[posReg].descricao, "Saque Investimento: ");
                        strncat(u->registros[posReg].descricao,
                                u->investimentos[idxInv].nome,
                                sizeof u->registros[posReg].descricao -
                                strlen(u->registros[posReg].descricao) - 1);
                        strcpy(u->registros[posReg].tipo, "entrada");
                        strcpy(u->registros[posReg].status, "Pago");
                        u->registros[posReg].valor = valorSaque;
                        u->qtdRegistros++;
                    }

                    printf("\nSaque de R$ %.2f realizado com sucesso!\n", valorSaque);
                    printf("Investimento: %s | Novo Valor Atual: R$ %.2f | Novo Status: %s\n",
                           u->investimentos[idxInv].nome,
                           u->investimentos[idxInv].valorAtual,
                           u->investimentos[idxInv].status);
                }
            }
        } else {
            printf("\nOpcao de investimento invalida!\n");
        }
    }
}

/* ================================================================== */
/* RELATORIO BANCARIO                                                  */
/* ================================================================== */

/* Percorre os registros do usuario e acumula totais de entradas e saidas.
   totalEntradas e totalSaidas sao saidas, recebidas por referencia. */
void calcularTotais(const Usuario *u, double *totalEntradas, double *totalSaidas)
{
    int i;
    *totalEntradas = 0.0;
    *totalSaidas   = 0.0;
    for (i = 0; i < u->qtdRegistros; i++) {
        if (strcmp(u->registros[i].tipo, "entrada") == 0)
            *totalEntradas += u->registros[i].valor;
        else if (strcmp(u->registros[i].tipo, "saida") == 0)
            *totalSaidas += u->registros[i].valor;
    }
}

double calcularSaldo(double dinheiroInicial, double totalEntradas, double totalSaidas)
{
    return dinheiroInicial + totalEntradas - totalSaidas;
}

void resumoBancario(const Usuario *u)
{
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    calcularTotais(u, &totalEntradas, &totalSaidas);
    saldo = calcularSaldo(u->conta.dinheiroInicial, totalEntradas, totalSaidas);

    printf("\n===== RESUMO BANCARIO (%s) =====\n", u->nome);
    printf("Dinheiro inicial da conta: R$ %.2f\n", u->conta.dinheiroInicial);
    printf("Total de entradas: R$ %.2f\n", totalEntradas);
    printf("Total de saidas: R$ %.2f\n", totalSaidas);
    printf("Saldo atual: R$ %.2f\n", saldo);
}

void gerarRelatorioTexto(Usuario *u)
{
    int i;
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    printf("\n===== RELATORIO BANCARIO DO USUARIO: %s =====\n", u->nome);
    printf("Conta %s: %d | Agencia: %d | Dinheiro Inicial: R$ %.2f\n\n",
           u->conta.tipo,
           u->conta.numeroConta,
           u->conta.agencia,
           u->conta.dinheiroInicial);

    printf("--- MOVIMENTACOES ---\n");
    for (i = 0; i < u->qtdRegistros; i++) {
        printf("Descricao: %s | Tipo: %s | Status: %s | Valor: R$ %.2f\n",
               u->registros[i].descricao,
               u->registros[i].tipo,
               u->registros[i].status,
               u->registros[i].valor);
    }

    printf("\n--- INVESTIMENTOS ---\n");
    for (i = 0; i < u->qtdInvestimentos; i++) {
        u->investimentos[i].rendimento =
            calcularRendimentoInvestimento(u->investimentos[i]);

        printf("Nome: %s | Tipo: %s | Status: %s | Inicial: R$ %.2f | Atual: R$ %.2f | Rendimento: R$ %.2f\n",
               u->investimentos[i].nome,
               u->investimentos[i].tipo,
               u->investimentos[i].status,
               u->investimentos[i].valorInicial,
               u->investimentos[i].valorAtual,
               u->investimentos[i].rendimento);
    }

    calcularTotais(u, &totalEntradas, &totalSaidas);
    saldo = calcularSaldo(u->conta.dinheiroInicial, totalEntradas, totalSaidas);

    printf("\n--- RESUMO ---\n");
    printf("Dinheiro Inicial: R$ %.2f | Entradas: R$ %.2f | Saidas: R$ %.2f | Saldo Final: R$ %.2f\n",
           u->conta.dinheiroInicial, totalEntradas, totalSaidas, saldo);
}

/* Relatorio geral oferecido ao sair do programa (igual ao original) */
void relatorioGeralEncerramento(void)
{
    int uIdx, i;
    int gerarAntesDeSair;
    double totalEntradas;
    double totalSaidas;
    double saldo;

    if (qtdUsuarios <= 0)
        return;

    gerarAntesDeSair = perguntarSimNao("\nDeseja gerar um relatorio geral antes de fechar?");

    if (gerarAntesDeSair == 1) {
        printf("\n========== RELATORIO GERAL DE ENCERRAMENTO ==========\n");

        for (uIdx = 0; uIdx < qtdUsuarios; uIdx++) {
            calcularTotais(&usuarios[uIdx], &totalEntradas, &totalSaidas);
            saldo = calcularSaldo(usuarios[uIdx].conta.dinheiroInicial, totalEntradas, totalSaidas);

            printf("\nUSUARIO %d: %s | Conta %s: %d (Ag: %d)\n",
                   uIdx + 1,
                   usuarios[uIdx].nome,
                   usuarios[uIdx].conta.tipo,
                   usuarios[uIdx].conta.numeroConta,
                   usuarios[uIdx].conta.agencia);
            printf("Dinheiro Inicial: R$ %.2f | Entradas: R$ %.2f | Saidas: R$ %.2f | Saldo Final: R$ %.2f\n",
                   usuarios[uIdx].conta.dinheiroInicial,
                   totalEntradas, totalSaidas, saldo);

            for (i = 0; i < usuarios[uIdx].qtdInvestimentos; i++) {
                usuarios[uIdx].investimentos[i].rendimento =
                    calcularRendimentoInvestimento(usuarios[uIdx].investimentos[i]);

                printf("   [Investimento] %s (%s) | Status: %s | Atual: R$ %.2f | Rendimento: R$ %.2f\n",
                       usuarios[uIdx].investimentos[i].nome,
                       usuarios[uIdx].investimentos[i].tipo,
                       usuarios[uIdx].investimentos[i].status,
                       usuarios[uIdx].investimentos[i].valorAtual,
                       usuarios[uIdx].investimentos[i].rendimento);
            }
        }

        printf("\n");
    }
}

/* ================================================================== */
/* PERSISTENCIA EM ARQUIVO .TXT (salvar / carregar)                   */
/* ================================================================== */

/* Le a proxima linha valida (ignora linhas vazias e comentarios '#'),
   confere se comeca com "chave=" e copia o valor.
   Retorna: 1 = sucesso, 0 = formato/chave invalida, -1 = fim do arquivo. */
int lerCampoArquivo(FILE *arq, const char chave[], char valor[], int capacidade)
{
    char linha[TAM_LINHA_ARQUIVO];
    char *igual;
    size_t tamChave;
    size_t i;
    int soEspaco;

    tamChave = strlen(chave);

    for (;;) {
        if (fgets(linha, sizeof linha, arq) == NULL)
            return -1;

        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '#')
            continue;

        soEspaco = 1;
        for (i = 0; linha[i] != '\0'; i++) {
            if (linha[i] != ' ' && linha[i] != '\t') {
                soEspaco = 0;
                break;
            }
        }
        if (soEspaco)
            continue;

        igual = strchr(linha, '=');
        if (igual == NULL)
            return 0;

        if ((size_t)(igual - linha) != tamChave ||
            strncmp(linha, chave, tamChave) != 0)
            return 0;

        if (capacidade > 0) {
            strncpy(valor, igual + 1, (size_t)(capacidade - 1));
            valor[capacidade - 1] = '\0';
        }
        return 1;
    }
}

int lerInteiroArquivo(FILE *arq, const char chave[], int *destino)
{
    char valor[64];
    char extra;

    if (lerCampoArquivo(arq, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %d %c", destino, &extra) != 1)
        return 0;
    return 1;
}

int lerDoubleArquivo(FILE *arq, const char chave[], double *destino)
{
    char valor[64];
    char extra;

    if (lerCampoArquivo(arq, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %lf %c", destino, &extra) != 1)
        return 0;
    return 1;
}

int lerDataArquivo(FILE *arq, const char chave[], Data *destino)
{
    char valor[32];
    char extra;

    if (lerCampoArquivo(arq, chave, valor, sizeof valor) != 1)
        return 0;
    if (sscanf(valor, " %d/%d/%d %c",
               &destino->dia, &destino->mes, &destino->ano, &extra) != 3)
        return 0;
    return 1;
}

void escreverDataArquivo(FILE *arq, const char chave[], Data data)
{
    fprintf(arq, "%s=%02d/%02d/%04d\n", chave, data.dia, data.mes, data.ano);
}

void salvarUsuarioArquivo(FILE *arq, const Usuario *u, int numero)
{
    int i;
    const RegistroRelatorio *r;
    const Investimento *inv;
    const HistoricoInvestimento *h;
    const Despesa *d;

    fprintf(arq, "\nUSUARIO=%d\n", numero);
    fprintf(arq, "NOME=%s\n", u->nome);
    fprintf(arq, "SENHA=%s\n", u->senha);
    fprintf(arq, "CONTA_TIPO=%s\n", u->conta.tipo);
    fprintf(arq, "CONTA_NUMERO=%d\n", u->conta.numeroConta);
    fprintf(arq, "CONTA_AGENCIA=%d\n", u->conta.agencia);
    fprintf(arq, "CONTA_DINHEIRO_INICIAL=%.2f\n", u->conta.dinheiroInicial);

    fprintf(arq, "QTD_REGISTROS=%d\n", u->qtdRegistros);
    for (i = 0; i < u->qtdRegistros; i++) {
        r = &u->registros[i];
        fprintf(arq, "REGISTRO=%d\n", i + 1);
        fprintf(arq, "REG_DESCRICAO=%s\n", r->descricao);
        fprintf(arq, "REG_TIPO=%s\n", r->tipo);
        fprintf(arq, "REG_STATUS=%s\n", r->status);
        fprintf(arq, "REG_VALOR=%.2f\n", r->valor);
    }

    fprintf(arq, "QTD_INVESTIMENTOS=%d\n", u->qtdInvestimentos);
    for (i = 0; i < u->qtdInvestimentos; i++) {
        inv = &u->investimentos[i];
        fprintf(arq, "INVESTIMENTO=%d\n", i + 1);
        fprintf(arq, "INV_NOME=%s\n", inv->nome);
        fprintf(arq, "INV_TIPO=%s\n", inv->tipo);
        fprintf(arq, "INV_STATUS=%s\n", inv->status);
        fprintf(arq, "INV_VALOR_INICIAL=%.2f\n", inv->valorInicial);
        fprintf(arq, "INV_VALOR_ATUAL=%.2f\n", inv->valorAtual);
        fprintf(arq, "INV_RENDIMENTO=%.2f\n", inv->rendimento);
    }

    fprintf(arq, "QTD_HISTORICOS=%d\n", u->qtdHistoricos);
    for (i = 0; i < u->qtdHistoricos; i++) {
        h = &u->historicos[i];
        fprintf(arq, "HISTORICO=%d\n", i + 1);
        fprintf(arq, "HIS_NOME_INVESTIMENTO=%s\n", h->nomeInvestimento);
        escreverDataArquivo(arq, "HIS_PERIODO", h->periodo);
        fprintf(arq, "HIS_VALOR_ANTERIOR=%.2f\n", h->valorAnterior);
        fprintf(arq, "HIS_VALOR_ATUALIZADO=%.2f\n", h->valorAtualizado);
        fprintf(arq, "HIS_EVOLUCAO=%.2f\n", h->evolucao);
    }

    fprintf(arq, "QTD_DESPESAS=%d\n", u->qtdDespesas);
    for (i = 0; i < u->qtdDespesas; i++) {
        d = &u->despesas[i];
        fprintf(arq, "DESPESA=%d\n", i + 1);
        fprintf(arq, "DES_ID=%d\n", d->id);
        fprintf(arq, "DES_DESCRICAO=%s\n", d->descricao);
        fprintf(arq, "DES_VALOR=%.2f\n", d->valor);
        escreverDataArquivo(arq, "DES_PRAZO_PAGAMENTO", d->prazoPagamento);
        fprintf(arq, "DES_STATUS=%s\n", d->paga ? "PAGA" : "PENDENTE");
        escreverDataArquivo(arq, "DES_DATA_PAGAMENTO", d->dataPagamento);
        fprintf(arq, "DES_INDICE_REGISTRO=%d\n", d->indiceRegistroRelatorio);
        fprintf(arq, "DES_FIXA=%d\n", d->fixa ? 1 : 0);
        fprintf(arq, "DES_INTERVALO_DIAS=%d\n", d->intervaloDias);
        fprintf(arq, "DES_INTERVALO_MESES=%d\n", d->intervaloMeses);
        escreverDataArquivo(arq, "DES_PROXIMO_VENCIMENTO", d->proximoVencimento);
    }

    fprintf(arq, "FIM_USUARIO=%d\n", numero);
}

int salvarUsuariosArquivo(const char nomeArquivo[], const Usuario lista[], int quantidade)
{
    FILE *arq;
    int i;
    int ok;

    arq = fopen(nomeArquivo, "w");
    if (arq == NULL)
        return 0;

    fprintf(arq, "# SISTEMA DE GESTAO FINANCEIRA - ARQUIVO DE DADOS\n");
    fprintf(arq, "# Gerado automaticamente pelo programa. Nao edite manualmente.\n");
    fprintf(arq, "# Datas: DD/MM/AAAA (00/00/0000 = sem data). Valores com ponto decimal.\n");
    fprintf(arq, "VERSAO=%d\n", VERSAO_ARQUIVO);
    fprintf(arq, "QTD_USUARIOS=%d\n", quantidade);

    for (i = 0; i < quantidade; i++)
        salvarUsuarioArquivo(arq, &lista[i], i + 1);

    fprintf(arq, "\nFIM_ARQUIVO=1\n");

    ok = !ferror(arq);
    if (fclose(arq) != 0)
        ok = 0;
    return ok;
}

int carregarUsuarioArquivo(FILE *arq, Usuario *u)
{
    char aux[64];
    int i;
    int qtd;
    RegistroRelatorio *r;
    Investimento *inv;
    HistoricoInvestimento *h;
    Despesa *d;

    u->qtdRegistros = 0;
    u->qtdInvestimentos = 0;
    u->qtdHistoricos = 0;
    u->qtdDespesas = 0;

    if (!lerInteiroArquivo(arq, "USUARIO", &i)) return 0;
    if (lerCampoArquivo(arq, "NOME", u->nome, sizeof u->nome) != 1 || u->nome[0] == '\0') return 0;
    if (lerCampoArquivo(arq, "SENHA", u->senha, sizeof u->senha) != 1 || u->senha[0] == '\0') return 0;
    if (lerCampoArquivo(arq, "CONTA_TIPO", u->conta.tipo, sizeof u->conta.tipo) != 1) return 0;
    if (!lerInteiroArquivo(arq, "CONTA_NUMERO", &u->conta.numeroConta) || u->conta.numeroConta <= 0) return 0;
    if (!lerInteiroArquivo(arq, "CONTA_AGENCIA", &u->conta.agencia) || u->conta.agencia <= 0) return 0;
    if (!lerDoubleArquivo(arq, "CONTA_DINHEIRO_INICIAL", &u->conta.dinheiroInicial)) return 0;

    if (!lerInteiroArquivo(arq, "QTD_REGISTROS", &qtd) ||
        qtd < 0 || qtd > MAX_REGISTROS)
        return 0;
    for (i = 0; i < qtd; i++) {
        r = &u->registros[i];
        if (lerCampoArquivo(arq, "REGISTRO", aux, sizeof aux) != 1) return 0;
        if (lerCampoArquivo(arq, "REG_DESCRICAO", r->descricao, sizeof r->descricao) != 1) return 0;
        if (lerCampoArquivo(arq, "REG_TIPO", r->tipo, sizeof r->tipo) != 1) return 0;
        if (lerCampoArquivo(arq, "REG_STATUS", r->status, sizeof r->status) != 1) return 0;
        if (!lerDoubleArquivo(arq, "REG_VALOR", &r->valor) || r->valor < 0.0) return 0;
    }
    u->qtdRegistros = qtd;

    if (!lerInteiroArquivo(arq, "QTD_INVESTIMENTOS", &qtd) ||
        qtd < 0 || qtd > MAX_INVESTIMENTOS)
        return 0;
    for (i = 0; i < qtd; i++) {
        inv = &u->investimentos[i];
        if (lerCampoArquivo(arq, "INVESTIMENTO", aux, sizeof aux) != 1) return 0;
        if (lerCampoArquivo(arq, "INV_NOME", inv->nome, sizeof inv->nome) != 1 || inv->nome[0] == '\0') return 0;
        if (lerCampoArquivo(arq, "INV_TIPO", inv->tipo, sizeof inv->tipo) != 1) return 0;
        if (lerCampoArquivo(arq, "INV_STATUS", inv->status, sizeof inv->status) != 1) return 0;
        if (!lerDoubleArquivo(arq, "INV_VALOR_INICIAL", &inv->valorInicial) || inv->valorInicial <= 0.0) return 0;
        if (!lerDoubleArquivo(arq, "INV_VALOR_ATUAL", &inv->valorAtual) || inv->valorAtual < 0.0) return 0;
        if (!lerDoubleArquivo(arq, "INV_RENDIMENTO", &inv->rendimento)) return 0;
    }
    u->qtdInvestimentos = qtd;

    if (!lerInteiroArquivo(arq, "QTD_HISTORICOS", &qtd) ||
        qtd < 0 || qtd > MAX_HISTORICOS)
        return 0;
    for (i = 0; i < qtd; i++) {
        h = &u->historicos[i];
        if (lerCampoArquivo(arq, "HISTORICO", aux, sizeof aux) != 1) return 0;
        if (lerCampoArquivo(arq, "HIS_NOME_INVESTIMENTO", h->nomeInvestimento, sizeof h->nomeInvestimento) != 1) return 0;
        if (!lerDataArquivo(arq, "HIS_PERIODO", &h->periodo)) return 0;
        if (!dataValida(h->periodo) || h->periodo.ano > 9999) return 0;
        if (!lerDoubleArquivo(arq, "HIS_VALOR_ANTERIOR", &h->valorAnterior)) return 0;
        if (!lerDoubleArquivo(arq, "HIS_VALOR_ATUALIZADO", &h->valorAtualizado)) return 0;
        if (!lerDoubleArquivo(arq, "HIS_EVOLUCAO", &h->evolucao)) return 0;
    }
    u->qtdHistoricos = qtd;

    if (!lerInteiroArquivo(arq, "QTD_DESPESAS", &qtd) ||
        qtd < 0 || qtd > MAX_DESPESAS)
        return 0;
    for (i = 0; i < qtd; i++) {
        d = &u->despesas[i];
        if (lerCampoArquivo(arq, "DESPESA", aux, sizeof aux) != 1) return 0;
        if (!lerInteiroArquivo(arq, "DES_ID", &d->id) || d->id <= 0) return 0;
        if (lerCampoArquivo(arq, "DES_DESCRICAO", d->descricao, sizeof d->descricao) != 1) return 0;
        if (!lerDoubleArquivo(arq, "DES_VALOR", &d->valor) || d->valor <= 0.0) return 0;
        if (!lerDataArquivo(arq, "DES_PRAZO_PAGAMENTO", &d->prazoPagamento)) return 0;
        if (!dataValida(d->prazoPagamento) || d->prazoPagamento.ano > 9999) return 0;
        if (lerCampoArquivo(arq, "DES_STATUS", aux, sizeof aux) != 1) return 0;
        if (strcmp(aux, "PAGA") == 0)
            d->paga = 1;
        else if (strcmp(aux, "PENDENTE") == 0)
            d->paga = 0;
        else
            return 0;
        if (!lerDataArquivo(arq, "DES_DATA_PAGAMENTO", &d->dataPagamento)) return 0;
        if (d->paga == 1 && (!dataValida(d->dataPagamento) || d->dataPagamento.ano > 9999)) return 0;
        if (!lerInteiroArquivo(arq, "DES_INDICE_REGISTRO", &d->indiceRegistroRelatorio)) return 0;
        if (d->indiceRegistroRelatorio < -1 || d->indiceRegistroRelatorio >= u->qtdRegistros)
            d->indiceRegistroRelatorio = -1;
        if (!lerInteiroArquivo(arq, "DES_FIXA", &d->fixa) || (d->fixa != 0 && d->fixa != 1)) return 0;
        if (!lerInteiroArquivo(arq, "DES_INTERVALO_DIAS", &d->intervaloDias) || d->intervaloDias < 0) return 0;
        if (!lerInteiroArquivo(arq, "DES_INTERVALO_MESES", &d->intervaloMeses) || d->intervaloMeses < 0) return 0;
        if (!lerDataArquivo(arq, "DES_PROXIMO_VENCIMENTO", &d->proximoVencimento)) return 0;
        if (!dataValida(d->proximoVencimento) || d->proximoVencimento.ano > 9999) return 0;
    }
    u->qtdDespesas = qtd;

    if (!lerInteiroArquivo(arq, "FIM_USUARIO", &i)) return 0;
    return 1;
}

int carregarUsuariosArquivo(const char nomeArquivo[], Usuario lista[], int *quantidade)
{
    FILE *arq;
    char valor[64];
    char extra;
    int estado;
    int versao;
    int total;
    int i;
    int fim;

    *quantidade = 0;
    arq = fopen(nomeArquivo, "r");
    if (arq == NULL)
        return CARREGAR_SEM_ARQUIVO;

    estado = lerCampoArquivo(arq, "VERSAO", valor, sizeof valor);
    if (estado == -1) {
        fclose(arq);
        return CARREGAR_VAZIO;
    }
    if (estado != 1 || sscanf(valor, " %d %c", &versao, &extra) != 1 ||
        versao != VERSAO_ARQUIVO) {
        fclose(arq);
        return CARREGAR_ERRO;
    }

    if (!lerInteiroArquivo(arq, "QTD_USUARIOS", &total) ||
        total < 0 || total > MAX_USUARIOS) {
        fclose(arq);
        return CARREGAR_ERRO;
    }

    for (i = 0; i < total; i++) {
        if (!carregarUsuarioArquivo(arq, &lista[i])) {
            fclose(arq);
            return CARREGAR_ERRO;
        }
        *quantidade = i + 1;
    }

    if (!lerInteiroArquivo(arq, "FIM_ARQUIVO", &fim) || fim != 1) {
        fclose(arq);
        return CARREGAR_ERRO;
    }

    fclose(arq);
    if (total == 0)
        return CARREGAR_VAZIO;
    return CARREGAR_OK;
}

void carregarDadosAoIniciar(void)
{
    int estado;
    int renomeado;

    estado = carregarUsuariosArquivo(ARQUIVO_DADOS, usuarios, &qtdUsuarios);

    if (estado == CARREGAR_OK) {
        limparTela();
        cabecalho("BEM-VINDO DE VOLTA!", "", NULL);
        printf("  Seus dados foram carregados com sucesso.\n");
        printf("  Pessoas cadastradas: %d\n", qtdUsuarios);
        pausa();
    } else if (estado == CARREGAR_ERRO) {
        remove(ARQUIVO_DANIFICADO);
        renomeado = (rename(ARQUIVO_DADOS, ARQUIVO_DANIFICADO) == 0);
        limparTela();
        cabecalho("ATENCAO", "", NULL);
        printf("  O arquivo de dados (%s) parece danificado.\n", ARQUIVO_DADOS);
        if (qtdUsuarios > 0)
            printf("  Conseguimos recuperar %d pessoa(s) salva(s) antes do erro.\n",
                   qtdUsuarios);
        else
            printf("  Nao foi possivel recuperar os cadastros salvos.\n");
        if (renomeado)
            printf("  Uma copia foi guardada com o nome: %s\n", ARQUIVO_DANIFICADO);
        pausa();
    }
    /* Em CARREGAR_SEM_ARQUIVO ou CARREGAR_VAZIO nao exibe aviso:
       a tela BEM-VINDO da main() ja orienta o primeiro cadastro. */
}

int salvarDadosComAviso(void)
{
    printf("\n");
    if (salvarUsuariosArquivo(ARQUIVO_DADOS, usuarios, qtdUsuarios)) {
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

/* ================================================================== */
/* MENUS                                                               */
/* ================================================================== */
void menuInvestimentos(int idx)
{
    int n = 6;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Cadastrar investimento");
        opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Exibir investimentos detalhados");
        opcoes[2].codigo = 3; strcpy(opcoes[2].nome, "Calcular rendimentos");
        opcoes[3].codigo = 4; strcpy(opcoes[3].nome, "Evolucao do investimento no tempo");
        opcoes[4].codigo = 5; strcpy(opcoes[4].nome, "Remover / sacar investimento");
        opcoes[5].codigo = 0; strcpy(opcoes[5].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "GERENCIAMENTO DE INVESTIMENTOS", "", NULL, n);
        if (escolha == 1) {
            cadastrarInvestimento(&usuarios[idx]);
            pausa();
        } else if (escolha == 2) {
            exibirInvestimentos(&usuarios[idx]);
            pausa();
        } else if (escolha == 3) {
            calcularRendimentos(&usuarios[idx]);
            pausa();
        } else if (escolha == 4) {
            evolucaoInvestimento(&usuarios[idx]);
            pausa();
        } else if (escolha == 5) {
            sacarInvestimento(&usuarios[idx]);
            pausa();
        }
    } while (escolha != 0);
}

void menuDespesas(int idx)
{
    int n = 8;
    int escolha;
    Data hoje;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Cadastrar movimentacao");
        opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Exibir movimentacoes");
        opcoes[2].codigo = 3; strcpy(opcoes[2].nome, "Cadastrar despesa com vencimento");
        opcoes[3].codigo = 4; strcpy(opcoes[3].nome, "Cadastrar despesa fixa (ex: conta de luz)");
        opcoes[4].codigo = 5; strcpy(opcoes[4].nome, "Listar despesas com prazo");
        opcoes[5].codigo = 6; strcpy(opcoes[5].nome, "Registrar pagamento de despesa");
        opcoes[6].codigo = 7; strcpy(opcoes[6].nome, "Avisos de vencimento");
        opcoes[7].codigo = 0; strcpy(opcoes[7].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "GERENCIAMENTO DE DESPESAS", "", NULL, n);
        if (escolha == 1) {
            cadastrarMovimentacao(&usuarios[idx]);
            pausa();
        } else if (escolha == 2) {
            exibirMovimentacoes(&usuarios[idx]);
            pausa();
        } else if (escolha == 3) {
            cadastrarDespesa(&usuarios[idx]);
            pausa();
        } else if (escolha == 4) {
            cadastrarDespesaFixa(&usuarios[idx]);
            pausa();
        } else if (escolha == 5) {
            exibirDespesas(&usuarios[idx]);
            pausa();
        } else if (escolha == 6) {
            pagarDespesa(&usuarios[idx]);
            pausa();
        } else if (escolha == 7) {
            if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
                exibirAvisos(&usuarios[idx], hoje);
            else
                printf("\nNao foi possivel obter a data local atual.\n");
            pausa();
        }
    } while (escolha != 0);
}

void menuRelatorio(int idx)
{
    int n = 3;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Resumo bancario");
        opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Relatorio completo em texto");
        opcoes[2].codigo = 0; strcpy(opcoes[2].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "RELATORIO BANCARIO", "", NULL, n);
        if (escolha == 1) {
            resumoBancario(&usuarios[idx]);
            pausa();
        } else if (escolha == 2) {
            gerarRelatorioTexto(&usuarios[idx]);
            pausa();
        }
    } while (escolha != 0);
}

/* Area do usuario: so e aberta depois de um login correto */
void areaUsuario(int idx)
{
    int n = 4;
    int escolha;
    char titulo[TAM_TEXTO + 30];
    size_t livre;
    Data hoje;
    struct MenuOpcao opcoes[10];

    strcpy(titulo, "AREA DO USUARIO - ");
    livre = sizeof titulo - strlen(titulo) - 1;
    strncat(titulo, usuarios[idx].nome, livre);

    if (usuarios[idx].qtdDespesas > 0) {
        limparTela();
        cabecalho("AVISOS DE DESPESAS", "", NULL);
        if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
            exibirAvisos(&usuarios[idx], hoje);
        else
            printf("Nao foi possivel obter a data local atual.\n");
        pausa();
    }

    do {
        opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Gerenciar investimentos");
        opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Gerenciar despesas");
        opcoes[2].codigo = 3; strcpy(opcoes[2].nome, "Relatorio bancario");
        opcoes[3].codigo = 0; strcpy(opcoes[3].nome, "Sair da conta (deslogar)");

        escolha = escolherOpcao(opcoes, titulo, "", &usuarios[idx].conta, n);
        if (escolha == 1) {
            menuInvestimentos(idx);
        } else if (escolha == 2) {
            menuDespesas(idx);
        } else if (escolha == 3) {
            menuRelatorio(idx);
        }
    } while (escolha != 0);

    printf("\nSaindo da conta de %s...\n", usuarios[idx].nome);
    pausa();
}

/* Configuracoes de usuarios (cadastrar / remover) */
void menuConfigUsuarios(void)
{
    int n = 3;
    int escolha;
    struct MenuOpcao opcoes[10];

    do {
        opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Cadastrar usuario");
        opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Remover usuario");
        opcoes[2].codigo = 0; strcpy(opcoes[2].nome, "Voltar");

        escolha = escolherOpcao(opcoes, "CONFIGURACOES DE USUARIOS", "", NULL, n);
        if (escolha == 1) {
            cadastrarUsuario();
            pausa();
        } else if (escolha == 2) {
            removerUsuario();
            pausa();
            if (qtdUsuarios == 0)
                escolha = 0; /* sem usuarios: volta para a tela inicial */
        }
    } while (escolha != 0);
}

/* ================================================================== */
/* PROGRAMA PRINCIPAL: tela inicial (login ou cadastro)                */
/* ================================================================== */
int main(void)
{
    int opcaoInicial;
    int idx;
    struct MenuOpcao opcoes[10];

    carregarDadosAoIniciar();

    do {
        if (qtdUsuarios == 0) {
            opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Criar meu primeiro usuario");
            opcoes[1].codigo = 0; strcpy(opcoes[1].nome, "Sair do programa");

            opcaoInicial = escolherOpcao(opcoes, "BEM-VINDO",
                                         "Ainda nao ha ninguem cadastrado. Vamos comecar?",
                                         NULL, 2);
            if (opcaoInicial == 1) {
                cadastrarUsuario();
                pausa();
            }
        } else {
            opcoes[0].codigo = 1; strcpy(opcoes[0].nome, "Entrar na minha conta");
            opcoes[1].codigo = 2; strcpy(opcoes[1].nome, "Cadastrar ou remover pessoas");
            opcoes[2].codigo = 3; strcpy(opcoes[2].nome, "Salvar meus dados agora");
            opcoes[3].codigo = 0; strcpy(opcoes[3].nome, "Sair do programa");

            opcaoInicial = escolherOpcao(opcoes, "TELA INICIAL",
                                         "Digite o numero da opcao e aperte ENTER",
                                         NULL, 4);
            if (opcaoInicial == 1) {
                idx = fazerLogin();
                if (idx != -1)
                    areaUsuario(idx);   /* area do usuario separada do login */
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
