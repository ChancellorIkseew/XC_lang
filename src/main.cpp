#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// ==========================================
// 1. ЛЕКСЕР (Tokenizer)
// ==========================================
enum class TokenKind {
    KwI32,
    KwReturn,
    Ident,
    IntLit,
    LParen,    // (
    RParen,    // )
    LBrace,    // {
    RBrace,    // }
    Semicolon, // ;
    Eof
};

struct Token {
    TokenKind kind;
    std::string_view text;
    int line;
};

class Lexer {
    std::string_view src;
    size_t pos = 0;
    int line = 1;
public:
    explicit Lexer(std::string_view source) : src(source) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos < src.size()) {
            char c = src[pos];

            if (std::isspace(static_cast<unsigned char>(c))) {
                if (c == '\n') line++;
                pos++;
                continue;
            }

            // Однострочные комментарии //
            if (c == '/' && pos + 1 < src.size() && src[pos + 1] == '/') {
                while (pos < src.size() && src[pos] != '\n') pos++;
                continue;
            }

            // Идентификаторы и ключевые слова
            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                size_t start = pos;
                while (pos < src.size() && (std::isalnum(static_cast<unsigned char>(src[pos])) || src[pos] == '_')) {
                    pos++;
                }
                std::string_view word = src.substr(start, pos - start);
                TokenKind kind = TokenKind::Ident;
                if (word == "I32") kind = TokenKind::KwI32;
                else if (word == "return") kind = TokenKind::KwReturn;
                tokens.push_back({ kind, word, line });
                continue;
            }

            // Целые числа
            if (std::isdigit(static_cast<unsigned char>(c))) {
                size_t start = pos;
                while (pos < src.size() && std::isdigit(static_cast<unsigned char>(src[pos]))) {
                    pos++;
                }
                tokens.push_back({ TokenKind::IntLit, src.substr(start, pos - start), line });
                continue;
            }

            // Одиночные символы
            pos++;
            switch (c) {
            case '(': tokens.push_back({ TokenKind::LParen, "(", line }); break;
            case ')': tokens.push_back({ TokenKind::RParen, ")", line }); break;
            case '{': tokens.push_back({ TokenKind::LBrace, "{", line }); break;
            case '}': tokens.push_back({ TokenKind::RBrace, "}", line }); break;
            case ';': tokens.push_back({ TokenKind::Semicolon, ";", line }); break;
            default:
                throw std::runtime_error("Неизвестный символ в строке " + std::to_string(line));
            }
        }
        tokens.push_back({ TokenKind::Eof, "", line });
        return tokens;
    }
};

// ==========================================
// 2. AST (Абстрактное синтаксическое дерево)
// ==========================================
struct IntLiteralExpr {
    int value;
};

struct ReturnStmt {
    IntLiteralExpr expr;
};

struct FunctionDecl {
    std::string return_type;
    std::string name;
    std::vector<ReturnStmt> body;
};

// ==========================================
// 3. ПАРСЕР (Recursive Descent)
// ==========================================
class Parser {
    const std::vector<Token>& tokens;
    size_t idx = 0;

    const Token& peek() const { return tokens[idx]; }
    const Token& advance() { return tokens[idx++]; }

    const Token& expect(TokenKind expected, std::string_view err_msg) {
        if (peek().kind != expected) {
            throw std::runtime_error("Ошибка синтаксиса (строка " + std::to_string(peek().line) + "): " + std::string(err_msg));
        }
        return advance();
    }

public:
    explicit Parser(const std::vector<Token>& toks) : tokens(toks) {}

    FunctionDecl parse_function() {
        expect(TokenKind::KwI32, "Ожидался тип возврата 'I32'");
        Token name_tok = expect(TokenKind::Ident, "Ожидалось имя функции");
        expect(TokenKind::LParen, "Ожидалась '('");
        expect(TokenKind::RParen, "Ожидалась ')'");
        expect(TokenKind::LBrace, "Ожидалась '{'");

        std::vector<ReturnStmt> stmts;
        while (peek().kind != TokenKind::RBrace && peek().kind != TokenKind::Eof) {
            expect(TokenKind::KwReturn, "Ожидалось 'return'");
            Token num_tok = expect(TokenKind::IntLit, "Ожидалось число");
            expect(TokenKind::Semicolon, "Ожидалась ';'");
            stmts.push_back(ReturnStmt{ IntLiteralExpr{ std::stoi(std::string(num_tok.text)) } });
        }

        expect(TokenKind::RBrace, "Ожидалась '}'");
        return FunctionDecl{ "int32_t", std::string(name_tok.text), std::move(stmts) };
    }
};

// ==========================================
// 4. ГЕНЕРАТОР C-КОДА
// ==========================================
class CCodegen {
public:
    std::string generate(const FunctionDecl& fn) {
        std::string out;
        out += "// Сгенерировано автоматически\n";
        out += "#include <stdint.h>\n\n";
        out += fn.return_type + " " + fn.name + "(void) {\n";
        for (const auto& stmt : fn.body) {
            out += "    return " + std::to_string(stmt.expr.value) + ";\n";
        }
        out += "}\n";
        return out;
    }
};

// ==========================================
// 5. ТОЧКА ВХОДА И ДРАЙВЕР СБОРКИ
// ==========================================
int main() {
    // Тестовый исходный код на вашем языке
    std::string_view source_code = R"(
        // Первая программа
        I32 main() {
            return 42;
        }
    )";

    try {
        // 1. Лексический анализ
        Lexer lexer(source_code);
        std::vector<Token> tokens = lexer.tokenize();

        // 2. Синтаксический анализ
        Parser parser(tokens);
        FunctionDecl ast = parser.parse_function();

        // 3. Генерация C-кода
        CCodegen codegen;
        std::string c_code = codegen.generate(ast);

        std::cout << "--- Сгенерированный C-код ---\n" << c_code << "-----------------------------\n";

        // Сохраняем во временный файл out.c
        {
            std::ofstream out_file("out.c");
            out_file << c_code;
        }

        // 4. Вызов Clang на Windows
        int compile_status = std::system("clang out.c -std=c17 -o out.exe");
        if (compile_status != 0) {
            std::cerr << "Ошибка компиляции C-кода (проверьте, установлен ли clang в PATH).\n";
            return 1;
        }

        // 5. Запуск скомпилированной программы и проверка кода возврата
        int run_status = std::system("out.exe");
        std::cout << "Программа out.exe завершилась с кодом: " << run_status << "\n";

    }
    catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        return 1;
    }

    return 0;
}
