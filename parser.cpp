#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include <set>
#include <iomanip>
#include <utility>

using namespace std;

// Analisador Léxico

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

// Funções Auxiliares

vector<pair<string, vector<vector<string>>>> GRAMATICA;
unordered_map<string, int> POS_NT;
map<string, set<string>> FIRST, FOLLOW;
unordered_map<string, unordered_map<string, vector<string>>> TABELA;

void carregarGramaticaDeArquivo(string nomeArquivo) {
    ifstream arq(nomeArquivo);
    string linha;
    while (getline(arq, linha)) {
        if (linha.empty()) continue;
        stringstream ss(linha);
        string nt, seta;
        ss >> nt >> seta;
        vector<vector<string>> producoes;
        vector<string> producao;
        string token;
        while (ss >> token) {
            if (token == "|") {
                producoes.push_back(producao);
                producao.clear();
            } else {
                producao.push_back(token);
            }
        }
        if (!producao.empty()) producoes.push_back(producao);
        POS_NT[nt] = GRAMATICA.size();
        GRAMATICA.push_back({nt, producoes});
    }
}

void carregarConjuntoDeArquivo(string nomeArquivo, map<string, set<string>>& destino) {
    ifstream arq(nomeArquivo);
    if (!arq.is_open()) {
        cerr << "Erro ao abrir o arquivo " << nomeArquivo << endl;
        return;
    }
    string linha;
    while (getline(arq, linha)) {
        if (linha.empty()) continue;
        stringstream ss(linha);
        string nt, seta;
        ss >> nt >> seta;
        string simbolo;
        while (ss >> simbolo) {
            if (simbolo == "epsilon" || simbolo == "ε") simbolo = "epsilon";
            destino[nt].insert(simbolo);
        }
    }
}

set<string> calcularFirstDaProducao(const vector<string>& producao) {
    set<string> resultado;
    if (producao.empty() || (producao.size() == 1 && producao[0] == "epsilon")) {
        resultado.insert("epsilon");
        return resultado;
    }
    bool continua = true;
    for (const string& simbolo : producao) {
        if (!continua) break;
        continua = false;
        if (FIRST.find(simbolo) == FIRST.end()) {
            resultado.insert(simbolo);
            break;
        }
        for (const string& f : FIRST.at(simbolo)) {
            if (f == "epsilon") {
                continua = true;
            } else {
                resultado.insert(f);
            }
        }
    }
    if (continua) {
        resultado.insert("epsilon");
    }
    return resultado;
}

void construirTabelaLL1() {
    for (const auto& regra : GRAMATICA) {
        string nt = regra.first;
        const auto& producoes = regra.second;
        for (const auto& producao : producoes) {
            set<string> first_prod = calcularFirstDaProducao(producao);
            for (const string& terminal : first_prod) {
                if (terminal != "epsilon") {
                    TABELA[nt][terminal] = producao;
                }
            }
            if (first_prod.count("epsilon")) {
                for (const string& terminal : FOLLOW.at(nt)) {
                    TABELA[nt][terminal] = producao;
                }
            }
        }
    }
    for (const auto& par : FOLLOW) {
        const string& nt = par.first;
        const set<string>& follow_set = par.second;
        for (const string& terminal : follow_set) {
            if (TABELA[nt].find(terminal) == TABELA[nt].end()) {
                TABELA[nt][terminal] = {"sync"};
            }
        }
    }
}

// Parser sintático

class ParserSintatico {
private:
    vector<Token> tokens;
    size_t Index;
    vector<string> Pilha;
    bool errorFlag;
    ofstream logFile;

private:
    bool isTerminal(const string& symbol) {
        return POS_NT.find(symbol) == POS_NT.end();
    }

    int lineForError(const Token& token) const {
        if (token.line > 0) return token.line;
        for (size_t i = Index; i > 0; --i) {
            if (tokens[i - 1].line > 0) return tokens[i - 1].line;
        }
        return 1;
    }

    void processNonTerminal(const string& top, const string& currentTerminal, const Token& currentToken) {
        if (TABELA.find(top) != TABELA.end() &&
            TABELA[top].find(currentTerminal) != TABELA[top].end()) {
            
            vector<string> production = TABELA[top][currentTerminal];
            
            if (production.size() == 1 && production[0] == "sync") {
                cout << "Erro: Caracter inesperado "<< "'" << tokenParaTerminal(currentToken) 
                << "'" << "na linha " << lineForError(currentToken) << endl;
                logFile << "Sincronizando: " << top << " -> sync" << endl;
                errorFlag = true;
                return;
            }

            for (auto it = production.rbegin(); it != production.rend(); ++it) {
                if (*it != "epsilon") {
                    Pilha.push_back(*it);
                }
            }

            logFile << "Prod: " << top << " -> ";
            for (const auto& sym : production) logFile << sym << " ";
            logFile << endl;

        } 
        else {
            reportError(top, currentToken);
            errorFlag = true;
        }
    }

    void reportError(const string& expected, const Token& found) {
        cout << "Erro sintatico na linha " << lineForError(found) << endl;
        cout << "Token inesperado: " << "'" << tokenParaTerminal(found) << "'" << endl;
        Index++;
        logFile << "Removendo: '" << tokenParaTerminal(found) << "'" << endl;
        Pilha.push_back(expected);
        errorFlag = true;
    }

public:
    ParserSintatico(vector<Token> tokenList, const string& logName = "log.txt")
        : tokens(tokenList), Index(0), errorFlag(false) {
        Pilha.push_back("$");
        logFile.open(logName);
        if (!logFile.is_open()) {
            cerr << "Erro ao criar o arquivo de log: " << logName << endl;
            exit(1);
        }
        logFile << left << setw(30) << "Pilha:" << 
        left << setw(20) <<" | Token:" << left << setw(20) << " | Ação:" << endl;
        logFile << "-----------------------------------------------------------------" << endl;
    }

    bool parse() {
        Pilha.push_back("PROG");
        
        while (!Pilha.empty() && Index < tokens.size()) {
            string top = Pilha.back();
            Token currentToken = tokens[Index];
            string currentTerminal = tokenParaTerminal(currentToken);

            logFile << left << setw(30) << top << " | " << left << setw(20) << tokenParaTerminal(currentToken) << " | ";

            Pilha.pop_back();

            if (Index >= tokens.size()) {
                if (top == "epsilon") continue;
                cout << "Erro: Fim inesperado do arquivo" << endl;
                break;
            }

            if (isTerminal(top)) {
                if (top == currentTerminal) {
                    Index++;
                    logFile << "Desempilha e avança" << endl;
                } 
                else {
                    reportError(top, currentToken);
                    errorFlag = true;
                }
            } 
            else {
                processNonTerminal(top, currentTerminal, currentToken);
            }
        }

        if (!errorFlag && Index == tokens.size()) {
            cout << "Análise sintática concluída com sucesso!" << endl;
            logFile << "Análise sintática concluída com sucesso!" << endl;
        } 
        else {
            cout << "Erro de compilação" << endl;
            logFile << "Erro de compilação" << endl;
        }
        return !errorFlag && Index == tokens.size();
    }

};

class SemanticAnalyzer {
private:
    vector<Token> tokens;
    size_t index = 0;
    vector<unordered_map<string, string>> scopes;
    ofstream logFile;
    bool errorFlag = false;

    const Token& current() const {
        static const Token endToken(TokenType::FIM, "$", -1);
        return index < tokens.size() ? tokens[index] : endToken;
    }

    bool accept(TokenType type) {
        if (current().type != type) return false;
        ++index;
        return true;
    }

    Token expect(TokenType type, const string& expected) {
        if (current().type == type) {
            return tokens[index++];
        }

        reportError(current().line, "esperado " + expected + ", encontrado '" +
                    tokenParaTerminal(current()) + "'");
        return current();
    }

    void reportError(int line, const string& message) {
        errorFlag = true;
        const string prefix = line > 0
            ? "Erro semântico na linha " + to_string(line) + ": "
            : "Erro semântico: ";
        cerr << prefix << message << endl;
        if (logFile.is_open()) logFile << prefix << message << endl;
    }

    bool isCommandStart(TokenType type) const {
        return type == TokenType::TIPO ||
               type == TokenType::IDENTIFICADOR ||
               type == TokenType::ENTRADA ||
               type == TokenType::SAIDA ||
               type == TokenType::SE ||
               type == TokenType::PARA ||
               type == TokenType::ENQUANTO;
    }

    string lookup(const string& name) const {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            auto symbol = scope->find(name);
            if (symbol != scope->end()) return symbol->second;
        }
        return "";
    }

    bool declare(const string& name, const string& type, int line) {
        if (type == "vazio") {
            reportError(line, "uma variável não pode ter tipo 'vazio'");
            return false;
        }
        if (scopes.empty()) {
            reportError(line, "declaração fora de um escopo");
            return false;
        }

        auto& currentScope = scopes.back();
        if (currentScope.find(name) != currentScope.end()) {
            reportError(line, "variável '" + name + "' já foi declarada neste escopo");
            return false;
        }

        currentScope.emplace(name, type);
        if (logFile.is_open()) {
            logFile << "Var: " << name << " [tipo: " << type
                    << ", escopo: " << scopes.size() - 1 << "]" << endl;
        }
        return true;
    }

    static bool isNumeric(const string& type) {
        return type == "int" || type == "real";
    }

    static bool isAssignable(const string& target, const string& source) {
        if (target == source) return true;
        // The language currently permits implicit numeric conversions in both directions.
        return isNumeric(target) && isNumeric(source);
    }

    void checkAssignment(const string& target, const string& source,
                         const string& name, int line) {
        if (target.empty() || source.empty()) return;
        if (!isAssignable(target, source)) {
            reportError(line, "não é possível atribuir '" + source + "' à variável '" +
                        name + "' do tipo '" + target + "'");
        }
    }

    void checkBoolean(const string& type, int line, const string& construct) {
        if (!type.empty() && type != "bool") {
            reportError(line, "a condição de '" + construct +
                        "' deve ser bool, mas é '" + type + "'");
        }
    }

    bool parseBlock() {
        expect(TokenType::CHAVE_ESQ, "'{'");
        scopes.emplace_back();

        while (isCommandStart(current().type)) {
            size_t previousIndex = index;
            parseCommand();
            if (index == previousIndex) {
                reportError(current().line, "não foi possível avançar durante a análise semântica");
                ++index;
            }
        }

        expect(TokenType::CHAVE_DIR, "'}'");
        scopes.pop_back();
        return !errorFlag;
    }

    void parseCommand() {
        switch (current().type) {
            case TokenType::TIPO:
                parseDeclaration();
                break;
            case TokenType::IDENTIFICADOR:
                parseAssignment(true);
                break;
            case TokenType::ENTRADA:
                parseInput();
                break;
            case TokenType::SAIDA:
                parseOutput();
                break;
            case TokenType::SE:
                parseSelection();
                break;
            case TokenType::ENQUANTO:
                parseWhile();
                break;
            case TokenType::PARA:
                parseFor();
                break;
            default:
                reportError(current().line, "comando inesperado");
                ++index;
                break;
        }
    }

    void parseDeclaration() {
        Token typeToken = expect(TokenType::TIPO, "tipo");
        const string declaredType = typeToken.value;

        do {
            Token identifier = expect(TokenType::IDENTIFICADOR, "identificador");
            declare(identifier.value, declaredType, identifier.line);

            if (accept(TokenType::OP_ATRIBUICAO)) {
                string expressionType = parseExpression();
                checkAssignment(declaredType, expressionType, identifier.value, identifier.line);
            }
        } while (accept(TokenType::VIRGULA));

        expect(TokenType::PONTO_VIRGULA, "';'");
    }

    void parseAssignment(bool withSemicolon) {
        Token identifier = expect(TokenType::IDENTIFICADOR, "identificador");
        const string targetType = lookup(identifier.value);
        if (targetType.empty()) {
            reportError(identifier.line, "variável '" + identifier.value + "' não foi declarada");
        }

        expect(TokenType::OP_ATRIBUICAO, "':='");
        const string expressionType = parseExpression();
        checkAssignment(targetType, expressionType, identifier.value, identifier.line);

        if (withSemicolon) expect(TokenType::PONTO_VIRGULA, "';'");
    }

    void parseInput() {
        expect(TokenType::ENTRADA, "'entrada'");
        expect(TokenType::PARENTESE_ESQ, "'('");
        Token identifier = expect(TokenType::IDENTIFICADOR, "identificador");
        if (lookup(identifier.value).empty()) {
            reportError(identifier.line, "variável '" + identifier.value + "' não foi declarada");
        }
        expect(TokenType::PARENTESE_DIR, "')'");
        expect(TokenType::PONTO_VIRGULA, "';'");
    }

    void parseOutput() {
        expect(TokenType::SAIDA, "'saida'");
        expect(TokenType::PARENTESE_ESQ, "'('");
        parseExpression();
        expect(TokenType::PARENTESE_DIR, "')'");
        expect(TokenType::PONTO_VIRGULA, "';'");
    }

    void parseSelection() {
        Token selection = expect(TokenType::SE, "'se'");
        expect(TokenType::PARENTESE_ESQ, "'('");
        const string conditionType = parseExpression();
        checkBoolean(conditionType, selection.line, "se");
        expect(TokenType::PARENTESE_DIR, "')'");
        parseBlock();

        while (accept(TokenType::SENAOSE)) {
            Token elseIf = tokens[index - 1];
            expect(TokenType::PARENTESE_ESQ, "'('");
            const string elseIfType = parseExpression();
            checkBoolean(elseIfType, elseIf.line, "senaose");
            expect(TokenType::PARENTESE_DIR, "')'");
            parseBlock();
        }

        if (accept(TokenType::SENAO)) {
            parseBlock();
        }
    }

    void parseWhile() {
        Token loop = expect(TokenType::ENQUANTO, "'enquanto'");
        expect(TokenType::PARENTESE_ESQ, "'('");
        const string conditionType = parseExpression();
        checkBoolean(conditionType, loop.line, "enquanto");
        expect(TokenType::PARENTESE_DIR, "')'");
        parseBlock();
    }

    void parseFor() {
        Token loop = expect(TokenType::PARA, "'para'");
        expect(TokenType::PARENTESE_ESQ, "'('");
        parseAssignment(false);
        expect(TokenType::PONTO_VIRGULA, "';'");
        const string conditionType = parseExpression();
        checkBoolean(conditionType, loop.line, "para");
        expect(TokenType::PONTO_VIRGULA, "';'");
        parseAssignment(false);
        expect(TokenType::PARENTESE_DIR, "')'");
        parseBlock();
    }

    string parseExpression() {
        string type = parseRelational();
        while (current().type == TokenType::OP_LOGICO) {
            Token op = tokens[index++];
            const string rightType = parseRelational();
            if (type != "bool" || rightType != "bool") {
                reportError(op.line, "o operador '" + op.value +
                            "' exige operandos bool");
                type.clear();
            } else {
                type = "bool";
            }
        }
        return type;
    }

    string parseRelational() {
        string leftType = parseAdditive();
        if (current().type != TokenType::OP_RELACIONAL) return leftType;

        Token op = tokens[index++];
        const string rightType = parseAdditive();
        const bool numericOperands = isNumeric(leftType) && isNumeric(rightType);
        const bool equalityOperator = op.value == "=" || op.value == "!=";
        const bool sameComparableType = leftType == rightType &&
            (leftType == "bool" || leftType == "string");

        if (!numericOperands && !(equalityOperator && sameComparableType)) {
            reportError(op.line, "operandos incompatíveis para o operador '" +
                        op.value + "': '" + leftType + "' e '" + rightType + "'");
            return "";
        }
        return "bool";
    }

    string parseAdditive() {
        string type = parseTerm();
        while (current().type == TokenType::OP_SOMA ||
               current().type == TokenType::OP_SUB) {
            Token op = tokens[index++];
            const string rightType = parseTerm();
            if (!isNumeric(type) || !isNumeric(rightType)) {
                reportError(op.line, "o operador '" + op.value +
                            "' exige operandos numéricos");
                type.clear();
            } else if (type == "real" || rightType == "real") {
                type = "real";
            } else {
                type = "int";
            }
        }
        return type;
    }

    string parseTerm() {
        string type = parseUnary();
        while (current().type == TokenType::OP_MULT ||
               current().type == TokenType::OP_DIV) {
            Token op = tokens[index++];
            const string rightType = parseUnary();
            if (!isNumeric(type) || !isNumeric(rightType)) {
                reportError(op.line, "o operador '" + op.value +
                            "' exige operandos numéricos");
                type.clear();
            } else if (type == "real" || rightType == "real") {
                type = "real";
            } else {
                type = "int";
            }
        }
        return type;
    }

    string parseUnary() {
        if (current().type == TokenType::OP_SUB) {
            Token op = tokens[index++];
            const string type = parseUnary();
            if (!isNumeric(type)) {
                reportError(op.line, "o operador unário '-' exige um operando numérico");
                return "";
            }
            return type;
        }
        return parsePrimary();
    }

    string parsePrimary() {
        Token token = current();
        switch (token.type) {
            case TokenType::IDENTIFICADOR: {
                ++index;
                const string type = lookup(token.value);
                if (type.empty()) {
                    reportError(token.line, "variável '" + token.value + "' não foi declarada");
                }
                return type;
            }
            case TokenType::LITERAL_INT:
                ++index;
                return "int";
            case TokenType::LITERAL_REAL:
                ++index;
                return "real";
            case TokenType::LITERAL_STRING:
                ++index;
                return "string";
            case TokenType::LITERAL_BOOL:
                ++index;
                return "bool";
            case TokenType::PARENTESE_ESQ: {
                ++index;
                string type = parseExpression();
                expect(TokenType::PARENTESE_DIR, "')'");
                return type;
            }
            default:
                reportError(token.line, "expressão inválida");
                return "";
        }
    }

public:
    explicit SemanticAnalyzer(vector<Token> tokenList,
                              const string& logName = "log_semantico.txt")
        : tokens(std::move(tokenList)), logFile(logName, ios::out) {
        if (!logFile.is_open()) {
            cerr << "Erro ao criar o arquivo de log semântico: " << logName << endl;
        }
    }

    bool analyze() {
        if (!logFile.is_open()) return false;

        expect(TokenType::FUNC, "'func'");
        expect(TokenType::PRINCIPAL, "'principal'");
        parseBlock();
        expect(TokenType::FIM, "fim do arquivo");

        if (!errorFlag) {
            cout << "Análise semântica concluída com sucesso!" << endl;
            logFile << "Análise semântica concluída com sucesso!" << endl;
            return true;
        }
        cout << "Erro de compilação" << endl;
        logFile << "Erro de compilação" << endl;
        return false;
    }
};

int main(int const argc, const char* argv[]) {
    if (argc < 2) {
        cout << "Uso correto: <nome_do_executavel> <caminho_do_arquivo>" << endl;
        return 1;
    }

    ifstream file(argv[1]);
    if (!file.is_open()) {
        cout << "Erro ao abrir o arquivo." << endl;
        return 1;
    }
    
    string logName;
    if (argc >= 3) {
        logName = argv[2];
    }
    else {
        logName = "log.txt";
    }

    string line, sourceCode;
    while (getline(file, line)) {
        sourceCode += line + '\n';
    }
    file.close();

    LexicalAnalyzer lexer(sourceCode);
    vector<Token> tokens = lexer.tokenize();
    tokens.emplace_back(TokenType::FIM, "$", -1);

    carregarGramaticaDeArquivo("gramatica.txt");
    carregarConjuntoDeArquivo("first.txt", FIRST);
    carregarConjuntoDeArquivo("follow.txt", FOLLOW);
    construirTabelaLL1();

    bool syntaxOk = false;
    {
        ParserSintatico parser(tokens, logName);
        syntaxOk = parser.parse();
    }
    if (!syntaxOk) return 1;

    SemanticAnalyzer semanticAnalyzer(tokens);
    return semanticAnalyzer.analyze() ? 0 : 1;
}
