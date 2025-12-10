#ifndef SEMANTIC_TABLE_H
#define SEMANTIC_TABLE_H

class SemanticTable {
public:
    enum Types   { INT = 0, FLO, CHA, STR, BOO };
    enum Operations { SUM = 0, SUB, MUL, DIV, REL, MOD, POT, ROO, AND, OR_ };
    enum Status  { ERR = -1, WAR, OK_ };

    // Tipo resultante das expressões entre tipos
    // 5 x 5 x 10 = TIPO x TIPO x OP
    static int const expTable[5][5][10];

    // Compatibilidade de atribuições (TP1 recebe TP2)
    // 5 x 5 = TIPO x TIPO
    static int const atribTable[5][5];

    static int resultType(int TP1, int TP2, int OP) {
        if (TP1 < 0 || TP2 < 0 || OP < 0)
            return ERR;
        return expTable[TP1][TP2][OP];
    }

    static int atribType(int TP1, int TP2) {
        if (TP1 < 0 || TP2 < 0)
            return ERR;
        return atribTable[TP1][TP2];
    }
};

// Implementação das tabelas

int const SemanticTable::expTable[5][5][10] =
    {
        /*          INT                                          FLOAT                                       CHAR                                        STRING                                      BOOL                                    */
        /*INT*/   { {INT,INT,INT,FLO,BOO,INT,INT,FLO,ERR,ERR},  {FLO,FLO,FLO,FLO,BOO,ERR,FLO,FLO,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR} },
        /*FLOAT*/ { {FLO,FLO,FLO,FLO,BOO,ERR,FLO,FLO,ERR,ERR},  {FLO,FLO,FLO,FLO,BOO,ERR,FLO,FLO,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR} },
        /*CHAR*/  { {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {STR,STR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR} },
        /*STRING*/{ {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {STR,STR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {STR,STR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR} },
        /*BOOL*/  { {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR},  {ERR,ERR,ERR,ERR,ERR,ERR,ERR,ERR,OK_,OK_} }
};

int const SemanticTable::atribTable[5][5] =
    {
        /*           INT FLO  CHA  STR  BOO */
        /*INT*/   { OK_, WAR, ERR, ERR, ERR },
        /*FLOAT*/ { OK_, OK_, ERR, ERR, ERR },
        /*CHAR*/  { ERR, ERR, OK_, WAR, ERR },
        /*STRING*/{ ERR, ERR, WAR, OK_, ERR },
        /*BOOL*/  { ERR, ERR, ERR, ERR, OK_ }
};

#endif // SEMANTIC_TABLE_H
