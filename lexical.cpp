#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <fstream>

using namespace std;

enum class TokenType {
    FUNC, PRINCIPAL, SE, SENAO, SENAOSE, PARA, ENQUANTO, ENTRADA, SAIDA,
    TIPO, IDENTIFICADOR,
    LITERAL_INT, LITERAL_REAL, LITERAL_STRING, LITERAL_BOOL,
    OP_ATRIBUICAO, OP_LOGICO, OP_RELACIONAL,
    OP_SOMA, OP_SUB, OP_MULT, OP_DIV,
    PARENTESE_ESQ, PARENTESE_DIR, CHAVE_ESQ, CHAVE_DIR, PONTO_VIRGULA, VIRGULA,
    FIM, ERRO
};

struct Token {
    TokenType type;
    string value;
    int line;
    Token(TokenType t, const string& v, int l) : type(t), value(v), line(l) {}
    Token(TokenType t, int l) : type(t), value(""), line(l) {
        switch(t) {
            case TokenType::PARENTESE_ESQ: value = "("; break;
            case TokenType::PARENTESE_DIR: value = ")"; break;
            case TokenType::CHAVE_ESQ: value = "{"; break;
            case TokenType::CHAVE_DIR: value = "}"; break;
            case TokenType::PONTO_VIRGULA: value = ";"; break;
            case TokenType::VIRGULA: value = ","; break;
            case TokenType::OP_SOMA: value = "+"; break; 
            case TokenType::OP_SUB: value = "-"; break; 
            case TokenType::OP_MULT: value = "*"; break; 
            case TokenType::OP_DIV: value = "/"; break; 
            default: break;
        }
    }
};

class LexicalAnalyzer {
private:
    string input;
    size_t position;
    int line;
    unordered_map<string, TokenType> keywords;
    unordered_map<string, TokenType> operators;
    unordered_map<char, TokenType> delimiters;

    void initKeywords() {
        keywords = {
            {"func", TokenType::FUNC},
            {"principal", TokenType::PRINCIPAL},
            {"se", TokenType::SE},
            {"senao", TokenType::SENAO},
            {"senaose", TokenType::SENAOSE},
            {"para", TokenType::PARA},
            {"enquanto", TokenType::ENQUANTO},
            {"entrada", TokenType::ENTRADA},
            {"saida", TokenType::SAIDA},
            {"int", TokenType::TIPO},
            {"real", TokenType::TIPO},
            {"string", TokenType::TIPO},
            {"bool", TokenType::TIPO},
            {"vazio", TokenType::TIPO},
            {"verdadeiro", TokenType::LITERAL_BOOL},
            {"falso", TokenType::LITERAL_BOOL}
        };
    }

    void initOperators() {
        operators = {
            {":=", TokenType::OP_ATRIBUICAO},
            {"&", TokenType::OP_LOGICO},
            {"|", TokenType::OP_LOGICO},
            {">", TokenType::OP_RELACIONAL},
            {"<", TokenType::OP_RELACIONAL},
            {">=", TokenType::OP_RELACIONAL},
            {"<=", TokenType::OP_RELACIONAL},
            {"!=", TokenType::OP_RELACIONAL},
            {"=", TokenType::OP_RELACIONAL},
            {"+", TokenType::OP_SOMA},
            {"-", TokenType::OP_SUB},
            {"*", TokenType::OP_MULT},
            {"/", TokenType::OP_DIV}
        };
    }

    void initDelimiters() {
        delimiters = {
            {'(', TokenType::PARENTESE_ESQ},
            {')', TokenType::PARENTESE_DIR},
            {'{', TokenType::CHAVE_ESQ},
            {'}', TokenType::CHAVE_DIR},
            {';', TokenType::PONTO_VIRGULA},
            {',', TokenType::VIRGULA}
        };
    }

    bool isWhitespace(char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    bool isAlpha(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    bool isDigit(char c) {
        return c >= '0' && c <= '9';
    }

    bool isAlphaNumeric(char c) {
        return isAlpha(c) || isDigit(c);
    }

    string getNextWord() {
        size_t start = position;
        while (position < input.length() && isAlphaNumeric(input[position])) {
            position++;
        }
        return input.substr(start, position - start);
    }

    string getNextNumber(bool& error) {
        size_t start = position;
        bool hasDecimal = false;
        error = false;
        
        while (position < input.length() && 
               (isDigit(input[position]) || input[position] == '.')) {
            if (input[position] == '.') {
                if (hasDecimal) {
                    error = true;
                    break;
                }
                hasDecimal = true;
            }
            position++;
        }
        return input.substr(start, position - start);
    }

    pair<string, TokenType> getNextOperator() {
        if (position + 1 < input.length()) {
            string twoChar = input.substr(position, 2);
            auto it = operators.find(twoChar);
            if (it != operators.end()) {
                position += 2;
                return {twoChar, it->second};
            }
        }
        
        if (position < input.length()) {
            string oneChar = string(1, input[position]);
            auto it = operators.find(oneChar);
            if (it != operators.end()) {
                position++;
                return {oneChar, it->second};
            }
        }
        
        return {"", TokenType::ERRO};
    }

    string getNextString(bool& error) {
        position++;
        size_t start = position;
        error = false;
        
        while (position < input.length() && input[position] != '"') {
            if (input[position] == '\n') {
                error = true;
                break;
            }
            position++;
        }
        
        if (position >= input.length() || input[position] != '"') {
            error = true;
            return input.substr(start, position - start);
        }
        
        string str = input.substr(start, position - start);
        position++;
        return str;
    }

public:
    LexicalAnalyzer(const string& source) : input(source), position(0), line(1) {
        initKeywords();
        initOperators();
        initDelimiters();
    }

    vector<Token> tokenize() {
        vector<Token> tokens;

        while (position < input.length()) {
            char currentChar = input[position];

            if (isWhitespace(currentChar)) {
                if (currentChar == '\n') {
                    line++;
                }
                position++;
                continue;
            }

            if (currentChar == '-' && position + 1 < input.length() &&
                input[position + 1] == '-') {
                position += 2;
                while (position < input.length() && input[position] != '\n') {
                    position++;
                }
                continue;
            }

            if (isAlpha(currentChar)) {
                string word = getNextWord();
                auto it = keywords.find(word);
                if (it != keywords.end()) {
                    tokens.emplace_back(it->second, word, line);
                } else {
                    tokens.emplace_back(TokenType::IDENTIFICADOR, word, line);
                }
            }
            else if (isDigit(currentChar)) {
                bool numError = false;
                string number = getNextNumber(numError);
                if (numError) {
                    tokens.emplace_back(TokenType::ERRO, "Número inválido: " + number, line);
                }
                else if (number.find('.') != string::npos) {
                    tokens.emplace_back(TokenType::LITERAL_REAL, number, line);
                }
                else {
                    tokens.emplace_back(TokenType::LITERAL_INT, number, line);
                }
            }
            else if (currentChar == '"') {
                bool stringError = false;
                string str = getNextString(stringError);
                if (stringError) {
                    tokens.emplace_back(TokenType::ERRO, "String não fechada: " + str, line);
                } else {
                    tokens.emplace_back(TokenType::LITERAL_STRING, str, line);
                }
            }
            else if (auto [op, opType] = getNextOperator(); !op.empty()) {
                tokens.emplace_back(opType, op, line);
            }
            else if (delimiters.find(currentChar) != delimiters.end()) {
                TokenType delimType = delimiters[currentChar];
                tokens.emplace_back(delimType, line);
                position++;
            }
            else {
                tokens.emplace_back(TokenType::ERRO, string(1, currentChar), line);
                position++;
            }
        }

        return tokens;
    }
};

string tokenParaTerminal(const Token& token) {
    switch (token.type) {
        case TokenType::FUNC: return "func";
        case TokenType::PRINCIPAL: return "principal";
        case TokenType::SE: return "se";
        case TokenType::SENAO: return "senao";
        case TokenType::SENAOSE: return "senaose";
        case TokenType::PARA: return "para";
        case TokenType::ENQUANTO: return "enquanto";
        case TokenType::ENTRADA: return "entrada";
        case TokenType::SAIDA: return "saida";
        case TokenType::TIPO: return "tipo";
        case TokenType::IDENTIFICADOR: return "id";
        case TokenType::LITERAL_INT: return "literal_int";
        case TokenType::LITERAL_REAL: return "literal_real";
        case TokenType::LITERAL_STRING: return "literal_string";
        case TokenType::LITERAL_BOOL: return "literal_bool";
        case TokenType::OP_ATRIBUICAO: return "op_atribui";
        case TokenType::OP_LOGICO: return "op_logic";
        case TokenType::OP_RELACIONAL: return "op_relacional";
        case TokenType::OP_SOMA: return "+";
        case TokenType::OP_SUB: return "-";
        case TokenType::OP_MULT: return "*";
        case TokenType::OP_DIV: return "/";
        case TokenType::PARENTESE_ESQ: return "(";
        case TokenType::PARENTESE_DIR: return ")";
        case TokenType::CHAVE_ESQ: return "{";
        case TokenType::CHAVE_DIR: return "}";
        case TokenType::PONTO_VIRGULA: return ";";
        case TokenType::VIRGULA: return ",";
        case TokenType::FIM: return "$";
        case TokenType::ERRO: return "erro";
        default: return "erro";
    }
}