#ifndef GERADORCODIGO_H
#define GERADORCODIGO_H

#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

class GeradorCodigo
{
public:
    GeradorCodigo();

    std::string obterCodigo() const;
    void limpar();

    // Declaraes (.data)
    void declararVariavel(const std::string& nome, int valorInicial = 0);
    void declararVetor(const std::string& nome, int tamanho);

    // Atribuies e Expresses
    void iniciarAtribuicao(const std::string& nomeVar);
    void finalizarAtribuicao();

    void carregarValor(const std::string& valor, bool ehLiteral);
    void carregarVariavel(const std::string& nome);
    void carregarLiteral(int valor);

    // Operaes aritmticas
    void gerarOperacao(const std::string& operador, const std::string& operando, bool ehLiteral);
    void adicionarComVariavel(const std::string& var);
    void adicionarComLiteral(int valor);
    void subtrairComVariavel(const std::string& var);
    void subtrairComLiteral(int valor);

    // Vetores
    void carregarVetor(const std::string& nomeVet, const std::string& indice, bool indiceEhLiteral);
    void atribuirVetor(const std::string& nomeVet, const std::string& indice, bool indiceEhLiteral);

    // ndices com expresses calculadas (ex: a[i+1])
    void carregarVetorComIndiceCalculado(const std::string& nomeVet);
    void atribuirVetorComIndiceCalculado(const std::string& nomeVet);

    // Entrada/Sada
    void gerarLeitura(const std::string& nomeVar);
    void gerarLeituraVetor(const std::string& nomeVet, const std::string& indice, bool indiceEhLiteral);
    void gerarEscrita(const std::string& valor, bool ehLiteral);
    void gerarEscritaVariavel(const std::string& nomeVar);
    void gerarEscritaLiteral(int valor);

    // Estruturas de Controle
    std::string gerarLabelIf();
    void iniciarCondicao();
    void gerarDesvioSeNao(const std::string& operador, const std::string& labelFalso);
    void gerarDesvioFimSe(const std::string& labelFim);
    void colocarLabel(const std::string& label);

    std::string gerarLabelWhile();
    void gerarDesvioWhile(const std::string& operador, const std::string& labelFim);
    void gerarSaltoInicio(const std::string& labelInicio);

    std::string gerarLabelFor();
    void iniciarFor(const std::string& varControle, int valorInicial);
    void gerarTesteFor(const std::string& varControle, int valorFinal, const std::string& labelFim);
    void incrementarFor(const std::string& varControle, int passo);

    // Comparaes
    void compararMaior();
    void compararMenor();
    void compararMaiorIgual();
    void compararMenorIgual();
    void compararIgual();
    void compararDiferente();

    // Preparar operandos para comparao
    void prepararComparacao();
    void executarComparacao();

    // Controle de programa
    void gerarHalt();

    // Funes (T6)
    void iniciarFuncao(const std::string& nomeFuncao);
    void finalizarFuncao();
    void gerarChamadaFuncao(const std::string& nomeFuncao);
    void gerarReturn();           // Retorna valor do ACC
    void gerarReturnVoid();       // Retorna 0 (funo void)
    void gerarJumpMain();
    std::string obterLabelFuncao(const std::string& nomeFuncao) const;

    // Parmetros (T6)
    void copiarParametro(const std::string& varOrigem, const std::string& varDestino);
    std::string obterNomeParametro(const std::string& nomeParam, const std::string& nomeFuncao) const;

    // Temporrios
    std::string obterTempOp1() const { return "1000"; }
    std::string obterTempOp2() const { return "1001"; }
    std::string obterTempAtrib() const { return "1002"; }

    void marcarOperadorPendente(const std::string& op) {
        operadorPendente = op;
    }

    // Verifica se a varivel j foi declarada (.data)
    bool jaDeclarada(const std::string& nome) const {
        return variaveisDeclaradas.find(nome) != variaveisDeclaradas.end();
    }

    // Estado pblico usado pelo Semantico
    bool primeiroOperando;
    std::string operadorPendente;

    // Emitir cdigo diretamente (para alguns casos especiais)
    void emitir(const std::string& instrucao, const std::string& operando);

private:
    std::ostringstream secaoData;
    std::ostringstream secaoText;

    std::unordered_set<std::string> variaveisDeclaradas;
    std::unordered_map<std::string, int> tamanhoVetores;

    int contadorLabels = 0;
    int contadorIf = 0;
    int contadorWhile = 0;
    int contadorFor = 0;

    // Estado de atribuio
    std::string varAtribuicaoAtual;
    bool emAtribuicao = false;

    // Helpers internos
    void emitir(const std::string& instrucao);
    void emitirComentario(const std::string& comentario);
    std::string novoLabel(const std::string& prefixo);
};

#endif
