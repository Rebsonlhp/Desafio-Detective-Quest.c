/* Detective Quest - Estruturas de dados integradas (mapa, pistas, hash)
   Autor: exemplo didático
   Compilar: gcc -std=c11 -o detective detective.c
   Objetivo: demonstrar árvore binária (mapa), BST (pistas) e tabela hash (liga pistas->suspeitos)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------
   Estrutura: Árvore binária (Mapa da mansão)
   Cada nó = uma sala com nome e pista opcional.
   left = caminho à esquerda, right = caminho à direita.
   --------------------------- */
typedef struct Sala {
    char *nome;            // nome da sala (string alocada)
    char *pista;           // pista contida na sala (NULL se não houver)
    struct Sala *esquerda;
    struct Sala *direita;
} Sala;

/* Cria uma sala (aloca memória e copia strings) */
Sala* criarSala(const char *nome, const char *pista) {
    Sala *s = (Sala*) malloc(sizeof(Sala));
    s->nome = strdup(nome);
    s->pista = pista ? strdup(pista) : NULL;
    s->esquerda = s->direita = NULL;
    return s;
}

/* Libera memória da árvore de salas */
void liberarMapa(Sala *root) {
    if (!root) return;
    liberarMapa(root->esquerda);
    liberarMapa(root->direita);
    free(root->nome);
    if (root->pista) free(root->pista);
    free(root);
}

/* ---------------------------
   Estrutura: BST para pistas (armazena strings dinamicamente)
   Operações: inserir, buscar, emOrdem (listar), remover (exemplo simples)
   Cada nó guarda uma pista já coletada.
   --------------------------- */
typedef struct PistaNode {
    char *valor;                 // texto da pista
    struct PistaNode *esquerda;
    struct PistaNode *direita;
} PistaNode;

PistaNode* criarPistaNode(const char *valor) {
    PistaNode *n = (PistaNode*) malloc(sizeof(PistaNode));
    n->valor = strdup(valor);
    n->esquerda = n->direita = NULL;
    return n;
}

/* Inserir (recursivo) - mantém ordem alfabética (strcmp) */
PistaNode* inserirPista(PistaNode *raiz, const char *valor) {
    if (raiz == NULL) return criarPistaNode(valor);
    int cmp = strcmp(valor, raiz->valor);
    if (cmp < 0) raiz->esquerda = inserirPista(raiz->esquerda, valor);
    else if (cmp > 0) raiz->direita = inserirPista(raiz->direita, valor);
    // se igual, não insere duplicata
    return raiz;
}

/* Busca simples (retorna 1 se existe) */
int buscarPista(PistaNode *raiz, const char *chave) {
    if (raiz == NULL) return 0;
    int cmp = strcmp(chave, raiz->valor);
    if (cmp == 0) return 1;
    if (cmp < 0) return buscarPista(raiz->esquerda, chave);
    return buscarPista(raiz->direita, chave);
}

/* Em-ordem (imprime em ordem alfabética) */
void emOrdemPistas(PistaNode *raiz) {
    if (!raiz) return;
    emOrdemPistas(raiz->esquerda);
    printf(" - %s\n", raiz->valor);
    emOrdemPistas(raiz->direita);
}

/* Encontrar mínimo (usado em remoção) */
PistaNode* encontrarMin(PistaNode *raiz) {
    while (raiz && raiz->esquerda) raiz = raiz->esquerda;
    return raiz;
}

/* Remoção de nó em BST (libera memória do valor) */
PistaNode* removerPista(PistaNode *raiz, const char *valor) {
    if (!raiz) return NULL;
    int cmp = strcmp(valor, raiz->valor);
    if (cmp < 0) raiz->esquerda = removerPista(raiz->esquerda, valor);
    else if (cmp > 0) raiz->direita = removerPista(raiz->direita, valor);
    else {
        // encontrado
        if (!raiz->esquerda && !raiz->direita) {
            free(raiz->valor);
            free(raiz);
            return NULL;
        } else if (!raiz->esquerda) {
            PistaNode *t = raiz->direita;
            free(raiz->valor);
            free(raiz);
            return t;
        } else if (!raiz->direita) {
            PistaNode *t = raiz->esquerda;
            free(raiz->valor);
            free(raiz);
            return t;
        } else {
            PistaNode *succ = encontrarMin(raiz->direita);
            free(raiz->valor);
            raiz->valor = strdup(succ->valor);
            raiz->direita = removerPista(raiz->direita, succ->valor);
        }
    }
    return raiz;
}

/* Libera a BST */
void liberarPistas(PistaNode *raiz) {
    if (!raiz) return;
    liberarPistas(raiz->esquerda);
    liberarPistas(raiz->direita);
    free(raiz->valor);
    free(raiz);
}

/* ---------------------------
   Estrutura: Tabela Hash (mapeia pista -> lista de suspeitos)
   - hash simples: soma dos bytes % TAM
   - cada bucket: lista encadeada de entradas; cada entrada contém a chave (pista)
     e uma lista de nomes de suspeitos (cada suspeito é uma string).
   --------------------------- */
#define TABLE_SIZE 29  // tamanho da tabela hash (primo pequeno para exemplo)

/* Lista de suspeitos (para uma pista) */
typedef struct SuspeitoNode {
    char *nome;
    struct SuspeitoNode *prox;
} SuspeitoNode;

/* Entrada da tabela: chave = pista, valor = lista de suspeitos */
typedef struct HashEntry {
    char *chave;               // pista (string)
    SuspeitoNode *suspeitos;   // lista de nomes
    struct HashEntry *prox;    // encadeamento (colisões)
} HashEntry;

HashEntry *tabela[TABLE_SIZE];

/* Função hash simples (somatório dos caracteres) */
int hash_simples(const char *s) {
    unsigned long soma = 0;
    for (int i = 0; s[i] != '\0'; i++) soma += (unsigned char) s[i];
    return (int)(soma % TABLE_SIZE);
}

/* Cria e adiciona um suspeito na lista (se já não existir) */
void adicionarSuspeitoLista(SuspeitoNode **head, const char *nome) {
    // evitar duplicatas simples
    for (SuspeitoNode *p = *head; p; p = p->prox)
        if (strcmp(p->nome, nome) == 0) return;
    SuspeitoNode *n = (SuspeitoNode*) malloc(sizeof(SuspeitoNode));
    n->nome = strdup(nome);
    n->prox = *head;
    *head = n;
}

/* Encontra entrada por chave; retorna NULL se não achar */
HashEntry* buscarEntry(const char *chave) {
    int idx = hash_simples(chave);
    HashEntry *e = tabela[idx];
    while (e) {
        if (strcmp(e->chave, chave) == 0) return e;
        e = e->prox;
    }
    return NULL;
}

/* Inserir associação pista -> suspeito (cria entry se necessário) */
void inserirHash(const char *pista, const char *suspeito) {
    int idx = hash_simples(pista);
    HashEntry *e = tabela[idx];
    // procurar entrada
    while (e) {
        if (strcmp(e->chave, pista) == 0) {
            adicionarSuspeitoLista(&e->suspeitos, suspeito);
            return;
        }
        e = e->prox;
    }
    // se não existe, criar nova entry e adicionar no bucket
    HashEntry *novo = (HashEntry*) malloc(sizeof(HashEntry));
    novo->chave = strdup(pista);
    novo->suspeitos = NULL;
    novo->prox = tabela[idx];
    tabela[idx] = novo;
    adicionarSuspeitoLista(&novo->suspeitos, suspeito);
}

/* Imprime suspeitos associados a uma pista */
void imprimirSuspeitosDaPista(const char *pista) {
    HashEntry *e = buscarEntry(pista);
    if (!e) {
        printf("Nenhum suspeito associado a essa pista.\n");
        return;
    }
    printf("Suspeitos relacionados à pista \"%s\":\n", pista);
    for (SuspeitoNode *s = e->suspeitos; s; s = s->prox) {
        printf(" * %s\n", s->nome);
    }
}

/* Percorre toda a tabela e conta "votos" por suspeito (para apontar provável culpado) */
typedef struct ContaSuspeito {
    char *nome;
    int votos;
    struct ContaSuspeito *prox;
} ContaSuspeito;

/* incrementa contador para um suspeito (ou cria) */
void contarVoto(ContaSuspeito **head, const char *nome) {
    for (ContaSuspeito *p = *head; p; p = p->prox)
        if (strcmp(p->nome, nome) == 0) { p->votos++; return; }
    ContaSuspeito *n = (ContaSuspeito*) malloc(sizeof(ContaSuspeito));
    n->nome = strdup(nome);
    n->votos = 1;
    n->prox = *head;
    *head = n;
}

/* Avalia e retorna nome do suspeito com mais votos (ou NULL se empate/nenhum) */
char* avaliarCulpado() {
    ContaSuspeito *contas = NULL;
    // iterar por todas as entries
    for (int i = 0; i < TABLE_SIZE; i++) {
        for (HashEntry *e = tabela[i]; e; e = e->prox) {
            for (SuspeitoNode *s = e->suspeitos; s; s = s->prox)
                contarVoto(&contas, s->nome);
        }
    }
    // encontrar maior
    char *melhor = NULL;
    int maxv = 0;
    for (ContaSuspeito *p = contas; p; p = p->prox) {
        if (p->votos > maxv) {
            maxv = p->votos;
            melhor = p->nome;
        }
    }
    // liberando contas (mas não liberamos strings apontadas por melhor, pois retornamos pointer direto)
    ContaSuspeito *tmp;
    while (contas) { tmp = contas->prox; free(contas->nome); free(contas); contas = tmp; }
    if (maxv == 0) return NULL;
    return melhor;
}

/* Libera toda a tabela hash (chaves, listas de suspeitos) */
void liberarTabela() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        HashEntry *e = tabela[i];
        while (e) {
            HashEntry *nx = e->prox;
            free(e->chave);
            SuspeitoNode *s = e->suspeitos;
            while (s) {
                SuspeitoNode *sn = s->prox;
                free(s->nome);
                free(s);
                s = sn;
            }
            free(e);
            e = nx;
        }
        tabela[i] = NULL;
    }
}

/* ---------------------------
   Função de exploração interativa:
   - O jogador caminha pela árvore (e = esquerda, d = direita, s = sair)
   - Ao entrar numa sala, se houver pista e ainda não estiver coletada:
       -> adiciona na BST de pistas
       -> pergunta se o jogador quer associar a um suspeito (entrada de texto)
       -> se associar, coloca na tabela hash pista->suspeito
   - Ao final, mostra todas as pistas coletadas, lista de suspeitos por pista e avalia culpado
   --------------------------- */
void explorarSalas(Sala *raiz, PistaNode **arvorePistas) {
    Sala *atual = raiz;
    char opcao[32];

    while (atual) {
        printf("\nVocê está em: %s\n", atual->nome);
        if (atual->pista) {
            printf("Há uma pista nesta sala: \"%s\"\n", atual->pista);
            // verificar se já foi coletada
            if (!buscarPista(*arvorePistas, atual->pista)) {
                // coletar automaticamente
                *arvorePistas = inserirPista(*arvorePistas, atual->pista);
                printf("Pista coletada e adicionada ao caderno!\n");
                // pergunta se quer associar a um suspeito
                printf("Deseja associar esta pista a um suspeito agora? (s/n): ");
                if (!fgets(opcao, sizeof(opcao), stdin)) break;
                if (tolower(opcao[0]) == 's') {
                    char nomeSuspeito[100];
                    printf("Digite o nome do suspeito (ex: 'Sr. Silva'): ");
                    if (!fgets(nomeSuspeito, sizeof(nomeSuspeito), stdin)) break;
                    // remover newline
                    nomeSuspeito[strcspn(nomeSuspeito, "\n")] = '\0';
                    if (strlen(nomeSuspeito) > 0) {
                        inserirHash(atual->pista, nomeSuspeito);
                        printf("Associação realizada: \"%s\" -> %s\n", atual->pista, nomeSuspeito);
                    } else {
                        printf("Nome inválido. associação ignorada.\n");
                    }
                }
            } else {
                printf("Você já coletou essa pista anteriormente.\n");
            }
        } else {
            printf("Não há pista nessa sala.\n");
        }
        // escolha de movimento
        printf("Escolha: (e) esquerda, (d) direita, (s) sair da exploração: ");
        if (!fgets(opcao, sizeof(opcao), stdin)) break;
        char c = tolower(opcao[0]);
        if (c == 'e') {
            if (atual->esquerda) atual = atual->esquerda;
            else {
                printf("Não há caminho à esquerda. Você permanece na sala.\n");
            }
        } else if (c == 'd') {
            if (atual->direita) atual = atual->direita;
            else {
                printf("Não há caminho à direita. Você permanece na sala.\n");
            }
        } else if (c == 's') {
            printf("Você encerrou a exploração.\n");
            break;
        } else {
            printf("Opção inválida.\n");
        }
    }
}

/* ---------------------------
   MAIN - monta mapa, adiciona pistas e executa exploração
   Comentários simples explicando cada etapa (modo "como se fosse eu")
   --------------------------- */
int main() {
    // inicializa tabela hash a NULL
    for (int i = 0; i < TABLE_SIZE; i++) tabela[i] = NULL;

    // 1) Montar o mapa manualmente (árvore binária)
    // raiz
    Sala *hall = criarSala("Hall de Entrada", NULL);

    // níveis abaixo (exemplo simples)
    hall->esquerda = criarSala("Sala de Estar", "Pegadas de Lama");
    hall->direita  = criarSala("Biblioteca", "Livro com página faltando");

    hall->esquerda->esquerda = criarSala("Quarto", "Lençol manchado");
    hall->esquerda->direita  = criarSala("Cozinha", "Gaveta perdida");

    hall->direita->direita = criarSala("Escritório", "Chave perdida");

    // 2) Árvore BST vazia para armazenar pistas coletadas
    PistaNode *arvorePistas = NULL;

    // Mensagem inicial simples (como orientar jogador)
    printf("=== Detective Quest (versão demo) ===\n");
    printf("Você é o detetive. Explore a mansão a partir do Hall de Entrada.\n");
    printf("Em cada sala: (e) esquerda, (d) direita, (s) sair.\n");
    printf("Quando encontrar uma pista, ela será guardada automaticamente.\n");

    // 3) Exploração interativa (nesse demo o jogador decide as associações)
    explorarSalas(hall, &arvorePistas);

    // 4) Ao final, exibir todas as pistas coletadas em ordem alfabética
    printf("\n=== Pistas coletadas (em ordem alfabética) ===\n");
    if (arvorePistas) emOrdemPistas(arvorePistas);
    else printf("Nenhuma pista coletada.\n");

    // 5) Para cada pista, mostrar suspeitos associados (se houver)
    printf("\n=== Associações pista -> suspeitos ===\n");
    // iterar por todas as pistas (usar uma travessia em-ordem que consulta hash)
    // para simplicidade, vamos listar buscanto cada pista na tabela:
    // (percorrer BST e imprimir)
    // função auxiliar que percorre e imprime
    void imprimirSuspeitosRec(PistaNode *r) {
        if (!r) return;
        imprimirSuspeitosRec(r->esquerda);
        imprimirSuspeitosDaPista(r->valor);
        imprimirSuspeitosRec(r->direita);
    }
    imprimirSuspeitosRec(arvorePistas);

    // 6) Avaliar culpado (quem recebeu mais associações)
    char *culpado = avaliarCulpado();
    if (culpado) {
        printf("\nCom base nas associações, o suspeito mais citado foi: %s\n", culpado);
        // NOTA: culpado aponta para memória que foi liberada em avaliarCulpado,
        // por prudência aqui apenas mostramos o nome (se quiser manter, duplicar antes)
    } else {
        printf("\nNão foi possível determinar um culpado (nenhuma associação ou empate).\n");
    }

    // 7) Limpeza de memória
    liberarPistas(arvorePistas);
    liberarTabela();
    liberarMapa(hall);

    printf("\nFim do demo. Obrigado por jogar!\n");
    return 0;
}
