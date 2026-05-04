#include <stdio.h>  // Biblioteca padrao de entrada e saida (printf, scanf, arquivos)
#include <stdlib.h> // Biblioteca padrao para funcoes de sistema (system, exit)
#include <string.h> // Biblioteca para manipulacao de strings (strcpy, strlen, strstr)
#include <time.h>   // Biblioteca para pegar data/hora do sistema (usada no backup e relatorios)

// --- DEFINICOES DE CONSTANTES (MACROS) ---
// Definem os limites dos vetores estaticos para armazenar os dados em memoria RAM
#define MAX_LIVROS 200
#define MAX_USUARIOS 200
#define MAX_EMPRESTIMOS 400

// Definem os nomes dos arquivos para persistencia de dados
#define FILENAME_LIVROS "livros.txt"
#define FILENAME_USUARIOS "usuarios.txt"
#define FILENAME_EMPRESTIMOS "emprestimos.txt"
#define BACKUP_DIR "backup" // Nome da pasta de backup

// --- ESTRUTURAS DE DADOS (STRUCTS) ---

// Struct auxiliar para representar datas no formato Dia/Mes/Ano
typedef struct {
    int dia;
    int mes;
    int ano;
} Data;
// Estrutura que representa um Livro no acervo
typedef struct {
    int codigo;             // Identificador unico do livro
    char titulo[101];       // Titulo do livro (100 chars + \0)
    char autor[81];         // Nome do autor
    char editora[61];       // Nome da editora
    int ano_publicacao;     // Ano de lancamento
    int estoque;            // Quantidade de exemplares fisicos disponiveis
    int status;             // 0 = Disponivel para emprestimo, 1 = Indisponivel (Estoque 0)
    int vezes_emprestado;   // Contador para relatorio estatistico de popularidade
} Livro;
// Estrutura que representa um Usuario do sistema
typedef struct {
    int matricula;          // Identificador unico do usuario
    char nome[101];         // Nome completo
    char curso[51];         // Curso do aluno
    char telefone[16];      // Telefone de contato
    Data data_cadastro;     // Data de registro no sistema
} Usuario;
// Estrutura que representa a transacao de Emprestimo
typedef struct {
    int codigo_emp;         // Identificador unico do emprestimo (Gerado automaticamente)
    int matricula_user;     // Chave estrangeira: liga o emprestimo ao Usuario
    int codigo_livro;       // Chave estrangeira: liga o emprestimo ao Livro
    Data data_retirada;     // Data em que o livro foi retirado
    Data data_devolucao;    // Data prevista para devolucao (Retirada + 7 dias)
    int status;             // 0 = Ativo (livro com o usuario), 1 = Devolvido (finalizado)
    int renovado;           // Contador de quantas vezes o emprestimo foi renovado
} Emprestimo;

// --- VARIAVEIS GLOBAIS (BANCO DE DADOS EM MEMORIA) ---
// Vetores que armazenam todos os dados enquanto o programa esta rodando
Livro acervo[MAX_LIVROS];
Usuario usuarios[MAX_USUARIOS];
Emprestimo emprestimos[MAX_EMPRESTIMOS];

// Contadores para saber quantos itens existem cadastrados em cada vetor
int total_livros = 0;
int total_usuarios = 0;
int total_emprestimos = 0;

// --- PROTOTIPOS DAS FUNCOES ---
// Assinaturas das funcoes para que o compilador saiba que elas existem antes de serem chamadas
void carregarDados();
void salvarDados();
void backupDados();

void menuPrincipal();
void menuLivros();
void menuUsuarios();
void menuEmprestimos();

void cadastrarLivro();
void listarLivros();
int buscarIndiceLivro(int codigo);
void pesquisarLivroAvancado();

void cadastrarUsuario();
void listarUsuarios();
int buscarIndiceUsuario(int matricula);
void pesquisarUsuario();

void realizarEmprestimo();
void listarEmprestimos();
void realizarDevolucao();
void renovarEmprestimo();

void relLivrosMaisEmprestados();
void relUsuariosAtraso();

// Funcoes utilitarias (auxiliares)
Data lerData(const char *prompt);
int validaData(Data d);
Data somaDias(Data d, int dias);
int dataToDays(Data d);
int comparaData(Data a, Data b);
void limparBuffer();
void pausa();

// --- IMPLEMENTACAO DAS FUNCOES AUXILIARES ---

// Limpa o buffer de entrada (stdin) para evitar erros de leitura com scanf/fgets
void limparBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// Pausa a execucao e espera o usuario teclar ENTER
void pausa() {
    printf("\nPressione ENTER para continuar...");
    getchar();
}

// Verifica se uma data e valida no calendario (incluindo ano bissexto)
int validaData(Data d) {
    if (d.ano < 1900 || d.mes < 1 || d.mes > 12 || d.dia < 1) return 0;

    // Vetor com a quantidade de dias de cada mes (indice 1 a 12)
    int mdays[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int ano = d.ano;

    // Logica de Ano Bissexto: divisivel por 4 e nao por 100, ou divisivel por 400
    if ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0)) mdays[2]=29;

    // Se o dia digitado for maior que o maximo do mes, e invalido
    if (d.dia > mdays[d.mes]) return 0;
    return 1;
}

// Le uma data do teclado com formatacao e validacao
Data lerData(const char *prompt) {
    Data d;
    int ok = 0;
    char line[64];
    do {
        printf("%s (DD/MM/AAAA): ", prompt);
        // Usa fgets para leitura segura (evita estouro de buffer)
        if (fgets(line, sizeof(line), stdin) == NULL) {
            d.dia = d.mes = d.ano = 0;
            return d;
        }
        // Tenta extrair 3 inteiros da string lida
        if (sscanf(line, "%d/%d/%d", &d.dia, &d.mes, &d.ano) == 3) {
            if (validaData(d)) ok = 1;
            else printf("Data invalida. Tente novamente.\n");
        } else {
            printf("Formato invalido. Use DD/MM/AAAA.\n");
        }
    } while(!ok); // Repete ate o usuario digitar uma data valida
    return d;
}

// Converte uma data para um numero absoluto de dias (para calculos matematicos)
int dataToDays(Data d) {
    int y = d.ano, m = d.mes, day = d.dia;
    int mdays[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};

    int days = y * 365 + day;
    for (int i=1;i<m;i++) days += mdays[i];

    // Adiciona dias extras dos anos bissextos passados
    days += (y/4) - (y/100) + (y/400);

    // Ajuste se o ano atual for bissexto e ja passamos de fevereiro
    if (m>2) {
        if ((y %4==0 && y%100!=0) || (y%400==0)) days += 1;
    }
    return days;
}

// Compara duas datas: Retorna -1 se a<b, 0 se iguais, 1 se a>b
int comparaData(Data a, Data b) {
    int da = dataToDays(a);
    int db = dataToDays(b);
    if (da < db) return -1;
    if (da == db) return 0;
    return 1;
}

// Adiciona N dias a uma data e retorna a nova data calculada
Data somaDias(Data d, int dias) {
    int days = dataToDays(d) + dias;
    Data res;
    int ano = d.ano;

    // Algoritmo de aproximacao sucessiva para encontrar o ano correto
    while (1) {
        Data inicio = {1,1,ano};
        int inicioDays = dataToDays(inicio);

        if (inicioDays > days) { ano--; continue; }
        if (inicioDays + 366 < days) { ano++; continue; }

        int mdays[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
        if ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0)) mdays[2]=29; else mdays[2]=28;

        int diaDoAno = days - inicioDays + 1;
        int mes = 1;
        while (diaDoAno > mdays[mes]) {
            diaDoAno -= mdays[mes];
            mes++;
        }
        res.dia = diaDoAno;
        res.mes = mes;
        res.ano = ano;
        break;
    }
    return res;
}

// --- SISTEMA DE BACKUP E PERSISTENCIA ---

// Cria uma copia de seguranca dos arquivos txt em uma pasta separada
void backupDados() {
    // Cria o diretorio 'backup' (comando de sistema operacional)
    #ifdef _WIN32
        system("if not exist " BACKUP_DIR " mkdir " BACKUP_DIR);
    #else
        system("mkdir -p " BACKUP_DIR);
    #endif

    // Gera um timestamp para o nome do arquivo (ex: livros_20251207.txt)
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    char stamp[64];
    sprintf(stamp, "%04d%02d%02d_%02d%02d%02d", tm.tm_year+1900, tm.tm_mon+1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);

    char cmd[512];
    // Executa comando COPY (Windows) ou CP (Linux) para cada arquivo
    // Livros
    snprintf(cmd, sizeof(cmd), "copy /Y %s %s\\livros_%s.txt >nul 2>nul", FILENAME_LIVROS, BACKUP_DIR, stamp);
    #ifdef _WIN32
        system(cmd);
    #else
        snprintf(cmd, sizeof(cmd), "cp -f %s %s/livros_%s.txt 2>/dev/null", FILENAME_LIVROS, BACKUP_DIR, stamp);
        system(cmd);
    #endif

    // Usuarios
    #ifdef _WIN32
        snprintf(cmd, sizeof(cmd), "copy /Y %s %s\\usuarios_%s.txt >nul 2>nul", FILENAME_USUARIOS, BACKUP_DIR, stamp);
    #else
        snprintf(cmd, sizeof(cmd), "cp -f %s %s/usuarios_%s.txt 2>/dev/null", FILENAME_USUARIOS, BACKUP_DIR, stamp);
        system(cmd);
    #endif

    // Emprestimos
    #ifdef _WIN32
        snprintf(cmd, sizeof(cmd), "copy /Y %s %s\\emprestimos_%s.txt >nul 2>nul", FILENAME_EMPRESTIMOS, BACKUP_DIR, stamp);
    #else
        snprintf(cmd, sizeof(cmd), "cp -f %s %s/emprestimos_%s.txt 2>/dev/null", FILENAME_EMPRESTIMOS, BACKUP_DIR, stamp);
        system(cmd);
    #endif
}

// Salva todos os vetores da memoria para os arquivos de texto
void salvarDados() {
    FILE *f;
    // Executa backup antes de sobrescrever os dados atuais
    backupDados();

    // 1. Salvar Livros
    f = fopen(FILENAME_LIVROS, "w");
    if (f) {
        for (int i=0;i<total_livros;i++) {
            // Formato CSV: codigo;titulo;autor;editora;ano;estoque;status;vezes_emprestado
            fprintf(f, "%d;%s;%s;%s;%d;%d;%d;%d\n",
                acervo[i].codigo, acervo[i].titulo, acervo[i].autor, acervo[i].editora,
                acervo[i].ano_publicacao, acervo[i].estoque, acervo[i].status, acervo[i].vezes_emprestado);
        }
        fclose(f);
    }

    // 2. Salvar Usuarios
    f = fopen(FILENAME_USUARIOS, "w");
    if (f) {
        for (int i=0;i<total_usuarios;i++) {
            fprintf(f, "%d;%s;%s;%s;%d;%d;%d\n",
                usuarios[i].matricula, usuarios[i].nome, usuarios[i].curso, usuarios[i].telefone,
                usuarios[i].data_cadastro.dia, usuarios[i].data_cadastro.mes, usuarios[i].data_cadastro.ano);
        }
        fclose(f);
    }

    // 3. Salvar Emprestimos
    f = fopen(FILENAME_EMPRESTIMOS, "w");
    if (f) {
        for (int i=0;i<total_emprestimos;i++) {
            fprintf(f, "%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n",
                emprestimos[i].codigo_emp, emprestimos[i].matricula_user, emprestimos[i].codigo_livro,
                emprestimos[i].data_retirada.dia, emprestimos[i].data_retirada.mes, emprestimos[i].data_retirada.ano,
                emprestimos[i].data_devolucao.dia, emprestimos[i].data_devolucao.mes, emprestimos[i].data_devolucao.ano,
                emprestimos[i].status, emprestimos[i].renovado);
        }
        fclose(f);
    }
    printf("Dados salvos com sucesso.\n");
}

// Carrega os dados dos arquivos para a memoria RAM ao iniciar o programa
void carregarDados() {
    FILE *f;
    // Livros
    f = fopen(FILENAME_LIVROS, "r");
    if (f) {
        while (!feof(f) && total_livros < MAX_LIVROS) {
            Livro L;
            // fscanf com formatacao especifica para ler strings contendo espacos ate o ';'
            int r = fscanf(f, "%d;%100[^;];%80[^;];%60[^;];%d;%d;%d;%d\n",
                &L.codigo, L.titulo, L.autor, L.editora,
                &L.ano_publicacao, &L.estoque, &L.status, &L.vezes_emprestado);
            if (r == 8) acervo[total_livros++] = L;
            else break;
        }
        fclose(f);
    }

    // Usuarios
    f = fopen(FILENAME_USUARIOS, "r");
    if (f) {
        while (!feof(f) && total_usuarios < MAX_USUARIOS) {
            Usuario U;
            int r = fscanf(f, "%d;%100[^;];%50[^;];%15[^;];%d;%d;%d\n",
                &U.matricula, U.nome, U.curso, U.telefone,
                &U.data_cadastro.dia, &U.data_cadastro.mes, &U.data_cadastro.ano);
            if (r == 7) usuarios[total_usuarios++] = U;
            else break;
        }
        fclose(f);
    }

    // Emprestimos
    f = fopen(FILENAME_EMPRESTIMOS, "r");
    if (f) {
        while (!feof(f) && total_emprestimos < MAX_EMPRESTIMOS) {
            Emprestimo E;
            int r = fscanf(f, "%d;%d;%d;%d;%d;%d;%d;%d;%d;%d;%d\n",
                &E.codigo_emp, &E.matricula_user, &E.codigo_livro,
                &E.data_retirada.dia, &E.data_retirada.mes, &E.data_retirada.ano,
                &E.data_devolucao.dia, &E.data_devolucao.mes, &E.data_devolucao.ano,
                &E.status, &E.renovado);
            if (r == 11) emprestimos[total_emprestimos++] = E;
            else break;
        }
        fclose(f);
    }
}

// --- FUNCOES DE BUSCA ---

// Retorna o indice do vetor onde o livro esta armazenado (ou -1 se nao achar)
int buscarIndiceLivro(int codigo) {
    for (int i=0;i<total_livros;i++)
        if (acervo[i].codigo == codigo) return i;
    return -1;
}

// Retorna o indice do vetor onde o usuario esta armazenado (ou -1 se nao achar)
int buscarIndiceUsuario(int matricula) {
    for (int i=0;i<total_usuarios;i++)
        if (usuarios[i].matricula == matricula) return i;
    return -1;
}

// --- MODULO LIVROS ---

void cadastrarLivro() {
    if (total_livros >= MAX_LIVROS) {
        printf("Erro: acervo cheio.\n");
        pausa();
        return;
    }
    Livro L;
    char line[256];

    printf("=== Cadastro de Novo Livro ===\n");
    int ok=0;
    // Loop de validacao do codigo
    do {
        printf("Codigo (inteiro): ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        // sscanf retorna 1 se conseguiu ler um inteiro
        if (sscanf(line, "%d", &L.codigo) == 1 && L.codigo > 0) {
            // Verifica duplicidade
            if (buscarIndiceLivro(L.codigo) != -1) {
                printf("Codigo ja existe. Tente outro.\n");
            } else ok=1;
        } else printf("Codigo invalido.\n");
    } while(!ok);

    // Leitura de strings (remove o \n final que o fgets captura)
    printf("Titulo: ");
    fgets(L.titulo, sizeof(L.titulo), stdin);
    L.titulo[strcspn(L.titulo,"\n")] = '\0';

    printf("Autor: ");
    fgets(L.autor, sizeof(L.autor), stdin);
    L.autor[strcspn(L.autor,"\n")] = '\0';

    printf("Editora: ");
    fgets(L.editora, sizeof(L.editora), stdin);
    L.editora[strcspn(L.editora,"\n")] = '\0';

    // Validacao do Ano
    ok=0;
    do {
        printf("Ano de publicacao: ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &L.ano_publicacao) == 1 && L.ano_publicacao > 0) ok=1;
        else printf("Ano invalido.\n");
    } while(!ok);

    // Validacao do Estoque
    ok=0;
    do {
        printf("Quantidade (estoque): ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &L.estoque) == 1 && L.estoque >= 0) ok=1;
        else printf("Quantidade invalida.\n");
    } while(!ok);

    // Logica automatica de status
    L.status = (L.estoque > 0) ? 0 : 1;
    L.vezes_emprestado = 0;

    // Salva no vetor e incrementa contador
    acervo[total_livros++] = L;
    printf("Livro cadastrado com sucesso.\n");
    pausa();
}

void listarLivros() {
    printf("=== Lista de Livros ===\n");
    printf("%-6s | %-30s | %-20s | %-4s | %-5s | %s\n", "COD", "TITULO", "AUTOR", "ANO", "QTD", "VezesEmp");
    printf("--------------------------------------------------------------------------------\n");
    for (int i=0;i<total_livros;i++) {
        // Exibe formatado em colunas
        printf("%-6d | %-30.30s | %-20.20s | %-4d | %-5d | %d\n",
            acervo[i].codigo, acervo[i].titulo, acervo[i].autor,
            acervo[i].ano_publicacao, acervo[i].estoque, acervo[i].vezes_emprestado);
    }
    pausa();
}

// Busca Avancada (Parte 5 do MAPA)
void pesquisarLivroAvancado() {
    char titulo[101], autor[81], line[256];
    int ano = -1, codigo = -1;
    printf("=== Pesquisa Avancada de Livros ===\n");

    // Entradas opcionais (ENTER pula)
    printf("Digite codigo (ou ENTER pular): ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &codigo) != 1) codigo = -1;

    printf("Digite titulo (parcial ou ENTER pular): ");
    fgets(titulo, sizeof(titulo), stdin);
    titulo[strcspn(titulo,"\n")] = '\0';

    printf("Digite autor (parcial ou ENTER pular): ");
    fgets(autor, sizeof(autor), stdin);
    autor[strcspn(autor,"\n")] = '\0';

    printf("Digite ano (ou ENTER pular): ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &ano) != 1) ano = -1;

    printf("\nResultados:\n");
    int found = 0;
    for (int i=0;i<total_livros;i++) {
        int ok = 1;
        // Filtros cumulativos
        if (codigo != -1 && acervo[i].codigo != codigo) ok = 0;
        if (ano != -1 && acervo[i].ano_publicacao != ano) ok = 0;

        // Uso de strstr (Padrao ANSI C) para busca de substring (Case Sensitive)
        if (strlen(titulo) > 0 && strstr(acervo[i].titulo, titulo) == NULL) ok = 0;
        if (strlen(autor) > 0 && strstr(acervo[i].autor, autor) == NULL) ok = 0;

        if (ok) {
            printf("%-6d | %-30.30s | %-20.20s | %4d | Qtd:%d\n",
                acervo[i].codigo, acervo[i].titulo, acervo[i].autor, acervo[i].ano_publicacao, acervo[i].estoque);
            found++;
        }
    }
    if (!found) printf("Nenhum livro encontrado.\n");
    pausa();
}

// --- MODULO USUARIOS ---

void cadastrarUsuario() {
    if (total_usuarios >= MAX_USUARIOS) {
        printf("Erro: limite de usuarios atingido.\n");
        pausa();
        return;
    }
    Usuario U;
    char line[256];

    printf("=== Cadastro de Usuario ===\n");
    int ok=0;
    // Validacao Matricula
    do {
        printf("Matricula (inteiro): ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &U.matricula) == 1 && U.matricula>0) {
            if (buscarIndiceUsuario(U.matricula) != -1) {
                printf("Matricula ja existe. Tente outra.\n");
            } else ok=1;
        } else printf("Matricula invalida.\n");
    } while(!ok);

    printf("Nome completo: ");
    fgets(U.nome, sizeof(U.nome), stdin);
    U.nome[strcspn(U.nome,"\n")] = '\0';

    printf("Curso: ");
    fgets(U.curso, sizeof(U.curso), stdin);
    U.curso[strcspn(U.curso,"\n")] = '\0';

    do {
        printf("Telefone (max 15): ");
        fgets(U.telefone, sizeof(U.telefone), stdin);
        U.telefone[strcspn(U.telefone,"\n")] = '\0';
        if (strlen(U.telefone) < 4) printf("Telefone muito curto.\n");
        else break;
    } while(1);

    U.data_cadastro = lerData("Data de cadastro");
    usuarios[total_usuarios++] = U;
    printf("Usuario cadastrado com sucesso.\n");
    pausa();
}

void listarUsuarios() {
    printf("=== Lista de Usuarios ===\n");
    printf("%-6s | %-25s | %-12s | %-14s | %s\n", "MAT", "NOME", "CURSO", "TELEFONE", "DATA");
    printf("--------------------------------------------------------------------------------\n");
    for (int i=0;i<total_usuarios;i++) {
        printf("%-6d | %-25.25s | %-12.12s | %-14.14s | %02d/%02d/%04d\n",
            usuarios[i].matricula, usuarios[i].nome, usuarios[i].curso, usuarios[i].telefone,
            usuarios[i].data_cadastro.dia, usuarios[i].data_cadastro.mes, usuarios[i].data_cadastro.ano);
    }
    pausa();
}

void pesquisarUsuario() {
    char line[256], nome[101];
    int matricula = -1;
    printf("Pesquisar por matricula (digite numero) ou por nome (parte):\n");
    printf("Matricula (ou ENTER pular): ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &matricula) != 1) matricula = -1;
    printf("Nome (ou ENTER pular): ");
    fgets(nome, sizeof(nome), stdin);
    nome[strcspn(nome,"\n")] = '\0';

    int found=0;
    for (int i=0;i<total_usuarios;i++) {
        int ok = 1;
        if (matricula != -1 && usuarios[i].matricula != matricula) ok = 0;
        if (strlen(nome)>0 && strstr(usuarios[i].nome, nome) == NULL) ok = 0;
        if (ok) {
            printf("%-6d | %-25.25s | %-12.12s | %-14.14s | %02d/%02d/%04d\n",
                usuarios[i].matricula, usuarios[i].nome, usuarios[i].curso, usuarios[i].telefone,
                usuarios[i].data_cadastro.dia, usuarios[i].data_cadastro.mes, usuarios[i].data_cadastro.ano);
            found++;
        }
    }
    if (!found) printf("Nenhum usuario encontrado.\n");
    pausa();
}

// --- MODULO EMPRESTIMOS ---

void realizarEmprestimo() {
    if (total_emprestimos >= MAX_EMPRESTIMOS) {
        printf("Erro: limite de emprestimos atingido.\n");
        pausa();
        return;
    }
    char line[256];
    int mat, cod;

    printf("=== Novo Emprestimo ===\n");
    printf("Matricula do usuario: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return;
    if (sscanf(line, "%d", &mat) != 1) { printf("Matricula invalida.\n"); pausa(); return; }

    // Validacao da existencia do usuario
    int idxU = buscarIndiceUsuario(mat);
    if (idxU == -1) { printf("Usuario nao encontrado.\n"); pausa(); return; }
    printf("Usuario: %s\n", usuarios[idxU].nome);

    printf("Codigo do livro: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return;
    if (sscanf(line, "%d", &cod) != 1) { printf("Codigo invalido.\n"); pausa(); return; }

    // Validacao da existencia do livro e estoque
    int idxL = buscarIndiceLivro(cod);
    if (idxL == -1) { printf("Livro nao encontrado.\n"); pausa(); return; }
    if (acervo[idxL].estoque <= 0) { printf("Livro indisponivel no estoque.\n"); pausa(); return; }

    Data dr = lerData("Data de retirada");
    // Calcula devolucao (Data + 7 dias)
    Data dd = somaDias(dr, 7);

    // Cria o registro do emprestimo
    Emprestimo E;
    // ID sequencial (Auto Incremento)
    E.codigo_emp = (total_emprestimos == 0) ? 1 : (emprestimos[total_emprestimos-1].codigo_emp + 1);
    E.matricula_user = mat;
    E.codigo_livro = cod;
    E.data_retirada = dr;
    E.data_devolucao = dd;
    E.status = 0; // 0 = Ativo
    E.renovado = 0;

    emprestimos[total_emprestimos++] = E;

    // Baixa no estoque
    acervo[idxL].estoque--;
    if (acervo[idxL].estoque == 0) acervo[idxL].status = 1;
    acervo[idxL].vezes_emprestado++; // Incrementa popularidade

    printf("Emprestimo realizado! ID: %d. Devolucao prevista: %02d/%02d/%04d\n",
        E.codigo_emp, dd.dia, dd.mes, dd.ano);
    pausa();
}

void listarEmprestimos() {
    printf("=== Relatorio de Emprestimos ===\n");
    printf("%-4s | %-20s | %-25s | %-10s | %-10s | %s\n", "ID", "USUARIO", "LIVRO", "RETIRADA", "DEVOLUCAO", "STATUS");
    printf("---------------------------------------------------------------------------------------------\n");
    for (int i=0;i<total_emprestimos;i++) {
        Emprestimo *E = &emprestimos[i];
        // Busca dados linkados (JOIN)
        int idxU = buscarIndiceUsuario(E->matricula_user);
        int idxL = buscarIndiceLivro(E->codigo_livro);
        char nomeU[25] = "Desconhecido";
        char tituloL[30] = "Desconhecido";
        if (idxU != -1) strncpy(nomeU, usuarios[idxU].nome, 24);
        if (idxL != -1) strncpy(tituloL, acervo[idxL].titulo, 29);

        char *st = (E->status==0)?"ATIVO":"DEVOLVIDO";
        printf("%-4d | %-20.20s | %-25.25s | %02d/%02d/%04d | %02d/%02d/%04d | %s",
            E->codigo_emp, nomeU, tituloL,
            E->data_retirada.dia, E->data_retirada.mes, E->data_retirada.ano,
            E->data_devolucao.dia, E->data_devolucao.mes, E->data_devolucao.ano, st);
        if (E->renovado > 0) printf(" | Ren:%d", E->renovado);
        printf("\n");
    }
    pausa();
}

void realizarDevolucao() {
    char line[64];
    int id;
    printf("ID do emprestimo para devolucao: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return;
    if (sscanf(line, "%d", &id) != 1) { printf("ID invalido.\n"); pausa(); return; }

    // Busca emprestimo por ID
    int found = -1;
    for (int i=0;i<total_emprestimos;i++) if (emprestimos[i].codigo_emp == id) { found = i; break; }

    if (found == -1) { printf("Emprestimo nao encontrado.\n"); pausa(); return; }
    if (emprestimos[found].status == 1) { printf("Emprestimo ja devolvido.\n"); pausa(); return; }

    // Repoe estoque do livro
    int idxL = buscarIndiceLivro(emprestimos[found].codigo_livro);
    if (idxL != -1) {
        acervo[idxL].estoque++;
        acervo[idxL].status = 0;
    }
    // Marca emprestimo como devolvido
    emprestimos[found].status = 1;
    printf("Devolucao registrada com sucesso.\n");
    pausa();
}

void renovarEmprestimo() {
    char line[64];
    int id;
    printf("ID do emprestimo para renovacao: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return;
    if (sscanf(line, "%d", &id) != 1) { printf("ID invalido.\n"); pausa(); return; }
    int found = -1;
    for (int i=0;i<total_emprestimos;i++) if (emprestimos[i].codigo_emp == id) { found = i; break; }
    if (found == -1) { printf("Emprestimo nao encontrado.\n"); pausa(); return; }

    Emprestimo *E = &emprestimos[found];
    if (E->status == 1) { printf("Emprestimo ja devolvido. Nao eh possivel renovar.\n"); pausa(); return; }

    // Regra de negocio: Limite de 2 renovacoes
    if (E->renovado >= 2) { printf("Limite de renovacoes atingido.\n"); pausa(); return; }

    // Soma 7 dias a devolucao atual
    Data nova = somaDias(E->data_devolucao, 7);
    E->data_devolucao = nova;
    E->renovado++;
    printf("Renovacao efetuada. Nova devolucao: %02d/%02d/%04d (Renovacoes: %d)\n",
        nova.dia, nova.mes, nova.ano, E->renovado);
    pausa();
}

// --- RELATORIOS ---

// Relatorio ordenado por popularidade (Selection Sort)
void relLivrosMaisEmprestados() {
    if (total_livros == 0) { printf("Nenhum livro cadastrado.\n"); pausa(); return; }
    int N = 10;
    printf("Quantos top livros (max %d)? ", total_livros < N ? total_livros : N);
    char line[64];
    fgets(line, sizeof(line), stdin);
    int qtd;
    if (sscanf(line, "%d", &qtd) != 1 || qtd <= 0 || qtd > total_livros) qtd = (total_livros < N ? total_livros : N);

    // Cria vetor de indices auxiliar para nao desordenar o vetor original
    int idx[MAX_LIVROS];
    for (int i=0;i<total_livros;i++) idx[i]=i;

    // Algoritmo Selection Sort (Ordenacao Decrescente)
    for (int i=0;i<total_livros-1;i++) {
        for (int j=i+1;j<total_livros;j++) {
            if (acervo[idx[j]].vezes_emprestado > acervo[idx[i]].vezes_emprestado) {
                int tmp = idx[i]; idx[i] = idx[j]; idx[j] = tmp;
            }
        }
    }
    printf("Top %d - Livros mais emprestados:\n", qtd);
    printf("%-4s | %-6s | %-30s | %-20s | %s\n", "Pos", "COD", "TITULO", "AUTOR", "Vezes");
    for (int i=0;i<qtd;i++) {
        Livro *L = &acervo[idx[i]];
        printf("%-4d | %-6d | %-30.30s | %-20.20s | %d\n", i+1, L->codigo, L->titulo, L->autor, L->vezes_emprestado);
    }
    pausa();
}

// Relatorio de Atrasos (Compara devolucao com data do sistema)
void relUsuariosAtraso() {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    Data hoje = { tm.tm_mday, tm.tm_mon+1, tm.tm_year+1900 };

    printf("Data de hoje: %02d/%02d/%04d\n", hoje.dia, hoje.mes, hoje.ano);

    int found = 0;
    printf("Usuarios com emprestimos em atraso:\n");
    printf("%-6s | %-25s | %-6s | %-10s | %s\n", "MAT", "NOME", "ID", "DEVOLUCAO", "LIVRO");
    printf("--------------------------------------------------------------------------------\n");

    for (int i=0;i<total_emprestimos;i++) {
        Emprestimo *E = &emprestimos[i];
        if (E->status == 0) { // Apenas emprestimos ativos
            if (comparaData(E->data_devolucao, hoje) == -1) { // Se devolucao < hoje
                int idxU = buscarIndiceUsuario(E->matricula_user);
                int idxL = buscarIndiceLivro(E->codigo_livro);
                char nomeU[25] = "Desconhecido";
                char tituloL[25] = "Desconhecido";
                if (idxU != -1) strncpy(nomeU, usuarios[idxU].nome, 24);
                if (idxL != -1) strncpy(tituloL, acervo[idxL].titulo, 24);

                printf("%-6d | %-25.25s | %-6d | %02d/%02d/%04d | %-25.25s\n",
                    E->matricula_user, nomeU, E->codigo_emp,
                    E->data_devolucao.dia, E->data_devolucao.mes, E->data_devolucao.ano, tituloL);
                found++;
            }
        }
    }
    if (!found) printf("Nenhum emprestimo em atraso.\n");
    pausa();
}

// --- MENUS DE NAVEGACAO ---
// Funcoes que controlam o fluxo de telas do usuario

void menuLivros() {
    int op=0;
    char line[16];
    do {
        system("cls");
        printf("=== GESTAO DE LIVROS ===\n");
        printf("1 - Cadastrar Livro\n");
        printf("2 - Listar Livros\n");
        printf("3 - Pesquisar (Avancado)\n");
        printf("4 - Relatorio: Mais emprestados\n");
        printf("0 - Voltar\n");
        printf("Escolha: ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &op) != 1) op = -1;
        switch(op) {
            case 1: cadastrarLivro(); break;
            case 2: listarLivros(); break;
            case 3: pesquisarLivroAvancado(); break;
            case 4: relLivrosMaisEmprestados(); break;
            case 0: break;
            default: printf("Opcao invalida.\n"); pausa();
        }
    } while(op != 0);
}

void menuUsuarios() {
    int op=0;
    char line[16];
    do {
        system("cls");
        printf("=== GESTAO DE USUARIOS ===\n");
        printf("1 - Cadastrar Usuario\n");
        printf("2 - Listar Usuarios\n");
        printf("3 - Pesquisar Usuario\n");
        printf("0 - Voltar\n");
        printf("Escolha: ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &op) != 1) op = -1;
        switch(op) {
            case 1: cadastrarUsuario(); break;
            case 2: listarUsuarios(); break;
            case 3: pesquisarUsuario(); break;
            case 0: break;
            default: printf("Opcao invalida.\n"); pausa();
        }
    } while(op != 0);
}

void menuEmprestimos() {
    int op=0;
    char line[16];
    do {
        system("cls");
        printf("=== GESTAO DE EMPRESTIMOS ===\n");
        printf("1 - Realizar Emprestimo\n");
        printf("2 - Realizar Devolucao\n");
        printf("3 - Listar Emprestimos\n");
        printf("4 - Renovar Emprestimo\n");
        printf("5 - Relatorio: Atrasos\n");
        printf("0 - Voltar\n");
        printf("Escolha: ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &op) != 1) op = -1;
        switch(op) {
            case 1: realizarEmprestimo(); break;
            case 2: realizarDevolucao(); break;
            case 3: listarEmprestimos(); break;
            case 4: renovarEmprestimo(); break;
            case 5: relUsuariosAtraso(); break;
            case 0: break;
            default: printf("Opcao invalida.\n"); pausa();
        }
    } while(op != 0);
}

void menuPrincipal() {
    int op=0;
    char line[16];
    do {
        system("cls");
        printf("=== SISTEMA DE BIBLIOTECA ===\n");
        printf("1 - Gestao de Livros\n");
        printf("2 - Gestao de Usuarios\n");
        printf("3 - Gestao de Emprestimos\n");
        printf("4 - Salvar Dados (backup automatico)\n");
        printf("0 - Sair\n");
        printf("Escolha: ");
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        if (sscanf(line, "%d", &op) != 1) op = -1;
        switch(op) {
            case 1: menuLivros(); break;
            case 2: menuUsuarios(); break;
            case 3: menuEmprestimos(); break;
            case 4: salvarDados(); pausa(); break;
            case 0:
                printf("Salvando antes de sair...\n");
                salvarDados();
                printf("Encerrando...\n");
                break;
            default: printf("Opcao invalida.\n"); pausa();
        }
    } while(op != 0);
}

// --- FUNCAO PRINCIPAL ---
int main() {
    carregarDados(); // Carrega os arquivos txt para memoria ao iniciar
    menuPrincipal(); // Inicia o loop de interacao com o usuario
    return 0;
}