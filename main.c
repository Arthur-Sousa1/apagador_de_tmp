#include <stdio.h>
#include <windows.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

long long total = 0;          
int totalArquivos = 0;       
bool dryRun = true;          
FILE *logFile;               
bool primeiroItem = true;      
char dataHoraAtual[20];       


void mostrarTamanho(long long bytes) {

    double size = bytes;
    const char *unit = "B";

    if (size >= 1024) {
        size /= 1024;
        unit = "KB";
    }

    if (size >= 1024) {
        size /= 1024;
        unit = "MB";
    }

    printf("%.2f %s\n", size, unit);
}


long long tamanhoArquivo(const char *arquivo) {

    WIN32_FILE_ATTRIBUTE_DATA info;

    if (GetFileAttributesEx(
            arquivo,
            GetFileExInfoStandard,
            &info)) {

        LARGE_INTEGER tamanho;

        tamanho.HighPart =
            info.nFileSizeHigh;

        tamanho.LowPart =
            info.nFileSizeLow;

        return tamanho.QuadPart;
    }

    return 0;
}


void capturarDataHora() {

    time_t agora = time(NULL);
    struct tm *t = localtime(&agora);

    strftime(
        dataHoraAtual,
        sizeof(dataHoraAtual),
        "%Y-%m-%d %H:%M:%S",
        t
    );
}


void escreverCaminhoJSON(const char *caminho) {

    fprintf(logFile, "\"");

    for (int i = 0; caminho[i]; i++) {
        if (caminho[i] == '\\')
            fprintf(logFile, "\\\\");
        else
            fprintf(logFile, "%c", caminho[i]);
    }

    fprintf(logFile, "\"");
}


void salvarLogJSON(
    const char *arquivo,
    long long tamanho,
    const char *status
) {


    if (!primeiroItem) {
        fprintf(logFile, ",\n");
    }

    fprintf(logFile, "      {\n");

    fprintf(logFile, "        \"arquivo\": ");
    escreverCaminhoJSON(arquivo);
    fprintf(logFile, ",\n");

    fprintf(
        logFile,
        "        \"tamanho_bytes\": %lld,\n",
        tamanho
    );

    fprintf(
        logFile,
        "        \"status\": \"%s\",\n",
        status
    );

    fprintf(
        logFile,
        "        \"hora\": \"%s\"\n",
        dataHoraAtual
    );

    fprintf(logFile, "      }");

    primeiroItem = false;
    totalArquivos++;
}


void escanear(const char *diretorio) {

    char busca[MAX_PATH];

    snprintf(
        busca,
        MAX_PATH,
        "%s\\*",
        diretorio
    );

    WIN32_FIND_DATA dados;

    HANDLE hFind =
        FindFirstFile(
            busca,
            &dados
        );

    if (hFind == INVALID_HANDLE_VALUE)
        return;

    do {

        if (dados.dwFileAttributes &
            FILE_ATTRIBUTE_DIRECTORY)
            continue;

        char caminho[MAX_PATH];

        snprintf(
            caminho,
            MAX_PATH,
            "%s\\%s",
            diretorio,
            dados.cFileName
        );

        const char *ext =
            strrchr(
                dados.cFileName,
                '.'
            );

        if (ext &&
            _stricmp(ext, ".tmp") == 0) {

            long long tamanho =
                tamanhoArquivo(caminho);

            
            if (dryRun) {

                printf(
                    "[DRY-RUN] %s\n",
                    caminho
                );

                salvarLogJSON(
                    caminho,
                    tamanho,
                    "SIMULADO"
                );
            }

            
            else {

                printf(
                    "[REMOVENDO] %s\n",
                    caminho
                );

                if (remove(caminho) == 0) {

                    total += tamanho;

                    salvarLogJSON(
                        caminho,
                        tamanho,
                        "REMOVIDO"
                    );
                }
                else {

                    salvarLogJSON(
                        caminho,
                        tamanho,
                        "ERRO"
                    );
                }
            }
        }

    } while (
        FindNextFile(
            hFind,
            &dados
        )
    );

    FindClose(hFind);
}


void menu() {

    int opcao;

    printf(
        "==============================\n"
    );

    printf(
        "LIMPADOR TMP\n"
    );

    printf(
        "==============================\n\n"
    );

    printf(
        "[1] DRY-RUN\n"
    );

    printf(
        "[2] REMOVER ARQUIVOS\n\n"
    );

    printf(
        "Escolha: "
    );

    scanf("%d", &opcao);

    if (opcao == 1)
        dryRun = true;
    else
        dryRun = false;
}


int main() {

    menu();

    capturarDataHora();

    logFile = fopen(
        "log.json",
        "w"
    );

    if (!logFile) {

        printf(
            "Erro ao criar log.\n"
        );

        return 1;
    }

    fprintf(logFile, "{\n");

    fprintf(
        logFile,
        "  \"resumo\": {\n"
        "    \"data_hora\": \"%s\",\n"
        "    \"modo\": \"%s\"\n"
        "  },\n",
        dataHoraAtual,
        dryRun ? "DRY-RUN" : "NORMAL"
    );

    fprintf(logFile, "  \"arquivos\": [\n");

    escanear(
        "C:\\Users\\ARTHUR\\teste_temp"
    );

    fprintf(logFile, "\n  ],\n");

    fprintf(
        logFile,
        "  \"total_arquivos\": %d,\n",
        totalArquivos
    );

    fprintf(
        logFile,
        "  \"total_bytes\": %lld\n",
        total
    );

    fprintf(logFile, "}\n");

    fclose(logFile);

    printf(
        "\n==============================\n"
    );

    printf(
        "ESPACO LIBERADO: "
    );

    mostrarTamanho(total);

    printf(
        "LOG SALVO EM log.json\n"
    );

    printf(
        "==============================\n"
    );

    return 0;
}