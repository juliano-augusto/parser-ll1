# semantic-analyzer

Analisador léxico, sintático LL(1) e semântico para a linguagem Iguassu.

## Compilação e execução

Compile apenas `parser.cpp`, que já contém o lexer. `lexical.cpp` é uma implementação separada do lexer e não deve ser compilado junto com ele.

```powershell
g++ -std=c++17 parser.cpp -o parser.exe
.\parser.exe exemplo.igs
```


