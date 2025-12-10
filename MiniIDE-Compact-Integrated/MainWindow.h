#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QString>
#include <QPlainTextEdit>
#include "parser/Semantico.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

struct ParserMessage {
    int line = 0;
    int col  = 0;
    QString level = "ERROR";
    QString msg;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_actionCompilar_triggered();
    void on_actionLimparSaida_triggered();
    void on_actionLimparAssembly_triggered();
    void on_actionSalvarAssembly_triggered();
    void renderTabelaSimbolos(const std::vector<Semantico::Row>& rows);
    void on_actionCopiarAssembly_triggered();
    void on_actionExibirAssembly_triggered(bool checked);
    void on_actionSobreBIP_triggered();
    void on_actionInstrucoes_triggered();

private:
    Ui::MainWindow *ui;
    QPlainTextEdit *txtAssembly;
    
    void configurarFontes();
    void configurarAbaAssembly();
    void exibirMensagem(const QString &line);
    void exibirCodigoAssembly(const QString &codigo);
    bool analiseSintaticaSimples(const QString &src, QList<ParserMessage> &outMsgs);
};

#endif // MAINWINDOW_H
