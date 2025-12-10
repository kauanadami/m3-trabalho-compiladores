## (a) Instruções para Executar a IDE e o Compilador

### Requisitos

- Qt instalado com um kit Desktop.
- Qt Creator instalado.
- Projeto **MiniIDECompact** (arquivos `.pro`, `main`, pastas `parser/`, etc.).

### Passos para Executar a IDE pelo Qt Creator

1. Abra o **Qt Creator**.
2. Clique em **Open Project…**.
3. Selecione o arquivo de projeto **`MiniIDECompact.pro`**.
4. Na tela de configuração, selecione um **kit Desktop** e clique em **Configure Project**.
5. No menu, use **Build > Build Project "MiniIDECompact"** para compilar.
6. Clique no botão **Run** (ícone de *play* verde) para executar a IDE.

### Utilizar o Compilador Dentro da IDE

1. Com a **MiniIDECompact** em execução, crie ou abra um arquivo de código na linguagem do projeto.
2. Escreva o programa normalmente (declarações, comandos, laços, funções, etc.).
3. Use o botão ou opção de menu de **compilação/geração de código** da própria IDE.
4. O compilador interno realizará as análises léxica, sintática e semântica e gerará o código BIP, exibindo o resultado na saída configurada.

---

## (b) Nível de Geração de Código Implementado

O projeto foi finalizado na **Geração de Código 3 (T6 – Geração de Código III)**, incluindo:

- Expressões aritméticas e relacionais.
- Comandos condicionais (`if`, `if-else`).
- Estruturas de repetição (`while`, `do-while`, `for`).
- Declaração de funções com parâmetros.
- Retorno de funções e uso do valor retornado em atribuições e expressões.
- Chamada de funções com verificação de quantidade, ordem e tipo dos parâmetros.

---

## (c) Códigos de Exemplo para Testes

Abaixo estão exemplos separados para facilitar a correção. Cada título indica qual construção está sendo testada, incluindo os testes para o Trabalho 5, que entregamos incompleto na aula passada, e apresentaríamos hoje valendo 7.

---

### Teste T5.1 – If / Else Simples

```c
int a;

a = 0;

if (a < 10) {
    a = 10;
} else {
    a = 5;
}

escreva(a);
```

---

### Teste T5.2 – While

```c
int i;

i = 0;

while (i < 3) {
    escreva(i);
    i = i + 1;
}
```

---

### Teste T5.3 – Do-While

```c
int a;

a = 3;

do {
    escreva(a);
    a = a - 1;
} while (a > 0);
```

---

### Teste T5.4 – For

```c
int i;

for (i = 0; i < 5; i = i + 1) {
    escreva(i);
}
```

---

### Teste T6.1 – Função com Parâmetros, Retorno e Chamada de Função

```c
int soma(int a, int b) {
    int resultado;

    resultado = a + b;

    return resultado;
}

void main() {
    int x;
    int y;
    int z;

    x = 2;
    y = 3;

    z = soma(x, y);

    escreva(z);
}
```

---

### Teste T6.2 – Função em Expressão Aritmética

```c
int soma(int a, int b) {
    int resultado;

    resultado = a + b;

    return resultado;
}

void main() {
    int r;

    r = soma(1, 2) + 3;

    escreva(r);
}
```
