# Bank System

Sistema bancário de console feito em C com persistência em SQLite. Projeto de estudo.

## Funcionalidades

- Cadastro de clientes e login com senha
- Depósito e transferência entre contas
- Listagem de clientes do banco
- Simulação de crédito (juros de 13% ao ano)
- Contratação de empréstimo
- Dados salvos em banco SQLite (`bank.db`)

## Tecnologias

- C
- SQLite (`sqlite3`)
- GCC (MSYS2 UCRT64)

## Como compilar

Com o `sqlite3.c` e o `sqlite3.h` na pasta do projeto:

```
gcc bank.c sqlite3.c -o bank.exe
```

Ou, com a biblioteca instalada no MSYS2:

```
gcc bank.c -o bank.exe -lsqlite3
```

## Como executar

```
./bank.exe
```

O arquivo `bank.db` é criado automaticamente na primeira execução.

## Limitações

Por ser um projeto de estudo:

- Funciona apenas no Windows (usa `windows.h`)
- As senhas são salvas em texto puro, sem criptografia
- Todo o código está em um único arquivo (`bank.c`)

## Autor

João — [@joaolightz](https://github.com/joaolightz)
