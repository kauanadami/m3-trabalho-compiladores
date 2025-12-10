#include "MainWindow.h"
#include "ui_MainWindow.h"

#include <QPlainTextEdit>
#include <QTextStream>
#include <QFont>
#include <QByteArray>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QClipboard>
#include <QApplication>
#include <QStatusBar>

#include "parser/Lexico.h"
#include "parser/Sintatico.h"
#include "parser/Semantico.h"
#include "parser/LexicalError.h"
#include "parser/SemanticError.h"
#include "parser/SyntacticError.h"
#include "parser/AnalysisError.h"

#include <sstream>
#include <iostream>

// helper: converte offset absolute -> (linha, coluna)
static void offsetToLineCol(const QString &src, int pos, int &line, int &col) {
    if (pos < 0) { line = 0; col = 0; return; }
    line = 1; col = 1;
    const int n = src.size();
    for (int i = 0; i < n && i < pos; ++i) {
        if (src[i] == '\n') { line++; col = 1; }
        else { col++; }
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , txtAssembly(nullptr)
{
    ui->setupUi(this);
    setWindowTitle(tr("Mini IDE - Compilador com Geração BIP"));

    configurarFontes();
    configurarAbaAssembly();

    ui->editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    ui->saida->setReadOnly(true);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// Limpar Assembly
void MainWindow::on_actionLimparAssembly_triggered()
{
    if (txtAssembly) {
        txtAssembly->clear();
        ui->statusbar->showMessage(tr("Assembly limpo"), 2000);
    }
}

// Salvar Assembly
void MainWindow::on_actionSalvarAssembly_triggered()
{
    if (!txtAssembly || txtAssembly->toPlainText().isEmpty()) {
        QMessageBox::warning(this, tr("Aviso"),
                             tr("Nenhum código assembly para salvar.\n"
                                "Compile o código primeiro (Ctrl+F9)."));
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(
        this,
        tr("Salvar Código Assembly BIP"),
        "",
        tr("Assembly BIP (*.asm);;Arquivo de Texto (*.txt);;Todos os arquivos (*)")
        );

    if (fileName.isEmpty())
        return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, tr("Erro"),
                              tr("Não foi possível salvar o arquivo:\n%1")
                                  .arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    out << txtAssembly->toPlainText();
    file.close();

    ui->statusbar->showMessage(
        tr("Assembly salvo: %1").arg(QFileInfo(fileName).fileName()),
        3000
        );

    QMessageBox::information(this, tr("Sucesso"),
                             tr("Código assembly salvo com sucesso em:\n%1")
                                 .arg(fileName));
}

// Copiar Assembly
void MainWindow::on_actionCopiarAssembly_triggered()
{
    if (!txtAssembly || txtAssembly->toPlainText().isEmpty()) {
        QMessageBox::warning(this, tr("Aviso"),
                             tr("Nenhum código assembly para copiar.\n"
                                "Compile o código primeiro (Ctrl+F9)."));
        return;
    }

    QClipboard *clipboard = QApplication::clipboard();
    clipboard->setText(txtAssembly->toPlainText());

    ui->statusbar->showMessage(tr("Código assembly copiado para área de transferência!"), 3000);
}

// Exibir/Ocultar Aba Assembly
void MainWindow::on_actionExibirAssembly_triggered(bool checked)
{
    if (ui->tabWidget) {
        int assemblyIndex = ui->tabWidget->indexOf(ui->tabAssembly);
        if (checked) {
            // Mostra a aba se estiver oculta
            if (assemblyIndex == -1) {
                ui->tabWidget->addTab(ui->tabAssembly, tr("⚙️ Assembly BIP"));
            }
        } else {
            // Oculta a aba
            if (assemblyIndex != -1) {
                ui->tabWidget->removeTab(assemblyIndex);
            }
        }
    }
}

// Sobre BIP (Ajuda)
void MainWindow::on_actionSobreBIP_triggered()
{
    QString texto = tr(
        "<h2>Sobre o Assembly BIP</h2>"
        "<p><b>BIP</b> (Basic Instruction Processor) é uma arquitetura de máquina de pilha "
        "simplificada utilizada para ensino de compiladores.</p>"

        "<h3>Características:</h3>"
        "<ul>"
        "<li><b>Arquitetura:</b> Máquina de pilha</li>"
        "<li><b>Seções:</b> .data (dados) e .text (código)</li>"
        "<li><b>Temporários:</b> Endereços fixos 1000, 1001, 1002</li>"
        "<li><b>E/S:</b> $in_port e $out_port</li>"
        "</ul>"

        "<h3>Principais Instruções:</h3>"
        "<ul>"
        "<li><b>LD/LDI/STO:</b> Transferência de dados</li>"
        "<li><b>ADD/SUB:</b> Operações aritméticas</li>"
        "<li><b>BEQ/BNE/BGT/BLT:</b> Desvios condicionais</li>"
        "<li><b>JMP:</b> Salto incondicional</li>"
        "<li><b>LDV/STOV:</b> Operações com vetores</li>"
        "<li><b>HLT:</b> Para execução</li>"
        "</ul>"

        "<p><i>Pressione Shift+F1 para ver lista completa de instruções.</i></p>"
        );

    QMessageBox::about(this, tr("Sobre BIP"), texto);
}

// Instruções BIP (Referência Completa)
void MainWindow::on_actionInstrucoes_triggered()
{
    QString texto = tr(
        "<h2>Referência de Instruções BIP</h2>"

        "<h3>📦 Transferência de Dados</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Instrução</th><th>Descrição</th><th>Exemplo</th></tr>"
        "<tr><td><b>LD var</b></td><td>Carrega variável</td><td>LD x</td></tr>"
        "<tr><td><b>LDI valor</b></td><td>Carrega literal</td><td>LDI 5</td></tr>"
        "<tr><td><b>STO var</b></td><td>Armazena em variável</td><td>STO x</td></tr>"
        "</table>"

        "<h3>➕ Operações Aritméticas</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Instrução</th><th>Descrição</th><th>Exemplo</th></tr>"
        "<tr><td><b>ADD var</b></td><td>Adiciona variável</td><td>ADD x</td></tr>"
        "<tr><td><b>ADDI valor</b></td><td>Adiciona literal</td><td>ADDI 10</td></tr>"
        "<tr><td><b>SUB var</b></td><td>Subtrai variável</td><td>SUB y</td></tr>"
        "<tr><td><b>SUBI valor</b></td><td>Subtrai literal</td><td>SUBI 1</td></tr>"
        "</table>"

        "<h3>🔀 Desvios</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Instrução</th><th>Condição</th><th>Exemplo</th></tr>"
        "<tr><td><b>BEQ label</b></td><td>Se igual</td><td>BEQ FIM</td></tr>"
        "<tr><td><b>BNE label</b></td><td>Se diferente</td><td>BNE LOOP</td></tr>"
        "<tr><td><b>BGT label</b></td><td>Se maior</td><td>BGT MAIOR</td></tr>"
        "<tr><td><b>BGE label</b></td><td>Se maior/igual</td><td>BGE FIM</td></tr>"
        "<tr><td><b>BLT label</b></td><td>Se menor</td><td>BLT MENOR</td></tr>"
        "<tr><td><b>BLE label</b></td><td>Se menor/igual</td><td>BLE FIM</td></tr>"
        "<tr><td><b>JMP label</b></td><td>Incondicional</td><td>JMP INICIO</td></tr>"
        "</table>"

        "<h3>📊 Vetores</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Instrução</th><th>Descrição</th><th>Exemplo</th></tr>"
        "<tr><td><b>$indr</b></td><td>Registrador de índice</td><td>STO $indr</td></tr>"
        "<tr><td><b>LDV vetor</b></td><td>Carrega do vetor</td><td>LDV vet</td></tr>"
        "<tr><td><b>STOV vetor</b></td><td>Armazena no vetor</td><td>STOV vet</td></tr>"
        "</table>"

        "<h3>📥📤 Entrada/Saída</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Porta</th><th>Descrição</th><th>Exemplo</th></tr>"
        "<tr><td><b>$in_port</b></td><td>Leitura</td><td>LD $in_port</td></tr>"
        "<tr><td><b>$out_port</b></td><td>Escrita</td><td>STO $out_port</td></tr>"
        "</table>"

        "<h3>⚙️ Controle</h3>"
        "<table border='1' cellpadding='5'>"
        "<tr><th>Instrução</th><th>Descrição</th><th>Exemplo</th></tr>"
        "<tr><td><b>HLT 0</b></td><td>Para execução</td><td>HLT 0</td></tr>"
        "</table>"

        "<h3>🎯 Temporários</h3>"
        "<p>Endereços fixos: <b>1000</b>, <b>1001</b>, <b>1002</b></p>"

        "<hr>"
        "<p><i>Exemplo de programa completo:</i></p>"
        "<pre>"
        ".data\n"
        "  x: 0\n"
        "  y: 0\n"
        ".text\n"
        "  LD $in_port\n"
        "  STO x\n"
        "  LD $in_port\n"
        "  STO y\n"
        "  LD x\n"
        "  ADD y\n"
        "  STO $out_port\n"
        "  HLT 0\n"
        "</pre>"
        );

    QMessageBox::information(this, tr("Instruções BIP"), texto);
}

void MainWindow::configurarFontes()
{
    QFont mono("Monospace");
    mono.setStyleHint(QFont::TypeWriter);
    mono.setPointSize(12);
    ui->editor->setFont(mono);
    ui->saida->setFont(mono);
}

void MainWindow::configurarAbaAssembly()
{
    // Cria o widget de texto para mostrar o código assembly
    txtAssembly = ui->txtAssembly;

    if (!txtAssembly) {
        txtAssembly = new QPlainTextEdit(ui->tabAssembly);
        txtAssembly->setReadOnly(true);

        QFont mono("Monospace");
        mono.setStyleHint(QFont::TypeWriter);
        mono.setPointSize(12);
        txtAssembly->setFont(mono);
    }
}

void MainWindow::exibirMensagem(const QString &line)
{
    ui->saida->appendPlainText(line);
}

// Exibe código assembly
void MainWindow::exibirCodigoAssembly(const QString &codigo)
{
    if (txtAssembly) {
        txtAssembly->setPlainText(codigo);
    }
}

void MainWindow::on_actionCompilar_triggered()
{
    ui->saida->clear();

    // Limpa assembly anterior
    if (txtAssembly) {
        txtAssembly->clear();
    }

    QList<ParserMessage> msgs;
    const QString src = ui->editor->toPlainText();
    const bool ok = analiseSintaticaSimples(src, msgs);

    if (msgs.isEmpty() && ok) {
        exibirMensagem("✓ Compilação concluída com sucesso!");
        exibirMensagem("✓ Código assembly BIP gerado na aba Assembly");
        return;
    }

    for (const auto &m : msgs) {
        exibirMensagem(QString("%1 line=%2 col=%3 msg=%4")
                           .arg(m.level).arg(m.line).arg(m.col).arg(m.msg));
    }

    if (ok) {
        exibirMensagem("✓ Compilação concluída com avisos");
        exibirMensagem("✓ Código assembly BIP gerado na aba Assembly");
    }
}

void MainWindow::on_actionLimparSaida_triggered()
{
    ui->saida->clear();
}

//  Integração com o parser
bool MainWindow::analiseSintaticaSimples(const QString &src, QList<ParserMessage> &outMsgs)
{
    QByteArray bytes = src.toUtf8();
    Lexico scanner(bytes.constData());
    Sintatico parser;
    Semantico sem;

    try {
        // capturar std::cout do Semântico
        std::ostringstream oss;
        auto* oldBuf = std::cout.rdbuf(oss.rdbuf());

        parser.parse(&scanner, &sem);

        // Obtém e exibe código assembly
        std::string codigoAsm = sem.obterCodigoAssembly();
        exibirCodigoAssembly(QString::fromStdString(codigoAsm));

        // Avisos finais (sem throw) -> mostrar como WARN
        for (const auto& w : sem.obterAvisos()) {
            outMsgs.append({1, 1, "WARN", QString::fromUtf8(w.c_str())});
        }

        // dump opcional de debug
        std::cout.rdbuf(oldBuf);
        const QString dbg = QString::fromStdString(oss.str());
        if (!dbg.trimmed().isEmpty()) {
            const auto lines = dbg.split('\n', Qt::SkipEmptyParts);
            for (const auto &ln : lines) {
                outMsgs.append({0, 0, "DEBUG", ln});
            }
        }

        renderTabelaSimbolos(sem.snapshot());
        return true;

    } catch (const LexicalError &e) {
        int line, col; offsetToLineCol(src, e.getPosition(), line, col);
        outMsgs.append({line, col, "ERROR", QString::fromUtf8(e.getMessage())});
        renderTabelaSimbolos(sem.snapshot());

        try {
            std::string codigoAsm = sem.obterCodigoAssembly();
            exibirCodigoAssembly(QString::fromStdString(codigoAsm));
        } catch(...) {}

        return false;

    } catch (const SyntacticError &e) {
        int line, col; offsetToLineCol(src, e.getPosition(), line, col);
        outMsgs.append({line, col, "ERROR", QString::fromUtf8(e.getMessage())});
        renderTabelaSimbolos(sem.snapshot());

        try {
            std::string codigoAsm = sem.obterCodigoAssembly();
            exibirCodigoAssembly(QString::fromStdString(codigoAsm));
        } catch(...) {}

        return false;

    } catch (const SemanticError &e) {
        int line, col; offsetToLineCol(src, e.getPosition(), line, col);
        outMsgs.append({line, col, "ERROR", QString::fromUtf8(e.getMessage())});
        renderTabelaSimbolos(sem.snapshot());

        try {
            std::string codigoAsm = sem.obterCodigoAssembly();
            exibirCodigoAssembly(QString::fromStdString(codigoAsm));
        } catch(...) {}

        return false;

    } catch (const AnalysisError &e) {
        int line, col; offsetToLineCol(src, e.getPosition(), line, col);
        outMsgs.append({line, col, "ERROR", QString::fromUtf8(e.getMessage())});
        renderTabelaSimbolos(sem.snapshot());

        try {
            std::string codigoAsm = sem.obterCodigoAssembly();
            exibirCodigoAssembly(QString::fromStdString(codigoAsm));
        } catch(...) {}

        return false;

    } catch (const std::exception &e) {
        outMsgs.append({0, 0, "ERROR", QString("Exceção: %1").arg(e.what())});
        renderTabelaSimbolos(sem.snapshot());
        return false;
    }
}

void MainWindow::renderTabelaSimbolos(const std::vector<Semantico::Row>& rows)
{
    if (!ui->tblSimbolos) return;

    QStringList headers({"id","tipo","ini","usada","escopo","param","pos","vet","matriz","ref","func"});
    auto *tbl = ui->tblSimbolos;

    tbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tbl->setSelectionBehavior(QAbstractItemView::SelectRows);
    tbl->setAlternatingRowColors(true);

    tbl->clear();
    tbl->setColumnCount(headers.size());
    tbl->setHorizontalHeaderLabels(headers);
    tbl->setRowCount(static_cast<int>(rows.size()));

    auto bstr = [](bool b){ return b ? QStringLiteral("T") : QStringLiteral("F"); };

    int r = 0;
    for (const auto &row : rows)
    {
        tbl->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(row.id)));
        tbl->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(row.tipo)));
        tbl->setItem(r, 2, new QTableWidgetItem(bstr(row.ini)));
        tbl->setItem(r, 3, new QTableWidgetItem(bstr(row.usada)));
        tbl->setItem(r, 4, new QTableWidgetItem(QString::fromStdString(row.escopo)));
        tbl->setItem(r, 5, new QTableWidgetItem(bstr(row.param)));
        tbl->setItem(r, 6, new QTableWidgetItem(QString::number(row.pos)));
        tbl->setItem(r, 7, new QTableWidgetItem(bstr(row.vet)));
        tbl->setItem(r, 8, new QTableWidgetItem(bstr(row.matriz)));
        tbl->setItem(r, 9, new QTableWidgetItem(bstr(row.ref)));
        tbl->setItem(r,10, new QTableWidgetItem(bstr(row.func)));
        ++r;
    }

    tbl->resizeColumnsToContents();
    tbl->horizontalHeader()->setStretchLastSection(true);
}
