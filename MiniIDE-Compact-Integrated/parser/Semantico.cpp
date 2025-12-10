// Semantico.cpp
#include "Semantico.h"
#include "Constants.h"
#include "SemanticTable.h"
#include "SemanticError.h"
#include <algorithm>  // Para std::sort se necessário
#include <algorithm>  // Para std::sort

//  helpers de tipo
int Semantico::tipoStrToEnum(const std::string& t) const {
    if (t == "Inteiro")   return 0;
    if (t == "Real")      return 1;
    if (t == "Caractere") return 2;
    if (t == "String")    return 3;
    if (t == "Booleano")  return 4;
    if (t == "Void")      return 5;  // Adicionar void
    return -1;
}

int Semantico::tipoDeTokenLiteral(TokenId id) const {
    switch (id) {
    case t_LIT_INT_DECIMAIS:
    case t_LIT_INT_BINARIO:
    case t_LIT_HEXA:   return 0;
    case t_LIT_FLOAT:  return 1;
    case t_LIT_CARAC:  return 2;
    case t_LIT_STRING: return 3;
    default:           return -1;
    }
}

// Helper: converter tipo int para string
std::string tipoEnumParaStr(int tipo) {
    switch (tipo) {
    case 0: return "Inteiro";
    case 1: return "Real";
    case 2: return "Caractere";
    case 3: return "String";
    case 4: return "Booleano";
    case 5: return "Void";
    default: return "desconhecido";
    }
}

Semantico::Semantico()
{
    pilha.push_back(Escopo{"global", {}});
}

// Variáveis para salvar estado ao processar vetores
static std::string operadorVetorSalvo = "";
static bool vetorEraSegundoOperando = false;

void Semantico::executeAction(int /*action*/, const Token *token)
{
    if (!token) return;

    TokenId id = token->getId();
    std::string lexema = token->getLexeme();

    // VERIFICAR PRIMEIRO: Se esperávamos ELSE mas não veio
    if (esperandoElse && id != t_ELSE) {
        // Não teve ELSE, colocar labelElse aqui
        gerador.colocarLabel(ultimoIFRemovido.labelElse);
        esperandoElse = false;
    }

    //  CAPTURA PRIORITÁRIA
    // 1) Tamanho de vetor na declaração: int v[2]
    if (inVarDecl && !ultimoIdDeclarado.empty() && id == t_LIT_INT_DECIMAIS
        && !lendoTamanhoVetor && !atribEmCurso)
    {
        vetDeclTam = std::stoi(lexema);
        vetDeclEmCurso = true;
        vetDeclNome = ultimoIdDeclarado;
        lendoTamanhoVetor = true;

        if (auto s = obterSimbolo(ultimoIdDeclarado)) {
            s->vet = true;
        }

        ultimoToken = id;
        return;
    }

    if (lendoTamanhoVetor && id == t_LIT_INT_DECIMAIS) {
        vetDeclTam = std::stoi(lexema);
        ultimoToken = id;
        return;
    }

    // 2) Durante leitura de índice de vetor: v[exp]
    if (lendoIndiceVet) {
        if (id == t_LIT_INT_DECIMAIS) {
            int valor = std::stoi(lexema);
            gerador.carregarLiteral(valor);
            ultimoToken = id;
            return;
        }
        if (id == t_ID) {
            gerador.carregarVariavel(lexema);
            ultimoToken = id;
            return;
        }
        if (id == t_OP_SUM) {
            gerador.marcarOperadorPendente("+");
            ultimoToken = id;
            return;
        }
        if (id == t_OP_MIN) {
            gerador.marcarOperadorPendente("-");
            ultimoToken = id;
            return;
        }
        if (id == t_OP_MULT || id == t_OP_DIV) {
            ultimoToken = id;
            return;
        }
        // ']' cai no switch normalmente
    }

    // PROCESSAMENTO POR TOKEN

    switch (id)
    {
    //  Tipos
    case t_INT:
    case t_FLOAT:
    case t_DECIMAL:
    case t_STRING:
    case t_BOOL:
    case t_CHAR:
    case t_VOID:  // Adicionar suporte para void (funções)
        inVarDecl = true;
        tipoAtual = tokenToString(id);
        dimsDecl = 0;
        ultimoIdDeclarado.clear();
        vetDeclEmCurso = false;
        vetDeclNome.clear();
        vetDeclTam = -1;
        break;

    //  ESCREVA
    case t_ESCREVA:
        saidaEmCurso = true;
        exprEmCurso = true;
        exprTipoAcumulado = -1;
        exprOpPendente = OP_NONE;
        atribEmCurso = false;
        initEmDeclaracao = false;
        break;

    //  IF
    case t_IF:
    {
        // Criar novo IF e gerar labels
        InfoIF novoIF;
        std::string baseLabel = gerador.gerarLabelIf();
        novoIF.labelElse = baseLabel + "_ELSE";  // onde pular se condição falsa
        novoIF.labelFim = baseLabel + "_FIM";     // onde pular no final do IF (se houver ELSE)
        novoIF.condicaoAvaliada = false;
        novoIF.operadorRelacional = EPSILON;
        novoIF.temElse = false;
        pilhaIFs.push_back(novoIF);

        // Preparar para avaliar condição
        gerador.iniciarCondicao();
        exprEmCurso = true;
        exprTipoAcumulado = -1;
        exprOpPendente = OP_NONE;
        break;
    }

    //  ELSE
    case t_ELSE:
    {

        // Limpar flag pois encontramos o ELSE
        esperandoElse = false;

        // 1 Gerar JMP para pular o ELSE (ir para labelFim)
        gerador.gerarDesvioFimSe(ultimoIFRemovido.labelFim);

        // 2 Colocar label do ELSE (onde o desvio condicional aponta se falso)
        gerador.colocarLabel(ultimoIFRemovido.labelElse);

        // 3 Adicionar de volta à pilha, mas marcando que tem ELSE
        ultimoIFRemovido.temElse = true;
        pilhaIFs.push_back(ultimoIFRemovido);

        break;
    }

    case t_RETURN:
    {
        // Verificar se função void tem return com valor
        if (tipoRetornoFuncaoAtual == "Void") {
        }

        inVarDecl = false;
        ultimoIdDeclarado.clear();

        emReturn = true;
        exprEmCurso = true;
        exprTipoAcumulado = -1;
        exprOpPendente = OP_NONE;
        break;
    }

    //  WHILE
    case t_WHILE:
    {
        // Verificar se é um WHILE normal ou parte de DO-WHILE
        if (!pilhaDoWhiles.empty()) {
            // É o WHILE de um DO-WHILE

            InfoDOWHILE& doWhileAtual = pilhaDoWhiles.back();

            // Preparar para avaliar condição
            gerador.iniciarCondicao();
            exprEmCurso = true;
            exprTipoAcumulado = -1;
            exprOpPendente = OP_NONE;
        } else {
            // É um WHILE normal
            InfoWHILE novoWhile;
            std::string baseLabel = gerador.gerarLabelWhile();
            novoWhile.labelInicio = baseLabel;           // WHILE1
            novoWhile.labelFim = baseLabel + "_FIM";     // WHILE1_FIM
            novoWhile.condicaoAvaliada = false;
            novoWhile.operadorRelacional = EPSILON;
            pilhaWhiles.push_back(novoWhile);

            // Colocar label de início (onde volta o loop)
            gerador.colocarLabel(novoWhile.labelInicio);

            // Preparar para avaliar condição
            gerador.iniciarCondicao();
            exprEmCurso = true;
            exprTipoAcumulado = -1;
            exprOpPendente = OP_NONE;
        }
        break;
    }

    //  DO (do-while)
    case t_DO:
    {
        InfoDOWHILE novoDoWhile;
        std::string baseLabel = gerador.gerarLabelWhile();
        novoDoWhile.labelInicio = baseLabel;
        novoDoWhile.condicaoAvaliada = false;
        novoDoWhile.operadorRelacional = EPSILON;
        pilhaDoWhiles.push_back(novoDoWhile);
        gerador.colocarLabel(novoDoWhile.labelInicio);

        break;
    }

    //  FOR
    case t_FOR:
    {
        // Criar novo FOR e gerar labels
        InfoFOR novoFor;
        std::string baseLabel = gerador.gerarLabelFor();
        novoFor.labelInicio = baseLabel;         // FOR1
        novoFor.labelFim = baseLabel + "_FIM";   // FOR1_FIM
        novoFor.condicaoAvaliada = false;
        novoFor.emIncremento = false;
        novoFor.incrementoProcessado = false;
        novoFor.operadorRelacional = EPSILON;
        pilhaFors.push_back(novoFor);

        // NÃO colocar label aqui - será colocado após a inicialização
        break;
    }

    //  '['
    case t_COLCHETE_ABRE:
    {
        // DECLARAÇÃO: int v[...]
        if (inVarDecl && !ultimoIdDeclarado.empty() && !atribEmCurso) {
            ++dimsDecl;
            vetDeclEmCurso = true;
            vetDeclNome = ultimoIdDeclarado;
            vetDeclTam = -1;
            lendoTamanhoVetor = true;

            if (auto s = obterSimbolo(ultimoIdDeclarado)) {
                if (dimsDecl >= 1) s->vet = true;
                if (dimsDecl >= 2) s->matriz = true;
            }
            break;
        }

        // USO: v[...]
        if (!idPendente.empty() && (!inVarDecl || atribEmCurso)) {
            vetUso.nome = idPendente;
            idPendente.clear();
            lendoIndiceVet = true;

            operadorVetorSalvo = gerador.operadorPendente;
            vetorEraSegundoOperando = !gerador.primeiroOperando;

            if (!gerador.primeiroOperando && (exprEmCurso || atribEmCurso)) {
                gerador.emitir("STO", gerador.obterTempOp1());
            }

            gerador.primeiroOperando = true;
            gerador.operadorPendente = "";
        }
        break;
    }

    //  ']'
    case t_COLCHETE_FECHA:
    {
        if (lendoTamanhoVetor) {
            lendoTamanhoVetor = false;
            break;
        }

        if (lendoIndiceVet) {
            lendoIndiceVet = false;
            // índice calculado no acumulador → $indr
            gerador.emitir("STO", "$indr");

            if (!lhsVetAtivo && !vetUso.nome.empty() && (exprEmCurso || atribEmCurso)) {

                if (!vetorEraSegundoOperando) {
                    gerador.emitir("LDV", vetUso.nome);
                    gerador.primeiroOperando = false;
                } else {
                    gerador.emitir("LDV", vetUso.nome);
                    gerador.emitir("STO", gerador.obterTempOp2());
                    gerador.emitir("LD", gerador.obterTempOp1());

                    if (operadorVetorSalvo == "+") {
                        gerador.emitir("ADD", gerador.obterTempOp2());
                    } else if (operadorVetorSalvo == "-") {
                        gerador.emitir("SUB", gerador.obterTempOp2());
                    }
                }

                if (auto s = obterSimbolo(vetUso.nome)) {
                    int tBase = tipoStrToEnum(s->tipo);
                    if (exprTipoAcumulado == -1) {
                        exprTipoAcumulado = tBase;
                    }
                }
                vetUso = {};
                operadorVetorSalvo = "";
                vetorEraSegundoOperando = false;
            }
        }
        break;
    }

    //  '='
    case t_OP_ATRIB:
    {
        // v[i] = ...
        if (ultimoToken == t_COLCHETE_FECHA && !vetUso.nome.empty()) {
            vetLHS = vetUso;
            vetUso = {};
            lhsVetAtivo = true;
            atribEmCurso = true;
            exprEmCurso = true;
            exprTipoAcumulado = -1;
            exprOpPendente = OP_NONE;
            idPendente.clear();
            lhsEmCurso.clear();
            break;
        }

        // int a = ...
        if (inVarDecl && !ultimoIdDeclarado.empty()) {
            // NÃO declarar aqui - já foi declarado em declararIdentificador
            lhsEmCurso = ultimoIdDeclarado;
            std::string nomeUsar = ultimoIdDeclarado;
            if (auto s = obterSimbolo(ultimoIdDeclarado)) {
                if (!s->nomeCodigo.empty()) nomeUsar = s->nomeCodigo;
            }
            initEmDeclaracao = true;
            gerador.iniciarAtribuicao(nomeUsar);
        }
        // a = ...
        else if (!idPendente.empty()) {
            lhsEmCurso = idPendente;
            if (pilhaFors.empty() || !pilhaFors.back().emIncremento || pilhaFors.back().incrementoProcessado) {
                std::string nomeUsar = idPendente;
                if (auto s = obterSimbolo(idPendente)) {
                    if (!s->nomeCodigo.empty()) nomeUsar = s->nomeCodigo;
                }
                gerador.iniciarAtribuicao(nomeUsar);
            }
        } else if (!ultimoIdLido.empty()) {
            lhsEmCurso = ultimoIdLido;
            if (pilhaFors.empty() || !pilhaFors.back().emIncremento || pilhaFors.back().incrementoProcessado) {
                std::string nomeUsar = ultimoIdLido;
                if (auto s = obterSimbolo(ultimoIdLido)) {
                    if (!s->nomeCodigo.empty()) nomeUsar = s->nomeCodigo;
                }
                gerador.iniciarAtribuicao(nomeUsar);
            }
        }

        atribEmCurso = true;
        idPendente.clear();
        exprEmCurso = true;
        exprTipoAcumulado = -1;
        exprOpPendente = OP_NONE;
        saidaEmCurso = false;
        break;
    }

    //  Operadores
    case t_OP_SUM:
        if (!pilhaFors.empty() && pilhaFors.back().emIncremento && !pilhaFors.back().incrementoProcessado && !lhsEmCurso.empty()) {
            pilhaFors.back().operacaoInc = "+";
            pilhaFors.back().varIncremento = lhsEmCurso;
        }
        exprOpPendente = OP_SUM; exprEmCurso = true;
        gerador.marcarOperadorPendente("+");
        break;

    case t_OP_MIN:
        if (!pilhaFors.empty() && pilhaFors.back().emIncremento && !pilhaFors.back().incrementoProcessado && !lhsEmCurso.empty()) {
            pilhaFors.back().operacaoInc = "-";
            pilhaFors.back().varIncremento = lhsEmCurso;
        }
        exprOpPendente = OP_SUB; exprEmCurso = true;
        gerador.marcarOperadorPendente("-");
        break;

    case t_OP_MULT:
        exprOpPendente = OP_MUL; exprEmCurso = true;
        break;

    case t_OP_DIV:
        exprOpPendente = OP_DIV; exprEmCurso = true;
        break;

    case t_OP_MOD:
        exprOpPendente = OP_MOD; exprEmCurso = true;
        break;

    case t_REL_MAIOR:
    case t_REL_MENOR:
    case t_REL_MAIORIG:
    case t_REL_MENORIG:
    case t_REL_IGUAL:
    case t_REL_DIF:
    {
        // Salvar o primeiro operando se já há valor no acumulador
        if (!gerador.primeiroOperando) {
            gerador.emitir("STO", gerador.obterTempOp1());
        }

        // Marcar que estamos em uma comparação
        emComparacao = true;
        operadorRelacional = id;
        exprOpPendente = OP_REL;
        exprEmCurso = true;

        // está dentro de um IF, salvar o operador
        if (!pilhaIFs.empty() && !pilhaIFs.back().condicaoAvaliada) {
            pilhaIFs.back().operadorRelacional = id;
        }

        // está dentro de um WHILE, salvar o operador
        if (!pilhaWhiles.empty() && !pilhaWhiles.back().condicaoAvaliada) {
            pilhaWhiles.back().operadorRelacional = id;
        }

        // está dentro de um DO-WHILE, salvar o operador
        if (!pilhaDoWhiles.empty() && !pilhaDoWhiles.back().condicaoAvaliada) {
            pilhaDoWhiles.back().operadorRelacional = id;
        }

        // está dentro de um FOR, salvar o operador
        if (!pilhaFors.empty() && !pilhaFors.back().condicaoAvaliada && !pilhaFors.back().emIncremento) {
            pilhaFors.back().operadorRelacional = id;
        }

        // Resetar flags para ler o segundo operando
        gerador.primeiroOperando = true;
        gerador.operadorPendente = "";
        break;
    }

    case t_LOG_AND:
        exprOpPendente = OP_AND; exprEmCurso = true;
        break;

    case t_LOG_OR:
        exprOpPendente = OP_OR;  exprEmCurso = true;
        break;

    //  ',' (Vírgula)
    case t_VIRGULA:
        if (inParamList) {
            inVarDecl = true;  // Próximo será um tipo
        }
        break;

    //  ';'
    case t_PONTO_VIRGULA:
    {
        if (emReturn) {
            // Validar se return tem expressão
            bool temExpressao = (exprTipoAcumulado != -1);

            if (tipoRetornoFuncaoAtual == "Void" && temExpressao) {
                throw SemanticError(
                    "Função 'void' não pode retornar valor.",
                    token->getPosition());
            }

            if (tipoRetornoFuncaoAtual != "Void" && !temExpressao) {
                throw SemanticError(
                    "Função '" + funcAtual + "' deve retornar valor do tipo '" +
                        tipoRetornoFuncaoAtual + "'.",
                    token->getPosition());
            }

            gerador.gerarReturn();
            teveReturnExplicito = true;
            emReturn = false;
            exprEmCurso = false;
            break;
        }

        if (lhsVetAtivo && !vetLHS.nome.empty()) {
            gerador.atribuirVetorComIndiceCalculado(vetLHS.nome);

            if (auto s = obterSimbolo(vetLHS.nome)) {
                marcarComoInicializada(vetLHS.nome);
                marcarComoUsada(vetLHS.nome, token->getPosition());
            }

            lhsVetAtivo = false;
            vetLHS = {};
            atribEmCurso = false;
            lhsEmCurso.clear();
        }
        else if (initEmDeclaracao && !lhsEmCurso.empty()) {
            if (auto s = obterSimbolo(lhsEmCurso)) {
                s->ini = true;
                gerador.finalizarAtribuicao();
            }
            initEmDeclaracao = false;
            atribEmCurso = false;
            lhsEmCurso.clear();
        }
        else if (inVarDecl && vetDeclEmCurso && vetDeclTam > 0) {
            gerador.declararVetor(vetDeclNome, vetDeclTam);
            vetDeclEmCurso = false;
            vetDeclTam = -1;
        }
        else if (inVarDecl && !ultimoIdDeclarado.empty()
                 && !vetDeclEmCurso && !initEmDeclaracao) {
            if (auto s = obterSimbolo(ultimoIdDeclarado)) {
                if (!s->func && s->nomeCodigo.empty()) {
                    gerador.declararVariavel(ultimoIdDeclarado, 0);
                }
            }
        }
        else if (atribEmCurso && !lhsEmCurso.empty()) {
            if (auto s = obterSimbolo(lhsEmCurso)) {
                marcarComoInicializada(lhsEmCurso);
                marcarComoUsada(lhsEmCurso, token->getPosition());
                if (pilhaFors.empty() || !pilhaFors.back().emIncremento || pilhaFors.back().incrementoProcessado) {
                    gerador.finalizarAtribuicao();
                }
            }
            atribEmCurso = false;
            lhsEmCurso.clear();
        }

        // FOR: Tratar os ponto-e-vírgulas do for (inicialização; condição; incremento)
        if (!pilhaFors.empty() && !pilhaFors.back().condicaoAvaliada) {
            InfoFOR& forAtual = pilhaFors.back();

            // Primeiro ';' - após inicialização (for (i = 0; ...))
            if (forAtual.operadorRelacional == EPSILON && !forAtual.emIncremento) {
                // Colocar label de início AGORA (após inicialização)
                gerador.colocarLabel(forAtual.labelInicio);
                // Preparar para ler a condição
                gerador.iniciarCondicao();
                exprEmCurso = true;
            }
            else if (!forAtual.emIncremento && forAtual.operadorRelacional != EPSILON) {
                // GERAR O DESVIO AGORA (antes de marcar emIncremento)
                gerador.gerarDesvioWhile(
                    tokenToOperadorString(forAtual.operadorRelacional),
                    forAtual.labelFim
                    );
                forAtual.condicaoAvaliada = true;

                // LIMPAR ESTADO DO GERADOR (pronto para o corpo do FOR)
                gerador.primeiroOperando = true;
                gerador.operadorPendente.clear();

                // Marcar que estamos no incremento agora
                forAtual.emIncremento = true;
                exprEmCurso = true;
            }
        }

        bool dentroDoFor = !pilhaFors.empty() && !pilhaFors.back().condicaoAvaliada;

        if (!dentroDoFor) {
            exprTipoAcumulado = -1;
            exprOpPendente = OP_NONE;
            exprEmCurso = false;
        }

        inVarDecl = false;
        tipoAtual.clear();
        ultimoIdDeclarado.clear();
        vetDeclNome.clear();
        idPendente.clear();
        dimsDecl = 0;
        break;
    }

    //  Blocos
    case t_CHAVES_ABRE:
        // Resetar flags de expressão ao entrar em novo bloco
        exprEmCurso = false;
        exprTipoAcumulado = -1;
        exprOpPendente = OP_NONE;

        if (forBraceSkip > 0) {
            --forBraceSkip;
        } else if (inFuncDecl && !funcScopeOpen) {
            // GERAR JMP main no início
            static bool primeiraFuncao = true;
            if (primeiraFuncao) {
                gerador.gerarJumpMain();
                primeiraFuncao = false;
            }

            // GERAR LABEL da função
            if (funcAtual == "main") {
                gerador.colocarLabel("main");
            } else {
                gerador.iniciarFuncao(funcAtual);
            }

            entrarEscopo(funcAtual);
            funcScopeOpen = true;
            teveReturnExplicito = false;

            // Guardar tipo de retorno da função
            if (auto f = obterSimbolo(funcAtual)) {
                tipoRetornoFuncaoAtual = f->tipo;
            }

            for (const auto& p : bufferParams) {
                Token fakeTok(t_ID, p.nome, token->getPosition());
                std::string tipoBk = tipoAtual;
                tipoAtual = p.tipo;
                declararIdentificador(&fakeTok);
                tipoAtual = tipoBk;
                if (auto sim = obterSimbolo(p.nome)) {
                    sim->param = true;
                    sim->pos = p.pos;
                    sim->ini = true;

                    // Guardar parâmetro permanentemente
                    FuncParam fp;
                    fp.nomeComPrefixo = sim->nomeCodigo;
                    fp.tipo = p.tipo;  // Guardar tipo do parâmetro
                    fp.pos = p.pos;
                    parametrosDasFuncoes[funcAtual].push_back(fp);
                }
            }
            bufferParams.clear();
        } else {
            entrarEscopo();
        }
        break;

    case t_CHAVES_FECHA:
    {
        // Antes de processar, verificar se tínhamos um IF esperando ELSE
        if (esperandoElse) {
            gerador.colocarLabel(ultimoIFRemovido.labelElse);
            esperandoElse = false;
        }

        if (!pilhaIFs.empty()) {
            ultimoIFRemovido = pilhaIFs.back();
            pilhaIFs.pop_back();

            if (ultimoIFRemovido.temElse) {
                gerador.colocarLabel(ultimoIFRemovido.labelFim);
                esperandoElse = false;
            } else {
                esperandoElse = true;
            }
        }
        // WHILE deve vir ANTES de FOR (mais interno primeiro)
        else if (!pilhaWhiles.empty()) {
            InfoWHILE whileAtual = pilhaWhiles.back();
            pilhaWhiles.pop_back();

            // Gerar JMP para voltar ao início do loop
            gerador.gerarSaltoInicio(whileAtual.labelInicio);

            // Colocar label de fim (para sair do loop)
            gerador.colocarLabel(whileAtual.labelFim);
        }
        // está fechando um bloco de FOR
        else if (!pilhaFors.empty()) {
            InfoFOR forAtual = pilhaFors.back();
            pilhaFors.pop_back();

            // Gerar código do incremento guardado
            if (!forAtual.varIncremento.empty()) {
                if (forAtual.operacaoInc == "+") {
                    gerador.emitir("LD", forAtual.varIncremento);
                    if (forAtual.valorInc == 1) {
                        gerador.emitir("ADDI", std::to_string(forAtual.valorInc));
                    } else {
                        gerador.emitir("LDI", std::to_string(forAtual.valorInc));
                        gerador.emitir("STO", "1002");
                        gerador.emitir("LD", forAtual.varIncremento);
                        gerador.emitir("ADD", "1002");
                    }
                    gerador.emitir("STO", forAtual.varIncremento);
                } else if (forAtual.operacaoInc == "-") {
                    gerador.emitir("LD", forAtual.varIncremento);
                    if (forAtual.valorInc == 1) {
                        gerador.emitir("SUBI", std::to_string(forAtual.valorInc));
                    } else {
                        gerador.emitir("LDI", std::to_string(forAtual.valorInc));
                        gerador.emitir("STO", "1002");
                        gerador.emitir("LD", forAtual.varIncremento);
                        gerador.emitir("SUB", "1002");
                    }
                    gerador.emitir("STO", forAtual.varIncremento);
                }
            }

            // Gerar JMP para voltar ao início do loop (onde testa condição)
            gerador.gerarSaltoInicio(forAtual.labelInicio);

            // Colocar label de fim (para sair do loop)
            gerador.colocarLabel(forAtual.labelFim);

            // Resetar estado do gerador (para código após o FOR)
            gerador.primeiroOperando = true;
            gerador.operadorPendente.clear();
        }

        if (!funcScopeOpen) {
            sairEscopo();
        } else {
            if (tipoRetornoFuncaoAtual != "Void" && !teveReturnExplicito) {
                throw SemanticError(
                    "Função '" + funcAtual + "' deve retornar valor do tipo '" +
                        tipoRetornoFuncaoAtual + "'.",
                    token->getPosition());
            }

            if (!teveReturnExplicito) {
                gerador.finalizarFuncao();
            }

            sairEscopo();
            funcScopeOpen = false;
            inFuncDecl = false;
            funcAtual.clear();
            tipoRetornoFuncaoAtual.clear();
            teveReturnExplicito = false;
        }
        break;
    }

    case t_PARENTESES_ABRE:
        if (inVarDecl && !ultimoIdDeclarado.empty()) {
            if (auto f = obterSimbolo(ultimoIdDeclarado)) {
                f->func = true;
            }
            funcAtual = ultimoIdDeclarado;
            inFuncDecl = true;
            inParamList = true;
            paramPos = 0;
            bufferParams.clear();
            inVarDecl = false;
            tipoAtual.clear();
            ultimoIdDeclarado.clear();
        }
        else if (ultimoToken == t_ID && !ultimoIdLido.empty()) {
            if (auto s = obterSimbolo(ultimoIdLido)) {
                if (s->func) {
                    funcChamada = ultimoIdLido;
                    coletandoArgumentos = true;
                    argumentosChamada.clear();
                    tiposArgumentos.clear();
                } else {
                    throw SemanticError(
                        "'" + ultimoIdLido + "' não é uma função.",
                        token->getPosition());
                }
            } else {
                throw SemanticError(
                    "Função '" + ultimoIdLido + "' não foi declarada.",
                    token->getPosition());
            }
        }
        break;

    case t_PARENTESES_FECHA:
        // CHAMADA DE FUNÇÃO: teste()
        if (!funcChamada.empty()) {
            // COPIAR ARGUMENTOS para parâmetros
            if (!argumentosChamada.empty() || !parametrosDasFuncoes[funcChamada].empty()) {
                // Buscar parâmetros da função no mapa
                auto it = parametrosDasFuncoes.find(funcChamada);
                if (it != parametrosDasFuncoes.end()) {
                    auto params = it->second;

                    // Ordenar por posição (garantir ordem correta)
                    std::sort(params.begin(), params.end(),
                              [](const FuncParam& a, const FuncParam& b) {
                                  return a.pos < b.pos;
                              });

                    // VALIDAR QUANTIDADE
                    if (argumentosChamada.size() != params.size()) {
                        throw SemanticError(
                            "Função '" + funcChamada + "' espera " +
                                std::to_string(params.size()) + " argumento(s), mas recebeu " +
                                std::to_string(argumentosChamada.size()) + ".",
                            token->getPosition());
                    }

                    // VALIDAR TIPOS
                    for (size_t i = 0; i < params.size(); i++) {
                        std::string tipoEsperado = params[i].tipo;
                        std::string tipoRecebido = tiposArgumentos[i];

                        if (tipoEsperado != tipoRecebido) {
                            throw SemanticError(
                                "Argumento " + std::to_string(i + 1) +
                                    " da função '" + funcChamada +
                                    "': esperado tipo '" + tipoEsperado +
                                    "', mas recebeu '" + tipoRecebido + "'.",
                                token->getPosition());
                        }
                    }

                    // Gerar LD/LDI arg / STO param
                    for (size_t i = 0; i < argumentosChamada.size() && i < params.size(); i++) {
                        std::string arg = argumentosChamada[i];
                        std::string param = params[i].nomeComPrefixo;

                        bool ehLiteral = !arg.empty() && (arg[0] >= '0' && arg[0] <= '9');
                        if (ehLiteral) {
                            gerador.carregarLiteral(std::stoi(arg));
                        } else {
                            gerador.carregarVariavel(arg);
                        }
                        gerador.emitir("STO", param);
                    }
                }
            }

            coletandoArgumentos = false;
            argumentosChamada.clear();
            tiposArgumentos.clear();  // Limpar tipos também
            gerador.gerarChamadaFuncao(funcChamada);

            if (atribEmCurso || exprEmCurso) {
            }

            funcChamada.clear();
        }

        if (inParamList) inParamList = false;

        // IF: Quando fecha o parênteses da condição, gerar desvio
        if (!pilhaIFs.empty() && !pilhaIFs.back().condicaoAvaliada) {
            InfoIF& ifAtual = pilhaIFs.back();

            if (ifAtual.operadorRelacional != EPSILON) {
                gerador.gerarDesvioSeNao(tokenToOperadorString(ifAtual.operadorRelacional), ifAtual.labelElse);
                ifAtual.condicaoAvaliada = true;
            }
        }

        // WHILE: Quando fecha o parênteses da condição, gerar desvio
        if (!pilhaWhiles.empty() && !pilhaWhiles.back().condicaoAvaliada) {
            InfoWHILE& whileAtual = pilhaWhiles.back();

            // Gerar desvio para sair do loop se condição for FALSA
            if (whileAtual.operadorRelacional != EPSILON) {
                gerador.gerarDesvioWhile(tokenToOperadorString(whileAtual.operadorRelacional), whileAtual.labelFim);
                whileAtual.condicaoAvaliada = true;
            }
        }

        // DO-WHILE: Quando fecha o parênteses da condição, gerar desvio
        if (!pilhaDoWhiles.empty() && !pilhaDoWhiles.back().condicaoAvaliada) {
            InfoDOWHILE& doWhileAtual = pilhaDoWhiles.back();

            if (doWhileAtual.operadorRelacional != EPSILON) {
                std::string op = tokenToOperadorString(doWhileAtual.operadorRelacional);

                // Gerar desvio DIRETO (salta se VERDADEIRO)
                if (op == ">") {
                    gerador.emitir("BGT", doWhileAtual.labelInicio);
                } else if (op == "<") {
                    gerador.emitir("BLT", doWhileAtual.labelInicio);
                } else if (op == ">=") {
                    gerador.emitir("BGE", doWhileAtual.labelInicio);
                } else if (op == "<=") {
                    gerador.emitir("BLE", doWhileAtual.labelInicio);
                } else if (op == "==") {
                    gerador.emitir("BEQ", doWhileAtual.labelInicio);
                } else if (op == "!=") {
                    gerador.emitir("BNE", doWhileAtual.labelInicio);
                }

                doWhileAtual.condicaoAvaliada = true;

                // Remover da pilha após processar
                pilhaDoWhiles.pop_back();
            }
        }

        // FOR: Quando fecha o ')' final, marcar que o incremento foi processado
        if (!pilhaFors.empty() && pilhaFors.back().emIncremento) {
            pilhaFors.back().incrementoProcessado = true;
        }

        if (saidaEmCurso) {
            gerador.emitir("STO", "$out_port");
            saidaEmCurso = false;
            // limpar estado de expressão; o ';' só fecha o comando
            exprEmCurso = false;
            exprTipoAcumulado = -1;
            exprOpPendente = OP_NONE;
        }
        break;

    default:
        break;
    }

    // PROCESSAMENTO DE IDENTIFICADORES (t_ID)

    if (id == t_ID)
    {
        const std::string nome = lexema;
        ultimoIdLido = nome;

        // DECLARAÇÃO
        if (inVarDecl && !inParamList && ultimoIdDeclarado.empty() && !atribEmCurso && !emReturn)
        {
            declararIdentificador(token);
            ultimoIdDeclarado = nome;
        }
        // PARÂMETRO DE FUNÇÃO
        else if (inVarDecl && inParamList && !tipoAtual.empty())
        {
            ParamInfo p;
            p.nome = nome;
            p.tipo = tipoAtual;
            p.pos = paramPos++;
            bufferParams.push_back(p);
            tipoAtual.clear();
        }
        // USO
        else
        {
            if (nome != "True" && nome != "False") {
                if (!estaDeclarado(nome)) {
                    throw SemanticError("Variável '" + nome + "' não foi declarada.", token->getPosition());
                }
            }

            // COLETAR ARGUMENTO PRIMEIRO
            if (coletandoArgumentos) {
                std::string nomeUsar = nome;
                std::string tipoArg = "desconhecido";
                if (auto s = obterSimbolo(nome)) {
                    if (!s->nomeCodigo.empty()) nomeUsar = s->nomeCodigo;
                    tipoArg = s->tipo;  // Pegar tipo da variável
                }
                argumentosChamada.push_back(nomeUsar);
                tiposArgumentos.push_back(tipoArg);  // Guardar tipo
                ultimoToken = id;
                return;
            }

            // Se é função, NÃO processar como variável
            if (auto s = obterSimbolo(nome)) {
                if (s->func) {ultimoToken = id;
                    return;
                }
            }

            idPendente = nome;
            posIdPendente = token->getPosition();

            if (nome == "True" || nome == "False") {
                if (exprTipoAcumulado == -1) {
                    exprTipoAcumulado = 4;
                    exprEmCurso = true;
                }
                idPendente.clear();
                ultimoToken = id;
                return;
            }

            // Bloquear carregar após '(' APENAS se não for saída (escreva)
            bool bloqueiaParenteses = (ultimoToken == t_PARENTESES_ABRE && !saidaEmCurso);

            if ((atribEmCurso || exprEmCurso)
                && ultimoToken != t_COLCHETE_ABRE
                && ultimoToken != t_CHAVES_ABRE
                && ultimoToken != t_PARENTESES_FECHA
                && !bloqueiaParenteses
                && vetUso.nome != nome)
            {
                auto s = obterSimbolo(nome);
                if (s && !s->vet) {
                    // Suprimir carga APENAS no incremento do FOR (ANTES do ')')
                    bool suprimirCarga = false;
                    if (!pilhaFors.empty() && pilhaFors.back().emIncremento && !pilhaFors.back().incrementoProcessado) {
                        suprimirCarga = true;
                    }

                    if (!suprimirCarga) {
                        // Usar nomeCodigo se existir (variável dentro de função)
                        std::string nomeUsar = s->nomeCodigo.empty() ? nome : s->nomeCodigo;
                        gerador.carregarVariavel(nomeUsar);
                    }

                    int tB = tipoStrToEnum(s->tipo);
                    if (exprTipoAcumulado == -1) {
                        exprTipoAcumulado = tB;
                        exprEmCurso = true;
                    } else if (exprOpPendente != OP_NONE) {
                        exprTipoAcumulado = tB;

                        // está em comparação e acabamos de processar o segundo operando
                        if (emComparacao && exprOpPendente == OP_REL) {
                            // Executar a comparação (SUB)
                            switch (operadorRelacional) {
                            case t_REL_MAIOR:
                                gerador.compararMaior();
                                break;
                            case t_REL_MENOR:
                                gerador.compararMenor();
                                break;
                            case t_REL_MAIORIG:
                                gerador.compararMaiorIgual();
                                break;
                            case t_REL_MENORIG:
                                gerador.compararMenorIgual();
                                break;
                            case t_REL_IGUAL:
                                gerador.compararIgual();
                                break;
                            case t_REL_DIF:
                                gerador.compararDiferente();
                                break;
                            default:
                                break;
                            }
                            emComparacao = false;
                        }

                        exprOpPendente = OP_NONE;
                    }
                }
            }
        }
    }

    // PROCESSAMENTO DE LITERAIS

    if ((atribEmCurso || initEmDeclaracao || exprEmCurso)
        && !lendoIndiceVet && !lendoTamanhoVetor)
    {
        int tipoLiteral = tipoDeTokenLiteral(id);
        if (tipoLiteral >= 0)
        {
            if (tipoLiteral == 0) {
                int valor = std::stoi(lexema);

                // COLETAR ARGUMENTO está em chamada de função
                if (coletandoArgumentos) {
                    argumentosChamada.push_back(lexema);
                    tiposArgumentos.push_back(tipoEnumParaStr(tipoLiteral));  // Guardar tipo
                    ultimoToken = id;
                    return;
                }

                // está no incremento do FOR (ANTES do ')'), apenas guardar valor
                if (!pilhaFors.empty() && pilhaFors.back().emIncremento && !pilhaFors.back().incrementoProcessado) {
                    pilhaFors.back().valorInc = valor;
                } else {
                    // Gerar código normalmente
                    gerador.carregarLiteral(valor);
                }
            }

            if (exprTipoAcumulado == -1) {
                exprTipoAcumulado = tipoLiteral;
                exprEmCurso = true;
            } else if (exprOpPendente != OP_NONE) {
                exprTipoAcumulado = tipoLiteral;

                // está em comparação e acabamos de processar o segundo operando
                if (emComparacao && exprOpPendente == OP_REL) {
                    // Executar a comparação (SUB)
                    switch (operadorRelacional) {
                    case t_REL_MAIOR:
                        gerador.compararMaior();
                        break;
                    case t_REL_MENOR:
                        gerador.compararMenor();
                        break;
                    case t_REL_MAIORIG:
                        gerador.compararMaiorIgual();
                        break;
                    case t_REL_MENORIG:
                        gerador.compararMenorIgual();
                        break;
                    case t_REL_IGUAL:
                        gerador.compararIgual();
                        break;
                    case t_REL_DIF:
                        gerador.compararDiferente();
                        break;
                    default:
                        break;
                    }
                    emComparacao = false;
                }

                exprOpPendente = OP_NONE;
            }
        }
    }

    // v[exp] como operando em expressão
    if (ultimoToken == t_COLCHETE_FECHA && id != t_OP_ATRIB
        && !vetUso.nome.empty() && !lhsVetAtivo && (exprEmCurso || atribEmCurso))
    {
        gerador.carregarVetorComIndiceCalculado(vetUso.nome);
        if (auto s = obterSimbolo(vetUso.nome)) {
            int tBase = tipoStrToEnum(s->tipo);
            if (exprTipoAcumulado == -1) {
                exprTipoAcumulado = tBase;
            }
        }
        vetUso = {};
    }

    ultimoToken = id;
}

//  Auxiliares

void Semantico::entrarEscopo(std::string nome)
{
    if (nome.empty()) nome = "escopo" + std::to_string(pilha.size());
    pilha.push_back(Escopo{nome, {}});
}

void Semantico::sairEscopo()
{
    if (pilha.size() <= 1) return;
    Escopo &atual = pilha.back();
    verificarEscopo(atual);
    pilha.pop_back();
}

void Semantico::verificarEscopo(Escopo &escopo)
{
    if (escoposAvisados.count(escopo.nome)) return;
    escoposAvisados.insert(escopo.nome);
    for (const auto &par : escopo.simbolos) {
        const SymbolInfo &sim = par.second;
        if (!sim.usada) {
            avisos.push_back(
                "Aviso: variável '" + sim.id +
                "' declarada no escopo '" + sim.escopo +
                "' não foi usada.");
        }
    }
}

void Semantico::finalizar()
{
    gerador.finalizarAtribuicao();
    for (size_t i = 0; i < pilha.size(); ++i)
        verificarEscopo(pilha[i]);
    gerador.gerarHalt();
}

void Semantico::declararIdentificador(const Token *token)
{
    std::string nome = token->getLexeme();
    Escopo &atual = pilha.back();

    std::string chave = atual.nome + "::" + nome;
    auto itpos = ultimaDeclPos.find(chave);
    if (itpos != ultimaDeclPos.end() &&
        itpos->second == token->getPosition())
    {
        return;
    }

    auto it = atual.simbolos.find(nome);
    if (it != atual.simbolos.end()) {
        throw SemanticError(
            "Identificador '" + nome +
                "' já foi declarado no escopo '" +
                atual.nome + "'.",
            token->getPosition());
    }

    SymbolInfo simbolo;
    simbolo.id = nome;
    simbolo.tipo = tipoAtual.empty() ? "desconhecido" : tipoAtual;
    simbolo.escopo = atual.nome;
    simbolo.position = token->getPosition();
    simbolo.ini = false;
    simbolo.usada = false;

    bool deveDeclarar = true;
    if (atual.nome == "global" && inVarDecl) {
        deveDeclarar = false;
    }

    if (deveDeclarar) {
        if (atual.nome != "global") {
            // Dentro de função - usar prefixo
            std::string nomeComPrefixo = gerador.obterNomeParametro(nome, atual.nome);
            simbolo.nomeCodigo = nomeComPrefixo;
            gerador.declararVariavel(nomeComPrefixo, 0);
        } else {
            // Global - sem prefixo
            gerador.declararVariavel(nome, 0);
        }
    } else {
        // Guardar nomeCodigo vazio para declarar depois se necessário
        simbolo.nomeCodigo = "";
    }

    atual.simbolos[nome] = simbolo;
    ultimaDeclPos[chave] = token->getPosition();
}

bool Semantico::estaDeclarado(const std::string &nome) const
{
    for (auto it = pilha.rbegin(); it != pilha.rend(); ++it)
        if (it->simbolos.find(nome) != it->simbolos.end())
            return true;
    return false;
}

bool Semantico::existeNoEscopoAtual(const std::string &nome) const
{
    const Escopo &atual = pilha.back();
    return atual.simbolos.find(nome) != atual.simbolos.end();
}

void Semantico::marcarComoUsada(const std::string &nome, int /*pos*/)
{
    for (auto it = pilha.rbegin(); it != pilha.rend(); ++it) {
        auto found = it->simbolos.find(nome);
        if (found != it->simbolos.end()) {
            found->second.usada = true;
            break;
        }
    }
}

Semantico::SymbolInfo* Semantico::obterSimbolo(const std::string &nome)
{
    for (auto it = pilha.rbegin(); it != pilha.rend(); ++it) {
        auto found = it->simbolos.find(nome);
        if (found != it->simbolos.end())
            return &(found->second);
    }
    return nullptr;
}

void Semantico::marcarComoInicializada(const std::string &nome)
{
    for (auto it = pilha.rbegin(); it != pilha.rend(); ++it) {
        auto found = it->simbolos.find(nome);
        if (found != it->simbolos.end()) {
            found->second.ini = true;
            break;
        }
    }
}

bool Semantico::ehTipo(TokenId id)
{
    switch (id) {
    case t_INT:
    case t_FLOAT:
    case t_DECIMAL:
    case t_STRING:
    case t_BOOL:
    case t_CHAR:
    case t_VOID:
        return true;
    default:
        return false;
    }
}

std::string Semantico::tokenToString(TokenId id)
{
    switch (id) {
    case t_INT:     return "Inteiro";
    case t_FLOAT:   return "Real";
    case t_DECIMAL: return "Decimal";
    case t_STRING:  return "String";
    case t_BOOL:    return "Booleano";
    case t_CHAR:    return "Caractere";
    case t_VOID:    return "Void";
    default:        return "Desconhecido";
    }
}

std::string Semantico::tokenToOperadorString(TokenId id)
{
    switch (id) {
    case t_REL_MAIOR:   return ">";
    case t_REL_MENOR:   return "<";
    case t_REL_MAIORIG: return ">=";
    case t_REL_MENORIG: return "<=";
    case t_REL_IGUAL:   return "==";
    case t_REL_DIF:     return "!=";
    default:            return "";
    }
}

std::vector<Semantico::Row> Semantico::snapshot() const
{
    std::vector<Row> out;
    out.reserve(64);
    for (const auto &esc : pilha) {
        for (const auto &kv : esc.simbolos) {
            const auto &s = kv.second;
            out.push_back(Row{
                s.id, s.tipo, s.escopo,
                s.ini, s.usada, s.param,
                s.vet, s.matriz, s.ref,
                s.func, s.pos
            });
        }
    }
    return out;
}

const std::vector<std::string>& Semantico::obterAvisos() const {
    return avisos;
}

std::string Semantico::obterCodigoAssembly() const {
    return gerador.obterCodigo();
}
