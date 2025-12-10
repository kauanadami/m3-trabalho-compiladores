#----------------------------------------------
# Mini IDE Compacta - C++/Qt (qmake)
# Sem abrir/salvar arquivos. Apenas um botão "Compilar".
#----------------------------------------------
QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17
TARGET = MiniIDECompact
TEMPLATE = app

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    parser/Lexico.cpp \
    parser/Sintatico.cpp \
    parser/Semantico.cpp \
    parser/Constants.cpp \
    parser/GeradorCodigo.cpp

HEADERS += \
    MainWindow.h \
    parser/Lexico.h \
    parser/SemanticTable.h \
    parser/Sintatico.h \
    parser/Semantico.h \
    parser/SyntacticError.h \
    parser/LexicalError.h \
    parser/SemanticError.h \
    parser/Token.h \
    parser/Constants.h \
    parser/AnalysisError.h \
    parser/GeradorCodigo.h

FORMS +=     MainWindow.ui
