#ifndef CONSTANTS_H
#define CONSTANTS_H

enum TokenId 
{
    EPSILON  = 0,
    DOLLAR   = 1,
    t_INT = 2,
    t_FLOAT = 3,
    t_DECIMAL = 4,
    t_WHILE = 5,
    t_DO = 6,
    t_FOR = 7,
    t_CHAR = 8,
    t_STRING = 9,
    t_BOOL = 10,
    t_TRY = 11,
    t_CATCH = 12,
    t_IF = 13,
    t_ELSE = 14,
    t_LEIA = 15,
    t_ESCREVA = 16,
    t_VOID = 17,
    t_RETURN = 18,
    t_OP_SUM = 19,
    t_OP_MIN = 20,
    t_OP_DIV = 21,
    t_OP_MULT = 22,
    t_OP_POW = 23,
    t_OP_ATRIB = 24,
    t_OP_MOD = 25,
    t_REL_MAIOR = 26,
    t_REL_MAIORIG = 27,
    t_REL_MENOR = 28,
    t_REL_MENORIG = 29,
    t_REL_IGUAL = 30,
    t_REL_DIF = 31,
    t_LOG_AND = 32,
    t_LOG_OR = 33,
    t_LOG_NEG = 34,
    t_BIT_SHR = 35,
    t_BIT_SHL = 36,
    t_BIT_AND = 37,
    t_BIT_OR = 38,
    t_BIT_NOT = 39,
    t_BIT_XOR = 40,
    t_ID = 41,
    t_LIT_INT_DECIMAIS = 42,
    t_LIT_INT_BINARIO = 43,
    t_LIT_HEXA = 44,
    t_LIT_FLOAT = 45,
    t_LIT_CARAC = 46,
    t_LIT_STRING = 47,
    t_COMENTARIO_LINHA = 48,
    t_COMENTARIO_MULT_LINHA = 49,
    t_PARENTESES_ABRE = 50,
    t_PARENTESES_FECHA = 51,
    t_CHAVES_ABRE = 52,
    t_CHAVES_FECHA = 53,
    t_COLCHETE_ABRE = 54,
    t_COLCHETE_FECHA = 55,
    t_PONTO = 56,
    t_PONTO_VIRGULA = 57,
    t_PONTO_DUPLO = 58,
    t_VIRGULA = 59
};

const int STATES_COUNT = 122;

extern int SCANNER_TABLE[STATES_COUNT][256];

extern int TOKEN_STATE[STATES_COUNT];

extern const char *SCANNER_ERROR[STATES_COUNT];

const int FIRST_SEMANTIC_ACTION = 104;

const int SHIFT  = 0;
const int REDUCE = 1;
const int ACTION = 2;
const int ACCEPT = 3;
const int GO_TO  = 4;
const int ERROR  = 5;

extern const int PARSER_TABLE[288][155][2];

extern const int PRODUCTIONS[109][2];

extern const char *PARSER_ERROR[288];

#endif
