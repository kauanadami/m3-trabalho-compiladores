// parser/Semantico.h
#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "Token.h"
#include "GeradorCodigo.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <unordered_set>

/**
 * Semntica  escopos, unicidade, avisos (no usada / no inicializada),
 * modalidades (var/vetor/matriz/param/funo) e compatibilidade de tipos.
 *
 *  NOVO: Agora tambm gera cdigo assembly BIP durante a anlise
 */
class Semantico
{
public:
    Semantico();
    void executeAction(int action, const Token *token);
    void finalizar(); // chamada no final do parsing

    // Avisos acumulados (a IDE exibe como WARN; no lanamos exceo)
    const std::vector<std::string>& obterAvisos() const;

    // NOVO: Obter cdigo assembly gerado
    std::string obterCodigoAssembly() const;

    // Snapshot para a tabela da IDE
    struct Row {
        std::string id, tipo, escopo;
        bool ini, usada, param, vet, matriz, ref, func;
        int pos;
    };
    std::vector<Row> snapshot() const;

    // Inicio de compilao (chamado pelo Sintatico)
    void iniciarCompilacao() { gerador.limpar(); }

private:
    struct SymbolInfo {
        std::string id;
        std::string tipo;
        bool ini = false;
        bool usada = false;
        std::string escopo = "global";
        bool param = false;
        int pos = 0;
        bool vet = false;
        bool matriz = false;
        bool ref = false;
        bool func = false;
        int position = 0;
        std::string nomeCodigo = "";  // Nome usado no cdigo assembly (com prefixo)
    };

    struct Escopo {
        std::string nome;
        std::unordered_map<std::string, SymbolInfo> simbolos;
    };

    // ---------- Estado principal ----------
    std::vector<Escopo> pilha;
    std::vector<std::string> avisos;

    // NOVO: Gerador de cdigo
    GeradorCodigo gerador;

    bool inVarDecl = false;
    std::string tipoAtual = "";
    TokenId ultimoToken = EPSILON;

    std::string ultimoIdLido = "";
    std::string idPendente = "";
    int posIdPendente = 0;

    // ----- Atribuio / Expresso -----
    enum OpKind { OP_NONE=-1, OP_SUM, OP_SUB, OP_MUL, OP_DIV, OP_MOD, OP_POW, OP_REL, OP_AND, OP_OR };
    bool atribEmCurso = false;
    std::string lhsEmCurso = "";
    int exprTipoAcumulado = -1;
    int exprOpPendente = OP_NONE;
    bool exprEmCurso = false;
    bool emReturn = false;
    bool initGlobal = false;  // Flag para bloquear geracao em init global

    int tipoStrToEnum(const std::string& t) const;
    int tipoDeTokenLiteral(TokenId id) const;

    // ----- Funo / parmetros -----
    std::string ultimoIdDeclarado = "";
    int colchetesAbertos = 0;

    bool inFuncDecl = false;
    bool inParamList = false;
    std::string funcAtual = "";
    std::string funcChamada = "";  // Separar chamada de declarao
    int forBraceSkip = 0;
    int paramPos = 0;

    struct ParamInfo { std::string nome; std::string tipo; int pos; };
    std::vector<ParamInfo> bufferParams;
    bool funcScopeOpen = false;
    bool teveReturnExplicito = false;
    std::string tipoRetornoFuncaoAtual = "";

    // Para chamada de funo com argumentos
    std::vector<std::string> argumentosChamada;  // Argumentos sendo passados
    std::vector<std::string> tiposArgumentos;    // Tipos dos argumentos
    bool coletandoArgumentos = false;

    // Guardar parmetros de cada funo permanentemente
    struct FuncParam {
        std::string nomeComPrefixo;
        std::string tipo;  // Tipo do parmetro
        int pos;
    };
    std::unordered_map<std::string, std::vector<FuncParam>> parametrosDasFuncoes;

    std::unordered_map<std::string, int> ultimaDeclPos;

    // --- Funes auxiliares ---
    void entrarEscopo(std::string nome = "");
    void sairEscopo();
    void verificarEscopo(Escopo &escopo);
    void declararIdentificador(const Token *token);
    bool estaDeclarado(const std::string &nome) const;
    bool existeNoEscopoAtual(const std::string &nome) const;
    void marcarComoUsada(const std::string &nome, int pos);
    void marcarComoInicializada(const std::string &nome);
    SymbolInfo* obterSimbolo(const std::string &nome);

    static bool ehTipo(TokenId id);
    static std::string tokenToString(TokenId id);
    static std::string tokenToOperadorString(TokenId id);

    std::unordered_set<std::string> escoposAvisados;
    bool initEmDeclaracao = false;
    int dimsDecl = 0;
    std::unordered_set<std::string> avisosSet;
    void addWarn(const std::string& m){
        if (avisosSet.insert(m).second) avisos.push_back(m);
    }

    // --- Vetor: declarao ---
    bool vetDeclEmCurso = false;
    std::string vetDeclNome;
    int vetDeclTam = -1;
    bool lendoTamanhoVetor = false;  // NOVO: flag para capturar tamanho

    // --- Vetor: uso (v[...]) ---
    bool lendoIndiceVet = false;
    std::string vetNomeEmUso;
    std::string vetIndiceLex;
    bool vetIndiceEhLiteral = false;

    // --- LHS vetor: v[i] = ...
    bool lhsEhVetor = false;
    std::string lhsVetNome, lhsVetIndice;
    bool lhsVetIndiceEhLiteral = false;

    // --- suporte a vetor 1D ---
    int tamVetDecl = -1;
    struct VetInfo { std::string nome, idx; bool idxEhLit=false; };
    VetInfo vetUso, vetLHS;
    bool lhsVetAtivo = false;

    // --- sada (escreva) ---
    bool saidaEmCurso = false;   // NOVO: estamos dentro de um comando ESCREVA(...)

    // --- operaes relacionais ---
    bool emComparacao = false;
    TokenId operadorRelacional = EPSILON;

    // --- controle de fluxo (IF) ---
    struct InfoIF {
        std::string labelFim;        // label para o fim do IF/ELSE
        std::string labelElse;       // label para o ELSE (vazio se no tem ELSE)
        TokenId operadorRelacional;  // operador usado na condio
        bool condicaoAvaliada;       // se a condio j foi avaliada
        bool temElse;                // se este IF tem ELSE
    };
    std::vector<InfoIF> pilhaIFs;    // pilha para IFs aninhados
    InfoIF ultimoIFRemovido;         // guarda o ltimo IF removido (para ELSE)
    bool esperandoElse = false;      // indica que fechamos } do IF e podemos ter ELSE

    // --- controle de fluxo (WHILE) ---
    struct InfoWHILE {
        std::string labelInicio;     // label para voltar (incio do loop)
        std::string labelFim;        // label para sair do loop
        TokenId operadorRelacional;  // operador usado na condio
        bool condicaoAvaliada;       // se a condio j foi avaliada
    };
    std::vector<InfoWHILE> pilhaWhiles;  // pilha para WHILEs aninhados

    // --- controle de fluxo (DO-WHILE) ---
    struct InfoDOWHILE {
        std::string labelInicio;     // label para voltar (incio do loop)
        TokenId operadorRelacional;  // operador usado na condio
        bool condicaoAvaliada;       // se a condio j foi avaliada
    };
    std::vector<InfoDOWHILE> pilhaDoWhiles;  // pilha para DO-WHILEs aninhados

    // --- controle de fluxo (FOR) ---
    struct InfoFOR {
        std::string labelInicio;     // label do incio do loop (onde testa condio)
        std::string labelFim;        // label do fim do loop
        TokenId operadorRelacional;  // operador usado na condio
        bool condicaoAvaliada;       // se a condio j foi avaliada
        bool emIncremento;           // se estamos processando o incremento
        bool incrementoProcessado;   // se o incremento j foi processado
        std::string varIncremento;   // varivel do incremento (ex: i)
        std::string operacaoInc;     // operao do incremento (ex: "+")
        int valorInc;                // valor do incremento (ex: 1)
    };
    std::vector<InfoFOR> pilhaFors;  // pilha para FORs aninhados

    // Guardar temporariamente o incremento do FOR
    std::string forIncrementoVar;
    std::string forIncrementoOp;
    int forIncrementoValor;
};

#endif // SEMANTICO_H
