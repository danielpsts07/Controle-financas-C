/*
 * SISTEMA DE GESTAO FINANCEIRA - VERSAO INTEGRADA
 * Programacao Estruturada - UNEB Campus II
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#define MAX_USUARIOS 10
#define MAX_REGISTROS 50
#define MAX_DESPESAS MAX_REGISTROS
#define MAX_INVESTIMENTOS 30
#define MAX_HISTORICOS 50
#define TAM_TEXTO 100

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

/* Dados do sistema (globais, para as funcoes e menus compartilharem) */
Usuario usuarios[MAX_USUARIOS];
int qtdUsuarios = 0;

/* ================================================================== */
/* MENU: estrutura e funcoes de apoio                                  */
/* ================================================================== */
struct MenuOpcao {
    int codigo;      /* numero que o usuario digita */
    char nome[60];   /* texto mostrado na tela */
};

struct MenuOpcao opcoesMenu[10];

int lerInt(char msg[])
{
    char buf[64];
    int i, inicio, fim, valido;

    for (;;) {
        printf("%s", msg);
        if (fgets(buf, sizeof buf, stdin) == NULL) return 0;
        buf[strcspn(buf, "\r\n")] = '\0';

        inicio = 0;
        fim = (int)strlen(buf);
        while (inicio < fim && isspace(buf[inicio]))
            inicio++;
        while (fim > inicio && isspace(buf[fim - 1]))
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
                    if (!isdigit(buf[i]))
                        valido = 0;
                    i++;
                }
            }
        }

        if (valido)
            return atoi(buf);

        printf("Entrada invalida. Digite apenas numeros.\n");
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

Data calcularProximoVencimento(Data base, Despesa d)
{
    if (d.intervaloMeses > 0)
        return adicionarMesesData(base, d.intervaloMeses);
    if (d.intervaloDias > 0)
        return somarDiasData(base, d.intervaloDias);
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
            while (inicio < fim && isspace(destino[inicio]))
                inicio++;
            while (fim > inicio && isspace(destino[fim - 1]))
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
        if (i != 2 && i != 5 && !isdigit(texto[i]))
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

double lerValorPositivo(char prompt[])
{
    char entrada[64];
    int estado;
    int i, inicio, fim;
    int pontos, temDigito, valido;
    double valor;

    for (;;) {
        estado = lerLinha(prompt, entrada, sizeof entrada);
        if (estado == 0) return -1.0;

        if (estado < 0) {
            printf("Valor invalido. Informe um numero positivo.\n");
        } else {
            inicio = 0;
            fim = (int)strlen(entrada);
            while (inicio < fim && isspace(entrada[inicio]))
                inicio++;
            while (fim > inicio && isspace(entrada[fim - 1]))
                fim--;

            pontos = 0;
            temDigito = 0;
            valido = 1;

            for (i = inicio; i < fim; i++) {
                if (entrada[i] == ',')
                    entrada[i] = '.';

                if (entrada[i] == '.') {
                    pontos++;
                    if (pontos > 1)
                        valido = 0;
                } else if (isdigit(entrada[i])) {
                    temDigito = 1;
                } else {
                    valido = 0;
                }
            }

            if (valido && temDigito) {
                valor = atof(entrada);
                if (valor > 0.0)
                    return valor;
            }

            printf("Valor invalido. Informe um numero positivo.\n");
        }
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
    printf("\nPressione ENTER para continuar...");
    getchar();
}

void cabecalho(char titulo[], char subtitulo[], int idxConta)
{
    printf("==========================================\n");
    printf("   SISTEMA DE GESTAO FINANCEIRA\n");
    printf("==========================================\n");
    printf("  %s\n", titulo);
    if (idxConta >= 0) {
        printf("  Conta %s: %d | Ag: %d\n",
               usuarios[idxConta].conta.tipo,
               usuarios[idxConta].conta.numeroConta,
               usuarios[idxConta].conta.agencia);
    } else if (subtitulo[0] != '\0') {
        printf("  %s\n", subtitulo);
    }
    printf("------------------------------------------\n");
}

/* Confere se o codigo digitado existe no vetor de opcoes */
int opcaoExiste(int n, int escolha)
{
    int i;
    for (i = 0; i < n; i++)
        if (opcoesMenu[i].codigo == escolha)
            return 1;
    return 0;
}

/* Mostra as opcoes com laco e repete a leitura ate a escolha ser valida */
int escolherOpcao(char titulo[], char subtitulo[], int idxConta, int n)
{
    int i, escolha;

    for (;;) {
        limparTela();
        cabecalho(titulo, subtitulo, idxConta);
        for (i = 0; i < n; i++)
            printf("  [%d] %s\n", opcoesMenu[i].codigo, opcoesMenu[i].nome);
        printf("------------------------------------------\n");

        escolha = lerInt("Escolha uma opcao: ");
        if (opcaoExiste(n, escolha))
            return escolha;

        printf("Opcao invalida! Tente novamente.\n");
        pausa();
    }
}

/* ================================================================== */
/* USUARIOS (cadastro usuario)                                         */
/* ================================================================== */

/* Cadastra um usuario. Serve tanto para o primeiro usuario quanto para os
   seguintes (as checagens de nome/conta repetidos so atuam se ja houver
   usuarios cadastrados). */
void cadastrarUsuario(void)
{
    int i, k;
    char entrada[64];
    int nomeRepetido;
    int contaRepetida;
    int senhaValida;
    int opcaoTipo;
    int primeiro = (qtdUsuarios == 0);

    if (qtdUsuarios >= MAX_USUARIOS) {
        printf("\nLimite maximo de usuarios atingido!\n");
        return;
    }

    do {
        nomeRepetido = 0;
        printf("\nNome de usuario: ");
        fgets(usuarios[qtdUsuarios].nome, TAM_TEXTO, stdin);
        usuarios[qtdUsuarios].nome[
            strcspn(usuarios[qtdUsuarios].nome, "\n")
        ] = '\0';

        if (strlen(usuarios[qtdUsuarios].nome) == 0) {
            printf("Erro: O nome nao pode ser vazio!\n");
            nomeRepetido = 1;
        } else {
            for (i = 0; i < qtdUsuarios; i++) {
                if (strcmp(usuarios[i].nome,
                           usuarios[qtdUsuarios].nome) == 0) {
                    printf("Erro: Nome de usuario ja existe!\n");
                    nomeRepetido = 1;
                    break;
                }
            }
        }
    } while (nomeRepetido == 1);

    printf("Quantidade de dinheiro total inicial (ex: 1000, 0 ou -50): R$ ");
    fgets(entrada, sizeof(entrada), stdin);
    for (k = 0; entrada[k] != '\0'; k++) {
        if (entrada[k] == ',') entrada[k] = '.';
    }
    usuarios[qtdUsuarios].conta.dinheiroInicial = atof(entrada);

    do {
        printf("Numero da agencia: ");
        fgets(entrada, sizeof(entrada), stdin);
        usuarios[qtdUsuarios].conta.agencia = atoi(entrada);
        if (usuarios[qtdUsuarios].conta.agencia <= 0) {
            printf("Erro: Informe uma agencia maior que zero!\n");
        }
    } while (usuarios[qtdUsuarios].conta.agencia <= 0);

    do {
        contaRepetida = 0;
        printf("Numero da conta bancaria: ");
        fgets(entrada, sizeof(entrada), stdin);
        usuarios[qtdUsuarios].conta.numeroConta = atoi(entrada);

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

    do {
        printf("\nTipo de Conta Bancaria:\n");
        printf("1 - Conta Corrente\n");
        printf("2 - Conta Poupanca\n");
        printf("3 - Conta Salario\n");
        printf("Opcao: ");
        fgets(entrada, sizeof(entrada), stdin);
        opcaoTipo = atoi(entrada);

        if (opcaoTipo == 1) {
            strcpy(usuarios[qtdUsuarios].conta.tipo, "Corrente");
        } else if (opcaoTipo == 2) {
            strcpy(usuarios[qtdUsuarios].conta.tipo, "Poupanca");
        } else if (opcaoTipo == 3) {
            strcpy(usuarios[qtdUsuarios].conta.tipo, "Salario");
        } else {
            printf("Erro: Opcao invalida! Escolha 1, 2 ou 3.\n");
        }
    } while (opcaoTipo < 1 || opcaoTipo > 3);

    do {
        int temEspaco = 0;
        int qtdCaracteres = 0;
        senhaValida = 1;

        printf("Crie uma senha (minimo 4 caracteres, sem espacos): ");
        fgets(usuarios[qtdUsuarios].senha, 30, stdin);
        usuarios[qtdUsuarios].senha[
            strcspn(usuarios[qtdUsuarios].senha, "\n")
        ] = '\0';

        for (i = 0; usuarios[qtdUsuarios].senha[i] != '\0'; i++) {
            if (usuarios[qtdUsuarios].senha[i] == ' ') {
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
    char entrada[64];
    int idxRemover;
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
    printf("\nEscolha o usuario que deseja remover: ");
    fgets(entrada, sizeof(entrada), stdin);
    idxRemover = atoi(entrada) - 1;

    if (idxRemover >= 0 && idxRemover < qtdUsuarios) {
        printf("Digite a senha do usuario '%s' para confirmar a remocao: ",
               usuarios[idxRemover].nome);
        fgets(senhaConfirmacao, 30, stdin);
        senhaConfirmacao[strcspn(senhaConfirmacao, "\n")] = '\0';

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
    char entrada[64];
    int idxLogin;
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
    printf("\nUsuario: ");
    fgets(entrada, sizeof(entrada), stdin);
    idxLogin = atoi(entrada) - 1;

    if (idxLogin >= 0 && idxLogin < qtdUsuarios) {
        printf("Digite a senha de '%s': ", usuarios[idxLogin].nome);
        fgets(senhaTentativa, 30, stdin);
        senhaTentativa[strcspn(senhaTentativa, "\n")] = '\0';

        if (strcmp(usuarios[idxLogin].senha, senhaTentativa) == 0) {
            printf("\nLogin realizado com sucesso! Bem-vindo(a), %s.\n",
                   usuarios[idxLogin].nome);
            return idxLogin;
        } else {
            printf("\nErro: Senha incorreta!\n");
        }
    } else if (idxLogin != -1) {
        printf("\nUsuario invalido!\n");
    }
    return -1;
}

/* ================================================================== */
/* MOVIMENTACOES / DESPESAS                                            */
/* ================================================================== */
void cadastrarMovimentacao(int idx)
{
    int k, t;
    char entrada[64];
    int pos;

    if (usuarios[idx].qtdRegistros < MAX_REGISTROS) {
        pos = usuarios[idx].qtdRegistros;

        printf("\nDescricao: ");
        fgets(usuarios[idx].registros[pos].descricao, TAM_TEXTO, stdin);
        usuarios[idx].registros[pos].descricao[
            strcspn(usuarios[idx].registros[pos].descricao, "\n")
        ] = '\0';

        printf("Tipo (Entrada ou Saida): ");
        fgets(usuarios[idx].registros[pos].tipo, 20, stdin);
        usuarios[idx].registros[pos].tipo[
            strcspn(usuarios[idx].registros[pos].tipo, "\n")
        ] = '\0';

        t = (int)strlen(usuarios[idx].registros[pos].tipo);
        while (t > 0 && usuarios[idx].registros[pos].tipo[t - 1] == ' ') {
            usuarios[idx].registros[pos].tipo[t - 1] = '\0';
            t--;
        }

        for (k = 0; usuarios[idx].registros[pos].tipo[k] != '\0'; k++) {
            if (usuarios[idx].registros[pos].tipo[k] >= 'A' &&
                usuarios[idx].registros[pos].tipo[k] <= 'Z') {
                usuarios[idx].registros[pos].tipo[k] += 32;
            }
        }

        printf("Status (Pago, Pendente etc.): ");
        fgets(usuarios[idx].registros[pos].status, 30, stdin);
        usuarios[idx].registros[pos].status[
            strcspn(usuarios[idx].registros[pos].status, "\n")
        ] = '\0';

        printf("Valor: R$ ");
        fgets(entrada, sizeof(entrada), stdin);
        for (k = 0; entrada[k] != '\0'; k++) {
            if (entrada[k] == ',') entrada[k] = '.';
        }
        usuarios[idx].registros[pos].valor = atof(entrada);

        usuarios[idx].qtdRegistros++;

        printf("\nMovimentacao cadastrada!\n");

    } else {
        printf("\nLimite de registros atingido!\n");
    }
}

void exibirMovimentacoes(int idx)
{
    int i;
    if (usuarios[idx].qtdRegistros == 0) {
        printf("\nNenhuma movimentacao cadastrada.\n");
    } else {
        printf("\n===== MOVIMENTACOES DE %s =====\n", usuarios[idx].nome);

        for (i = 0; i < usuarios[idx].qtdRegistros; i++) {
            printf("\nRegistro %d\n", i + 1);
            printf("Descricao: %s\n", usuarios[idx].registros[i].descricao);
            printf("Tipo: %s\n", usuarios[idx].registros[i].tipo);
            printf("Status: %s\n", usuarios[idx].registros[i].status);
            printf("Valor: R$ %.2f\n", usuarios[idx].registros[i].valor);
        }
    }
}

void atualizarDespesasFixas(int idx, Data hoje)
{
    int i;
    int novoReg;
    Despesa *d;

    if (!dataValida(hoje)) return;

    for (i = 0; i < usuarios[idx].qtdDespesas; i++) {
        d = &usuarios[idx].despesas[i];
        if (d->fixa && d->paga && compararDatas(hoje, d->prazoPagamento) > 0) {
            d->prazoPagamento = d->proximoVencimento;
            d->proximoVencimento = calcularProximoVencimento(d->prazoPagamento, *d);
            d->paga = 0;
            d->dataPagamento.dia = 0;
            d->dataPagamento.mes = 0;
            d->dataPagamento.ano = 0;

            if (usuarios[idx].qtdRegistros < MAX_REGISTROS) {
                novoReg = usuarios[idx].qtdRegistros;
                d->indiceRegistroRelatorio = novoReg;
                strcpy(usuarios[idx].registros[novoReg].descricao, d->descricao);
                strcpy(usuarios[idx].registros[novoReg].tipo, "saida");
                strcpy(usuarios[idx].registros[novoReg].status, "Pendente");
                usuarios[idx].registros[novoReg].valor = d->valor;
                usuarios[idx].qtdRegistros++;
            } else {
                d->indiceRegistroRelatorio = -1;
            }
        }
    }
}

void cadastrarDespesaComTipo(int idx, int fixa)
{
    Despesa nova;
    int indiceRegistro;
    int ehMensal;
    int unidade;
    int intervalo;
    double valorLido;

    if (usuarios[idx].qtdDespesas >= MAX_DESPESAS ||
        usuarios[idx].qtdRegistros >= MAX_REGISTROS) {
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
                if (intervalo <= 0)
                    printf("O intervalo deve ser maior que zero.\n");
            } while (intervalo <= 0);

            if (unidade == 1)
                nova.intervaloDias = intervalo;
            else
                nova.intervaloMeses = intervalo;
        }
        nova.proximoVencimento = calcularProximoVencimento(nova.prazoPagamento, nova);
    } else {
        nova.proximoVencimento = nova.prazoPagamento;
    }

    nova.id = usuarios[idx].qtdDespesas + 1;
    nova.paga = 0;
    indiceRegistro = usuarios[idx].qtdRegistros;
    nova.indiceRegistroRelatorio = indiceRegistro;

    usuarios[idx].despesas[usuarios[idx].qtdDespesas] = nova;
    strcpy(usuarios[idx].registros[indiceRegistro].descricao, nova.descricao);
    strcpy(usuarios[idx].registros[indiceRegistro].tipo, "saida");
    strcpy(usuarios[idx].registros[indiceRegistro].status, "Pendente");
    usuarios[idx].registros[indiceRegistro].valor = nova.valor;

    usuarios[idx].qtdDespesas++;
    usuarios[idx].qtdRegistros++;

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

void cadastrarDespesa(int idx)
{
    cadastrarDespesaComTipo(idx, 0);
}

void cadastrarDespesaFixa(int idx)
{
    cadastrarDespesaComTipo(idx, 1);
}

void exibirDespesas(int idx)
{
    int i;
    Data hoje;
    Despesa d;

    if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
        atualizarDespesasFixas(idx, hoje);

    if (usuarios[idx].qtdDespesas == 0) {
        printf("\nNenhuma despesa com vencimento cadastrada.\n");
        return;
    }

    printf("\n===== DESPESAS DE %s =====\n", usuarios[idx].nome);
    for (i = 0; i < usuarios[idx].qtdDespesas; i++) {
        d = usuarios[idx].despesas[i];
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

void exibirAvisos(int idx, Data hoje)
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

    atualizarDespesasFixas(idx, hoje);

    encontrou = 0;
    serialHoje = diaSerial(hoje);
    printf("\n===== AVISOS DE VENCIMENTO =====\n");
    for (i = 0; i < usuarios[idx].qtdDespesas; i++) {
        if (usuarios[idx].despesas[i].paga == 0) {
            comparacao = compararDatas(usuarios[idx].despesas[i].prazoPagamento, hoje);
            diferenca = diaSerial(usuarios[idx].despesas[i].prazoPagamento) - serialHoje;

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
                       usuarios[idx].despesas[i].id,
                       usuarios[idx].despesas[i].descricao,
                       usuarios[idx].despesas[i].valor,
                       usuarios[idx].despesas[i].prazoPagamento.dia,
                       usuarios[idx].despesas[i].prazoPagamento.mes,
                       usuarios[idx].despesas[i].prazoPagamento.ano);
            }
        }
    }

    if (!encontrou)
        printf("Nenhuma despesa pendente vence nos proximos sete dias.\n");
}

void pagarDespesa(int idx)
{
    int id;
    int indice;
    int indiceRegistro;
    Data dataPagamento;

    if (usuarios[idx].qtdDespesas == 0) {
        printf("\nNenhuma despesa cadastrada para pagar.\n");
        return;
    }

    exibirDespesas(idx);
    id = lerInt("\nID da despesa a pagar (0 para cancelar): ");
    if (id == 0) return;
    if (id < 1 || id > usuarios[idx].qtdDespesas) {
        printf("\nID de despesa invalido.\n");
        return;
    }

    indice = id - 1;
    if (usuarios[idx].despesas[indice].paga) {
        printf("\nEssa despesa ja foi paga em %02d/%02d/%04d.\n",
               usuarios[idx].despesas[indice].dataPagamento.dia,
               usuarios[idx].despesas[indice].dataPagamento.mes,
               usuarios[idx].despesas[indice].dataPagamento.ano);
        if (usuarios[idx].despesas[indice].fixa) {
            printf("Proximo pagamento: %02d/%02d/%04d.\n",
                   usuarios[idx].despesas[indice].proximoVencimento.dia,
                   usuarios[idx].despesas[indice].proximoVencimento.mes,
                   usuarios[idx].despesas[indice].proximoVencimento.ano);
        }
        return;
    }

    if (!lerDataObrigatoria("Data do pagamento (DD/MM/AAAA): ",
                            &dataPagamento.dia,
                            &dataPagamento.mes,
                            &dataPagamento.ano)) {
        return;
    }

    usuarios[idx].despesas[indice].dataPagamento = dataPagamento;
    usuarios[idx].despesas[indice].paga = 1;
    if (usuarios[idx].despesas[indice].fixa) {
        usuarios[idx].despesas[indice].proximoVencimento =
            calcularProximoVencimento(usuarios[idx].despesas[indice].prazoPagamento,
                                      usuarios[idx].despesas[indice]);
    }

    indiceRegistro = usuarios[idx].despesas[indice].indiceRegistroRelatorio;
    if (indiceRegistro >= 0 && indiceRegistro < usuarios[idx].qtdRegistros)
        strcpy(usuarios[idx].registros[indiceRegistro].status, "Pago");

    printf("\nDespesa \"%s\" marcada como [PAGO] em %02d/%02d/%04d.\n",
           usuarios[idx].despesas[indice].descricao,
           dataPagamento.dia,
           dataPagamento.mes,
           dataPagamento.ano);
    if (usuarios[idx].despesas[indice].fixa) {
        printf("Proximo pagamento previsto: %02d/%02d/%04d.\n",
               usuarios[idx].despesas[indice].proximoVencimento.dia,
               usuarios[idx].despesas[indice].proximoVencimento.mes,
               usuarios[idx].despesas[indice].proximoVencimento.ano);
    }
}

/* ================================================================== */
/* INVESTIMENTOS                                                       */
/* ================================================================== */
void cadastrarInvestimento(int idx)
{
    int i, k, pos;
    char entrada[64];

    if (usuarios[idx].qtdInvestimentos < MAX_INVESTIMENTOS) {
        int invalido;
        pos = usuarios[idx].qtdInvestimentos;

        do {
            invalido = 0;
            printf("\nNome do investimento: ");
            fgets(usuarios[idx].investimentos[pos].nome, TAM_TEXTO, stdin);
            usuarios[idx].investimentos[pos].nome[
                strcspn(usuarios[idx].investimentos[pos].nome, "\n")
            ] = '\0';

            if (strlen(usuarios[idx].investimentos[pos].nome) == 0) {
                printf("Erro: O nome nao pode ser vazio!\n");
                invalido = 1;
            } else {
                for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
                    if (strcmp(usuarios[idx].investimentos[i].nome,
                               usuarios[idx].investimentos[pos].nome) == 0) {
                        printf("Erro: Investimento ja cadastrado!\n");
                        invalido = 1;
                        break;
                    }
                }
            }
        } while (invalido == 1);

        do {
            printf("Tipo do investimento (ex: CDB, Tesouro, Acoes): ");
            fgets(usuarios[idx].investimentos[pos].tipo, 30, stdin);
            usuarios[idx].investimentos[pos].tipo[
                strcspn(usuarios[idx].investimentos[pos].tipo, "\n")
            ] = '\0';

            if (strlen(usuarios[idx].investimentos[pos].tipo) == 0) {
                printf("Erro: Informe o tipo do investimento!\n");
            }
        } while (strlen(usuarios[idx].investimentos[pos].tipo) == 0);

        do {
            printf("Valor inicial: R$ ");
            fgets(entrada, sizeof(entrada), stdin);
            for (k = 0; entrada[k] != '\0'; k++) {
                if (entrada[k] == ',') entrada[k] = '.';
            }
            usuarios[idx].investimentos[pos].valorInicial = atof(entrada);

            if (usuarios[idx].investimentos[pos].valorInicial <= 0) {
                printf("Erro: O valor inicial deve ser maior que zero!\n");
            }
        } while (usuarios[idx].investimentos[pos].valorInicial <= 0);

        do {
            printf("Valor atual: R$ ");
            fgets(entrada, sizeof(entrada), stdin);
            for (k = 0; entrada[k] != '\0'; k++) {
                if (entrada[k] == ',') entrada[k] = '.';
            }
            usuarios[idx].investimentos[pos].valorAtual = atof(entrada);

            if (usuarios[idx].investimentos[pos].valorAtual < 0) {
                printf("Erro: O valor atual nao pode ser negativo!\n");
            }
        } while (usuarios[idx].investimentos[pos].valorAtual < 0);

        usuarios[idx].investimentos[pos].rendimento = 0;
        strcpy(usuarios[idx].investimentos[pos].status, "Ativo");

        usuarios[idx].qtdInvestimentos++;

        printf("\nInvestimento cadastrado!\n");

    } else {
        printf("\nLimite de investimentos atingido!\n");
    }
}

void calcularRendimentos(int idx)
{
    int i;
    if (usuarios[idx].qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== RENDIMENTOS (%s) =====\n", usuarios[idx].nome);

        for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
            usuarios[idx].investimentos[i].rendimento =
                usuarios[idx].investimentos[i].valorAtual -
                usuarios[idx].investimentos[i].valorInicial;

            printf("\nInvestimento: %s\n", usuarios[idx].investimentos[i].nome);
            printf("Valor inicial: R$ %.2f\n", usuarios[idx].investimentos[i].valorInicial);
            printf("Valor atual: R$ %.2f\n", usuarios[idx].investimentos[i].valorAtual);
            printf("Rendimento: R$ %.2f\n", usuarios[idx].investimentos[i].rendimento);
        }
    }
}

void exibirInvestimentos(int idx)
{
    int i;
    if (usuarios[idx].qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        printf("\n===== EXIBIR INVESTIMENTOS (%s) =====\n", usuarios[idx].nome);
        for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
            usuarios[idx].investimentos[i].rendimento =
                usuarios[idx].investimentos[i].valorAtual -
                usuarios[idx].investimentos[i].valorInicial;

            printf("\nInvestimento %d\n", i + 1);
            printf("Nome: %s\n", usuarios[idx].investimentos[i].nome);
            printf("Tipo: %s\n", usuarios[idx].investimentos[i].tipo);
            printf("Status: %s\n", usuarios[idx].investimentos[i].status);
            printf("Valor Inicial: R$ %.2f\n", usuarios[idx].investimentos[i].valorInicial);
            printf("Valor Atual: R$ %.2f\n", usuarios[idx].investimentos[i].valorAtual);
            printf("Rendimento: R$ %.2f\n", usuarios[idx].investimentos[i].rendimento);
        }
    }
}

void evolucaoInvestimento(int idx)
{
    int i, k;
    double somaEvolucao;
    char entrada[64];

    if (usuarios[idx].qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else if (usuarios[idx].qtdHistoricos >= MAX_HISTORICOS) {
        printf("\nLimite de registros de historico atingido!\n");
    } else {
        int idxInv;
        int posHist;
        double taxa;

        printf("\n===== ACAO DO INVESTIMENTO NO TEMPO =====\n");
        for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
            printf("%d - %s | Tipo: %s | Valor Atual: R$ %.2f | Status: %s\n",
                   i + 1,
                   usuarios[idx].investimentos[i].nome,
                   usuarios[idx].investimentos[i].tipo,
                   usuarios[idx].investimentos[i].valorAtual,
                   usuarios[idx].investimentos[i].status);
        }

        printf("\nEscolha o investimento (1 a %d): ", usuarios[idx].qtdInvestimentos);
        fgets(entrada, sizeof(entrada), stdin);
        idxInv = atoi(entrada) - 1;

        if (idxInv >= 0 && idxInv < usuarios[idx].qtdInvestimentos) {
            posHist = usuarios[idx].qtdHistoricos;

            do {
                printf("Dia da atualizacao (1 a 31): ");
                fgets(entrada, sizeof(entrada), stdin);
                usuarios[idx].historicos[posHist].periodo.dia = atoi(entrada);
            } while (usuarios[idx].historicos[posHist].periodo.dia < 1 ||
                     usuarios[idx].historicos[posHist].periodo.dia > 31);

            do {
                printf("Mes da atualizacao (1 a 12): ");
                fgets(entrada, sizeof(entrada), stdin);
                usuarios[idx].historicos[posHist].periodo.mes = atoi(entrada);
            } while (usuarios[idx].historicos[posHist].periodo.mes < 1 ||
                     usuarios[idx].historicos[posHist].periodo.mes > 12);

            do {
                printf("Ano da atualizacao (ex: 2026): ");
                fgets(entrada, sizeof(entrada), stdin);
                usuarios[idx].historicos[posHist].periodo.ano = atoi(entrada);
            } while (usuarios[idx].historicos[posHist].periodo.ano < 1900);

            printf("Taxa de variacao no periodo (em %%): ");
            fgets(entrada, sizeof(entrada), stdin);
            for (k = 0; entrada[k] != '\0'; k++) {
                if (entrada[k] == ',') entrada[k] = '.';
            }
            taxa = atof(entrada);

            strcpy(usuarios[idx].historicos[posHist].nomeInvestimento,
                   usuarios[idx].investimentos[idxInv].nome);
            usuarios[idx].historicos[posHist].valorAnterior =
                usuarios[idx].investimentos[idxInv].valorAtual;
            usuarios[idx].historicos[posHist].evolucao =
                usuarios[idx].investimentos[idxInv].valorAtual * (taxa / 100.0);
            usuarios[idx].historicos[posHist].valorAtualizado =
                usuarios[idx].historicos[posHist].valorAnterior +
                usuarios[idx].historicos[posHist].evolucao;

            usuarios[idx].investimentos[idxInv].valorAtual =
                usuarios[idx].historicos[posHist].valorAtualizado;
            usuarios[idx].investimentos[idxInv].rendimento =
                usuarios[idx].investimentos[idxInv].valorAtual -
                usuarios[idx].investimentos[idxInv].valorInicial;

            usuarios[idx].qtdHistoricos++;

            printf("\n--- HISTORICO DE EVOLUCAO DOS INVESTIMENTOS ---\n");
            somaEvolucao = 0;
            for (i = 0; i < usuarios[idx].qtdHistoricos; i++) {
                printf("Data: %02d/%02d/%04d | Investimento: %s | Antes: R$ %.2f | Depois: R$ %.2f | Evolucao: R$ %.2f\n",
                       usuarios[idx].historicos[i].periodo.dia,
                       usuarios[idx].historicos[i].periodo.mes,
                       usuarios[idx].historicos[i].periodo.ano,
                       usuarios[idx].historicos[i].nomeInvestimento,
                       usuarios[idx].historicos[i].valorAnterior,
                       usuarios[idx].historicos[i].valorAtualizado,
                       usuarios[idx].historicos[i].evolucao);
                somaEvolucao = somaEvolucao + usuarios[idx].historicos[i].evolucao;
            }
            printf("Evolucao total acumulada: R$ %.2f\n", somaEvolucao);

        } else {
            printf("\nInvestimento invalido!\n");
        }
    }
}

void sacarInvestimento(int idx)
{
    int i, k;
    char entrada[64];

    if (usuarios[idx].qtdInvestimentos == 0) {
        printf("\nNenhum investimento cadastrado.\n");
    } else {
        int idxInv;
        int posReg;
        double valorSaque;

        printf("\n===== REMOVER / SACAR INVESTIMENTO =====\n");
        for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
            printf("%d - %s | Tipo: %s | Valor Atual: R$ %.2f | Status: %s\n",
                   i + 1,
                   usuarios[idx].investimentos[i].nome,
                   usuarios[idx].investimentos[i].tipo,
                   usuarios[idx].investimentos[i].valorAtual,
                   usuarios[idx].investimentos[i].status);
        }

        printf("\nEscolha o investimento para sacar (1 a %d): ", usuarios[idx].qtdInvestimentos);
        fgets(entrada, sizeof(entrada), stdin);
        idxInv = atoi(entrada) - 1;

        if (idxInv >= 0 && idxInv < usuarios[idx].qtdInvestimentos) {
            if (strcmp(usuarios[idx].investimentos[idxInv].status, "Resgatado") == 0 ||
                usuarios[idx].investimentos[idxInv].valorAtual <= 0) {
                printf("\nErro: Este investimento ja foi totalmente resgatado/removido!\n");
            } else {
                printf("Informe o valor que deseja sacar (Maximo R$ %.2f): R$ ",
                       usuarios[idx].investimentos[idxInv].valorAtual);
                fgets(entrada, sizeof(entrada), stdin);
                for (k = 0; entrada[k] != '\0'; k++) {
                    if (entrada[k] == ',') entrada[k] = '.';
                }
                valorSaque = atof(entrada);

                if (valorSaque <= 0) {
                    printf("\nErro: O valor do saque deve ser maior que zero!\n");
                } else if (valorSaque > usuarios[idx].investimentos[idxInv].valorAtual) {
                    printf("\nErro: Saldo insuficiente no investimento para esse saque!\n");
                } else {
                    usuarios[idx].investimentos[idxInv].valorAtual =
                        usuarios[idx].investimentos[idxInv].valorAtual - valorSaque;

                    if (usuarios[idx].investimentos[idxInv].valorAtual == 0) {
                        strcpy(usuarios[idx].investimentos[idxInv].status, "Resgatado");
                    } else {
                        strcpy(usuarios[idx].investimentos[idxInv].status, "Saque Parcial");
                    }

                    if (usuarios[idx].qtdRegistros < MAX_REGISTROS) {
                        posReg = usuarios[idx].qtdRegistros;
                        strcpy(usuarios[idx].registros[posReg].descricao, "Saque Investimento: ");
                        strcat(usuarios[idx].registros[posReg].descricao,
                               usuarios[idx].investimentos[idxInv].nome);
                        strcpy(usuarios[idx].registros[posReg].tipo, "entrada");
                        strcpy(usuarios[idx].registros[posReg].status, "Pago");
                        usuarios[idx].registros[posReg].valor = valorSaque;
                        usuarios[idx].qtdRegistros++;
                    }

                    printf("\nSaque de R$ %.2f realizado com sucesso!\n", valorSaque);
                    printf("Investimento: %s | Novo Valor Atual: R$ %.2f | Novo Status: %s\n",
                           usuarios[idx].investimentos[idxInv].nome,
                           usuarios[idx].investimentos[idxInv].valorAtual,
                           usuarios[idx].investimentos[idxInv].status);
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
void resumoBancario(int idx)
{
    int i;
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    for (i = 0; i < usuarios[idx].qtdRegistros; i++) {
        if (strcmp(usuarios[idx].registros[i].tipo, "entrada") == 0) {
            totalEntradas += usuarios[idx].registros[i].valor;
        } else if (strcmp(usuarios[idx].registros[i].tipo, "saida") == 0) {
            totalSaidas += usuarios[idx].registros[i].valor;
        }
    }

    saldo = usuarios[idx].conta.dinheiroInicial + totalEntradas - totalSaidas;

    printf("\n===== RESUMO BANCARIO (%s) =====\n", usuarios[idx].nome);
    printf("Dinheiro inicial da conta: R$ %.2f\n", usuarios[idx].conta.dinheiroInicial);
    printf("Total de entradas: R$ %.2f\n", totalEntradas);
    printf("Total de saidas: R$ %.2f\n", totalSaidas);
    printf("Saldo atual: R$ %.2f\n", saldo);
}

void gerarRelatorioTexto(int idx)
{
    int i;
    double totalEntradas = 0;
    double totalSaidas = 0;
    double saldo;

    printf("\n===== RELATORIO BANCARIO DO USUARIO: %s =====\n", usuarios[idx].nome);
    printf("Conta %s: %d | Agencia: %d | Dinheiro Inicial: R$ %.2f\n\n",
           usuarios[idx].conta.tipo,
           usuarios[idx].conta.numeroConta,
           usuarios[idx].conta.agencia,
           usuarios[idx].conta.dinheiroInicial);

    printf("--- MOVIMENTACOES ---\n");
    for (i = 0; i < usuarios[idx].qtdRegistros; i++) {
        printf("Descricao: %s | Tipo: %s | Status: %s | Valor: R$ %.2f\n",
               usuarios[idx].registros[i].descricao,
               usuarios[idx].registros[i].tipo,
               usuarios[idx].registros[i].status,
               usuarios[idx].registros[i].valor);
    }

    printf("\n--- INVESTIMENTOS ---\n");
    for (i = 0; i < usuarios[idx].qtdInvestimentos; i++) {
        usuarios[idx].investimentos[i].rendimento =
            usuarios[idx].investimentos[i].valorAtual -
            usuarios[idx].investimentos[i].valorInicial;

        printf("Nome: %s | Tipo: %s | Status: %s | Inicial: R$ %.2f | Atual: R$ %.2f | Rendimento: R$ %.2f\n",
               usuarios[idx].investimentos[i].nome,
               usuarios[idx].investimentos[i].tipo,
               usuarios[idx].investimentos[i].status,
               usuarios[idx].investimentos[i].valorInicial,
               usuarios[idx].investimentos[i].valorAtual,
               usuarios[idx].investimentos[i].rendimento);
    }

    for (i = 0; i < usuarios[idx].qtdRegistros; i++) {
        if (strcmp(usuarios[idx].registros[i].tipo, "entrada") == 0)
            totalEntradas += usuarios[idx].registros[i].valor;
        else if (strcmp(usuarios[idx].registros[i].tipo, "saida") == 0)
            totalSaidas += usuarios[idx].registros[i].valor;
    }
    saldo = usuarios[idx].conta.dinheiroInicial + totalEntradas - totalSaidas;

    printf("\n--- RESUMO ---\n");
    printf("Dinheiro Inicial: R$ %.2f | Entradas: R$ %.2f | Saidas: R$ %.2f | Saldo Final: R$ %.2f\n",
           usuarios[idx].conta.dinheiroInicial, totalEntradas, totalSaidas, saldo);
}

/* Relatorio geral oferecido ao sair do programa (igual ao original) */
void relatorioGeralEncerramento(void)
{
    int uIdx, i;
    char entrada[64];
    int gerarAntesDeSair;
    double totalEntradas;
    double totalSaidas;
    double saldo;

    if (qtdUsuarios <= 0)
        return;

    printf("\nDeseja gerar um relatorio geral antes de fechar? (1 - Sim / 2 - Nao): ");
    fgets(entrada, sizeof(entrada), stdin);
    gerarAntesDeSair = atoi(entrada);

    if (gerarAntesDeSair == 1) {
        printf("\n========== RELATORIO GERAL DE ENCERRAMENTO ==========\n");

        for (uIdx = 0; uIdx < qtdUsuarios; uIdx++) {
            totalEntradas = 0;
            totalSaidas = 0;

            for (i = 0; i < usuarios[uIdx].qtdRegistros; i++) {
                if (strcmp(usuarios[uIdx].registros[i].tipo, "entrada") == 0)
                    totalEntradas += usuarios[uIdx].registros[i].valor;
                else if (strcmp(usuarios[uIdx].registros[i].tipo, "saida") == 0)
                    totalSaidas += usuarios[uIdx].registros[i].valor;
            }
            saldo = usuarios[uIdx].conta.dinheiroInicial + totalEntradas - totalSaidas;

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
                    usuarios[uIdx].investimentos[i].valorAtual -
                    usuarios[uIdx].investimentos[i].valorInicial;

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
/* MENUS                                                               */
/* ================================================================== */
void menuInvestimentos(int idx)
{
    int n = 6;
    int escolha;

    do {
        opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Cadastrar investimento");
        opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Exibir investimentos detalhados");
        opcoesMenu[2].codigo = 3; strcpy(opcoesMenu[2].nome, "Calcular rendimentos");
        opcoesMenu[3].codigo = 4; strcpy(opcoesMenu[3].nome, "Evolucao do investimento no tempo");
        opcoesMenu[4].codigo = 5; strcpy(opcoesMenu[4].nome, "Remover / sacar investimento");
        opcoesMenu[5].codigo = 0; strcpy(opcoesMenu[5].nome, "Voltar");

        escolha = escolherOpcao("GERENCIAMENTO DE INVESTIMENTOS", "", -1, n);
        if (escolha == 1) {
            cadastrarInvestimento(idx);
            pausa();
        } else if (escolha == 2) {
            exibirInvestimentos(idx);
            pausa();
        } else if (escolha == 3) {
            calcularRendimentos(idx);
            pausa();
        } else if (escolha == 4) {
            evolucaoInvestimento(idx);
            pausa();
        } else if (escolha == 5) {
            sacarInvestimento(idx);
            pausa();
        }
    } while (escolha != 0);
}

void menuDespesas(int idx)
{
    int n = 8;
    int escolha;
    Data hoje;

    do {
        opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Cadastrar movimentacao");
        opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Exibir movimentacoes");
        opcoesMenu[2].codigo = 3; strcpy(opcoesMenu[2].nome, "Cadastrar despesa com vencimento");
        opcoesMenu[3].codigo = 4; strcpy(opcoesMenu[3].nome, "Cadastrar despesa fixa (ex: conta de luz)");
        opcoesMenu[4].codigo = 5; strcpy(opcoesMenu[4].nome, "Listar despesas com prazo");
        opcoesMenu[5].codigo = 6; strcpy(opcoesMenu[5].nome, "Registrar pagamento de despesa");
        opcoesMenu[6].codigo = 7; strcpy(opcoesMenu[6].nome, "Avisos de vencimento");
        opcoesMenu[7].codigo = 0; strcpy(opcoesMenu[7].nome, "Voltar");

        escolha = escolherOpcao("GERENCIAMENTO DE DESPESAS", "", -1, n);
        if (escolha == 1) {
            cadastrarMovimentacao(idx);
            pausa();
        } else if (escolha == 2) {
            exibirMovimentacoes(idx);
            pausa();
        } else if (escolha == 3) {
            cadastrarDespesa(idx);
            pausa();
        } else if (escolha == 4) {
            cadastrarDespesaFixa(idx);
            pausa();
        } else if (escolha == 5) {
            exibirDespesas(idx);
            pausa();
        } else if (escolha == 6) {
            pagarDespesa(idx);
            pausa();
        } else if (escolha == 7) {
            if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
                exibirAvisos(idx, hoje);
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

    do {
        opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Resumo bancario");
        opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Relatorio completo em texto");
        opcoesMenu[2].codigo = 0; strcpy(opcoesMenu[2].nome, "Voltar");

        escolha = escolherOpcao("RELATORIO BANCARIO", "", -1, n);
        if (escolha == 1) {
            resumoBancario(idx);
            pausa();
        } else if (escolha == 2) {
            gerarRelatorioTexto(idx);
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

    strcpy(titulo, "AREA DO USUARIO - ");
    livre = sizeof titulo - strlen(titulo) - 1;
    strncat(titulo, usuarios[idx].nome, livre);

    if (usuarios[idx].qtdDespesas > 0) {
        limparTela();
        cabecalho("AVISOS DE DESPESAS", "", -1);
        if (dataAtualLocal(&hoje.dia, &hoje.mes, &hoje.ano))
            exibirAvisos(idx, hoje);
        else
            printf("Nao foi possivel obter a data local atual.\n");
        pausa();
    }

    do {
        opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Gerenciar investimentos");
        opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Gerenciar despesas");
        opcoesMenu[2].codigo = 3; strcpy(opcoesMenu[2].nome, "Relatorio bancario");
        opcoesMenu[3].codigo = 0; strcpy(opcoesMenu[3].nome, "Sair da conta (deslogar)");

        escolha = escolherOpcao(titulo, "", idx, n);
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

    do {
        opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Cadastrar usuario");
        opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Remover usuario");
        opcoesMenu[2].codigo = 0; strcpy(opcoesMenu[2].nome, "Voltar");

        escolha = escolherOpcao("CONFIGURACOES DE USUARIOS", "", -1, n);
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

    do {
        if (qtdUsuarios == 0) {
            opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Criar primeiro usuario");
            opcoesMenu[1].codigo = 0; strcpy(opcoesMenu[1].nome, "Sair do programa");

            opcaoInicial = escolherOpcao("BEM-VINDO",
                                         "Nenhum usuario encontrado no sistema!",
                                         -1, 2);
            if (opcaoInicial == 1) {
                cadastrarUsuario();
                pausa();
            }
        } else {
            opcoesMenu[0].codigo = 1; strcpy(opcoesMenu[0].nome, "Login (escolher usuario)");
            opcoesMenu[1].codigo = 2; strcpy(opcoesMenu[1].nome, "Configuracoes de usuarios (cadastrar / remover)");
            opcoesMenu[2].codigo = 0; strcpy(opcoesMenu[2].nome, "Sair do programa");

            opcaoInicial = escolherOpcao("ABA DE USUARIOS", "", -1, 3);
            if (opcaoInicial == 1) {
                idx = fazerLogin();
                if (idx != -1)
                    areaUsuario(idx);   /* area do usuario separada do login */
                else
                    pausa();
            } else if (opcaoInicial == 2) {
                menuConfigUsuarios();
            }
        }
    } while (opcaoInicial != 0);

    relatorioGeralEncerramento();
    printf("\nEncerrando o sistema...\n");
    return 0;
}
