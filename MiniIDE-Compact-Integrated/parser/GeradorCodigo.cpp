#include "GeradorCodigo.h"
#include <iostream>

//  CONSTRUTOR / RESET

GeradorCodigo::GeradorCodigo()
    : contadorLabels(0)
    , contadorIf(0)
    , contadorWhile(0)
    , contadorFor(0)
    , emAtribuicao(false)
    , primeiroOperando(true)
{
}

std::string GeradorCodigo::obterCodigo() const
{
    std::ostringstream resultado;

    resultado << ".data\n";
    resultado << secaoData.str();

    resultado << "\n.text\n";
    resultado << "_PRINCIPAL:\n";
    resultado << secaoText.str();

    return resultado.str();
}

void GeradorCodigo::limpar()
{
    secaoData.str("");
    secaoData.clear();
    secaoText.str("");
    secaoText.clear();
    variaveisDeclaradas.clear();
    tamanhoVetores.clear();

    contadorLabels = 0;
    contadorIf = 0;
    contadorWhile = 0;
    contadorFor = 0;

    emAtribuicao = false;
    primeiroOperando = true;
    varAtribuicaoAtual.clear();
    operadorPendente.clear();
}

//  DECLARAES (.data)

void GeradorCodigo::declararVariavel(const std::string& nome, int valorInicial)
{
    if (variaveisDeclaradas.find(nome) != variaveisDeclaradas.end())
        return;

    secaoData << nome << ": " << valorInicial << "\n";
    variaveisDeclaradas.insert(nome);
}

void GeradorCodigo::declararVetor(const std::string& nome, int tamanho)
{
    if (variaveisDeclaradas.find(nome) != variaveisDeclaradas.end())
        return;

    secaoData << nome << ": ";
    for (int i = 0; i < tamanho; ++i) {
        secaoData << "0";
        if (i < tamanho - 1) secaoData << " ";
    }
    secaoData << "\n";

    variaveisDeclaradas.insert(nome);
    tamanhoVetores[nome] = tamanho;
}

//  ATRIBUIO / EXPRESSES

void GeradorCodigo::iniciarAtribuicao(const std::string& nomeVar)
{
    varAtribuicaoAtual = nomeVar;
    emAtribuicao = true;
    primeiroOperando = true;
    operadorPendente.clear();
}

void GeradorCodigo::finalizarAtribuicao()
{
    if (emAtribuicao && !varAtribuicaoAtual.empty()) {
        emitir("STO", varAtribuicaoAtual);
    }
    emAtribuicao = false;
    varAtribuicaoAtual.clear();
    primeiroOperando = true;
    operadorPendente.clear();
}

//  Carregar valores

void GeradorCodigo::carregarValor(const std::string& valor, bool ehLiteral)
{
    if (ehLiteral)
        carregarLiteral(std::stoi(valor));
    else
        carregarVariavel(valor);
}

void GeradorCodigo::carregarVariavel(const std::string& nome)
{
    if (primeiroOperando) {
        emitir("LD", nome);
        primeiroOperando = false;
    } else {
        if (operadorPendente == "+") {
            emitir("ADD", nome);
        } else if (operadorPendente == "-") {
            emitir("SUB", nome);
        } else {
            emitir("LD", nome);
        }
        operadorPendente.clear();
    }
}

void GeradorCodigo::carregarLiteral(int valor)
{
    if (primeiroOperando) {
        emitir("LDI", std::to_string(valor));
        primeiroOperando = false;
    } else {
        if (operadorPendente == "+") {
            emitir("ADDI", std::to_string(valor));
        } else if (operadorPendente == "-") {
            emitir("SUBI", std::to_string(valor));
        } else {
            emitir("LDI", std::to_string(valor));
        }
        operadorPendente.clear();
    }
}

//  Operaes aritmticas

void GeradorCodigo::gerarOperacao(const std::string& operador,
                                  const std::string& /*operando*/,
                                  bool /*ehLiteral*/)
{
    // aqui s marcamos o operador; a aplicao real acontece
    // quando o prximo operando for carregado
    operadorPendente = operador;
}

void GeradorCodigo::adicionarComVariavel(const std::string& var)
{
    emitir("ADD", var);
}

void GeradorCodigo::adicionarComLiteral(int valor)
{
    emitir("ADDI", std::to_string(valor));
}

void GeradorCodigo::subtrairComVariavel(const std::string& var)
{
    emitir("SUB", var);
}

void GeradorCodigo::subtrairComLiteral(int valor)
{
    emitir("SUBI", std::to_string(valor));
}

//  VETORES

void GeradorCodigo::carregarVetor(const std::string& nomeVet,
                                  const std::string& indice,
                                  bool indiceEhLiteral)
{
    if (primeiroOperando) {
        // primeiro operando da expresso: s carrega o vetor
        if (indiceEhLiteral)
            emitir("LDI", indice);
        else
            emitir("LD", indice);

        emitir("STO", "$indr");
        emitir("LDV", nomeVet);
        primeiroOperando = false;
    } else {
        emitir("STO", obterTempOp1());

        if (indiceEhLiteral)
            emitir("LDI", indice);
        else
            emitir("LD", indice);

        emitir("STO", "$indr");
        emitir("LDV", nomeVet);
        emitir("STO", obterTempOp2());

        emitir("LD", obterTempOp1());
        if (operadorPendente == "+") {
            emitir("ADD", obterTempOp2());
        } else if (operadorPendente == "-") {
            emitir("SUB", obterTempOp2());
        }
        operadorPendente.clear();
    }
}

void GeradorCodigo::atribuirVetor(const std::string& nomeVet,
                                  const std::string& indice,
                                  bool indiceEhLiteral)
{
    // salva o resultado da expresso em um temporrio
    emitir("STO", obterTempAtrib());

    // carrega o ndice no registrador de endereamento
    if (indiceEhLiteral)
        emitir("LDI", indice);
    else
        emitir("LD", indice);

    emitir("STO", "$indr");

    // armazena no vetor
    emitir("LD", obterTempAtrib());
    emitir("STOV", nomeVet);
}

//  Vetor com ndice j calculado (expresso)

void GeradorCodigo::carregarVetorComIndiceCalculado(const std::string& nomeVet)
{
    if (primeiroOperando) {
        // indice j est no acumulador
        emitir("STO", "$indr");
        emitir("LDV", nomeVet);
        primeiroOperando = false;
    } else {
        emitir("STO", obterTempOp1());

        emitir("STO", "$indr");
        emitir("LDV", nomeVet);
        emitir("STO", obterTempOp2());

        emitir("LD", obterTempOp1());
        if (operadorPendente == "+") {
            emitir("ADD", obterTempOp2());
        } else if (operadorPendente == "-") {
            emitir("SUB", obterTempOp2());
        }
        operadorPendente.clear();
    }
}

void GeradorCodigo::atribuirVetorComIndiceCalculado(const std::string& nomeVet)
{
    // resultado da expresso j est no acumulador
    emitir("STO", obterTempAtrib());

    // indice j foi calculado antes e est em $indr
    emitir("LD", obterTempAtrib());
    emitir("STOV", nomeVet);
}

//  ENTRADA / SADA

void GeradorCodigo::gerarLeitura(const std::string& nomeVar)
{
    emitir("LD", "$in_port");
    emitir("STO", nomeVar);
}

void GeradorCodigo::gerarLeituraVetor(const std::string& nomeVet, const std::string& indice, bool indiceEhLiteral)
{
    // l valor
    emitir("LD", "$in_port");
    emitir("STO", obterTempAtrib());

    // configura ndice
    if (indiceEhLiteral)
        emitir("LDI", indice);
    else
        emitir("LD", indice);

    emitir("STO", "$indr");

    // grava no vetor
    emitir("LD", obterTempAtrib());
    emitir("STOV", nomeVet);
}

void GeradorCodigo::gerarEscrita(const std::string& valor, bool ehLiteral)
{
    if (ehLiteral)
        gerarEscritaLiteral(std::stoi(valor));
    else
        gerarEscritaVariavel(valor);
}

void GeradorCodigo::gerarEscritaVariavel(const std::string& nomeVar)
{
    emitir("LD", nomeVar);
    emitir("STO", "$out_port");
}

void GeradorCodigo::gerarEscritaLiteral(int valor)
{
    emitir("LDI", std::to_string(valor));
    emitir("STO", "$out_port");
}

//  ESTRUTURAS DE CONTROLE

std::string GeradorCodigo::gerarLabelIf()
{
    return "IF" + std::to_string(++contadorIf);
}

std::string GeradorCodigo::gerarLabelWhile()
{
    return "WHILE" + std::to_string(++contadorWhile);
}

std::string GeradorCodigo::gerarLabelFor()
{
    return "FOR" + std::to_string(++contadorFor);
}

void GeradorCodigo::iniciarCondicao()
{
    primeiroOperando = true;
}

void GeradorCodigo::gerarDesvioSeNao(const std::string& operador,
                                     const std::string& labelFalso)
{

    if (operador == ">") {
        emitir("BLE", labelFalso);   // salta se <= 0
    } else if (operador == "<") {
        emitir("BGE", labelFalso);   // salta se >= 0
    } else if (operador == ">=") {
        emitir("BLT", labelFalso);   // salta se < 0
    } else if (operador == "<=") {
        emitir("BGT", labelFalso);   // salta se > 0
    } else if (operador == "==") {
        emitir("BNE", labelFalso);   // salta se != 0
    } else if (operador == "!=") {
        emitir("BEQ", labelFalso);   // salta se == 0
    }
}

void GeradorCodigo::gerarDesvioWhile(const std::string& operador,
                                     const std::string& labelFim)
{
    gerarDesvioSeNao(operador, labelFim);
}

void GeradorCodigo::gerarDesvioFimSe(const std::string& labelFim)
{
    emitir("JMP", labelFim);
}

void GeradorCodigo::gerarSaltoInicio(const std::string& labelInicio)
{
    emitir("JMP", labelInicio);
}

void GeradorCodigo::colocarLabel(const std::string& label)
{
    secaoText << label << ":\n";
}

//  Comparcaes (prepara para BE/BLT/BGT...)

void GeradorCodigo::prepararComparacao()
{
    // Salva o primeiro operando se no for o primeiro da expresso
    if (!primeiroOperando) {
        emitir("STO", obterTempOp1());
    }
}

void GeradorCodigo::executarComparacao()
{
    // Salva o segundo operando
    emitir("STO", obterTempOp2());

    // Carrega o primeiro operando e faz a subtrao
    emitir("LD", obterTempOp1());
    emitir("SUB", obterTempOp2());
}

void GeradorCodigo::compararMaior()
{
    executarComparacao();
}

void GeradorCodigo::compararMenor()
{
    executarComparacao();
}

void GeradorCodigo::compararMaiorIgual()
{
    executarComparacao();
}

void GeradorCodigo::compararMenorIgual()
{
    executarComparacao();
}

void GeradorCodigo::compararIgual()
{
    executarComparacao();
}

void GeradorCodigo::compararDiferente()
{
    executarComparacao();
}

//  FOR

void GeradorCodigo::iniciarFor(const std::string& varControle, int valorInicial)
{
    emitir("LDI", std::to_string(valorInicial));
    emitir("STO", varControle);
}

void GeradorCodigo::gerarTesteFor(const std::string& varControle,
                                  int valorFinal,
                                  const std::string& labelFim)
{
    emitir("LD", varControle);
    emitir("STO", obterTempOp1());
    emitir("LDI", std::to_string(valorFinal));
    emitir("STO", obterTempOp2());
    emitir("LD", obterTempOp1());
    emitir("SUB", obterTempOp2());
    emitir("BGT", labelFim); // se var > final, sai do loop
}

void GeradorCodigo::incrementarFor(const std::string& varControle, int passo)
{
    emitir("LD", varControle);
    emitir("ADDI", std::to_string(passo));
    emitir("STO", varControle);
}

//  CONTROLE GERAL

void GeradorCodigo::gerarHalt()
{
    emitir("HLT", "0");
}

//  FUNES (T6)

void GeradorCodigo::iniciarFuncao(const std::string& nomeFuncao)
{
    // Gerar label F_nomeFuncao:
    std::string label = obterLabelFuncao(nomeFuncao);
    colocarLabel(label);
}

void GeradorCodigo::finalizarFuncao()
{
    // Gerar RETURN 0
    emitir("RETURN", "0");
}

void GeradorCodigo::gerarChamadaFuncao(const std::string& nomeFuncao)
{
    // Gerar CALL F_nomeFuncao
    std::string label = obterLabelFuncao(nomeFuncao);
    emitir("CALL", label);
}

void GeradorCodigo::gerarReturn()
{
    // Gerar RETURN (retorna o que est no ACC)
    emitir("RETURN");
}

void GeradorCodigo::gerarReturnVoid()
{
    // Gerar RETURN 0 (funo void)
    emitir("RETURN", "0");
}

void GeradorCodigo::gerarJumpMain()
{
    // Gerar JMP main no incio do programa
    emitir("JMP", "main");
}

std::string GeradorCodigo::obterLabelFuncao(const std::string& nomeFuncao) const
{
    return "F_" + nomeFuncao;
}

//  PARMETROS (T6)

void GeradorCodigo::copiarParametro(const std::string& varOrigem, const std::string& varDestino)
{
    // Copiar valor de varOrigem para varDestino
    // LD varOrigem / STO varDestino
    emitir("LD", varOrigem);
    emitir("STO", varDestino);
}

std::string GeradorCodigo::obterNomeParametro(const std::string& nomeParam, const std::string& nomeFuncao) const
{
    // Formato: nomeParam_nomeFuncao
    return nomeParam + "_" + nomeFuncao;
}

//  HELPERS

void GeradorCodigo::emitir(const std::string& instrucao)
{
    secaoText << instrucao << "\n";
}

void GeradorCodigo::emitir(const std::string& instrucao, const std::string& operando)
{
    secaoText << instrucao << " " << operando << "\n";
}

void GeradorCodigo::emitirComentario(const std::string& comentario)
{
    secaoText << "; " << comentario << "\n";
}

std::string GeradorCodigo::novoLabel(const std::string& prefixo)
{
    return prefixo + std::to_string(++contadorLabels);
}
