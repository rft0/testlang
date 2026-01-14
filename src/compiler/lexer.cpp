#include "lexer.h"
#include <cctype>

Lexer::Lexer(std::string_view source) : source(source) {}

std::vector<Token> Lexer::scanTokens() {
    while (!isAtEnd()) {
        start = current;
        startColumn = column;
        scanToken();
    }
    
    tokens.push_back({TokenType::TOKEN_EOF, "", line, column});
    return tokens;
}

bool Lexer::isAtEnd() {
    return current >= source.length();
}

char Lexer::advance() {
    column++;
    return source[current++];
}

char Lexer::peek() {
    if (isAtEnd()) return '\0';
    return source[current];
}

char Lexer::peekNext() {
    if (current + 1 >= source.length()) return '\0';
    return source[current + 1];
}

bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source[current] != expected) return false;
    
    current++;
    column++;
    return true;
}

void Lexer::addToken(TokenType type) {
    std::string_view text = source.substr(start, current - start);
    tokens.push_back({type, text, line, startColumn});
}

void Lexer::scanToken() {
    char c = advance();
    switch (c) {
        case '(': addToken(TokenType::TOKEN_LPAREN); break;
        case ')': addToken(TokenType::TOKEN_RPAREN); break;
        case '{': addToken(TokenType::TOKEN_LBRACE); break;
        case '}': addToken(TokenType::TOKEN_RBRACE); break;
        case ',': addToken(TokenType::TOKEN_COMMA); break;
        case ';': addToken(TokenType::TOKEN_SEMICOLON); break;
        case '[': addToken(TokenType::TOKEN_LBRACKET); break;
        case ']': addToken(TokenType::TOKEN_RBRACKET); break;
        case '.': addToken(TokenType::TOKEN_DOT); break;
        case ':': 
            if (match(':')) addToken(TokenType::TOKEN_EQUAL_EQUAL); // Wait, :: is unused in current spec, maybe module usage later?
            // Actually spec said "::" but I don't see it used in example "let i: i32".
            // Let's stick strictly to example. "let i: i32". So ':' is COLON.
            // But spec said "Operators: =, ::, ->". I'll add :: just in case.
            else addToken(TokenType::TOKEN_COLON); 
            break;
        case '-':
            if (match('>')) addToken(TokenType::TOKEN_ARROW);
            else if (match('=')) addToken(TokenType::TOKEN_MINUS_EQUAL);
            else addToken(TokenType::TOKEN_MINUS);
            break;
        case '+':
            if (match('=')) addToken(TokenType::TOKEN_PLUS_EQUAL);
            else addToken(TokenType::TOKEN_PLUS);
            break;
        case '*':
            if (match('=')) addToken(TokenType::TOKEN_STAR_EQUAL);
            else addToken(TokenType::TOKEN_STAR);
            break;
        case '/':
            if (peek() == '/') {
                // Comment
                while (peek() != '\n' && !isAtEnd()) advance();
            } else if (match('=')) {
                addToken(TokenType::TOKEN_SLASH_EQUAL);
            } else {
                addToken(TokenType::TOKEN_SLASH);
            }
            break;
        case '!':
            addToken(match('=') ? TokenType::TOKEN_BANG_EQUAL : TokenType::TOKEN_BANG);
            break;
        case '=':
            if (match('=')) addToken(TokenType::TOKEN_EQUAL_EQUAL);
            else addToken(TokenType::TOKEN_EQUAL);
            break;
        case '&':
            if (match('&')) addToken(TokenType::TOKEN_AND_AND);
            else addToken(TokenType::TOKEN_AMPERSAND);
            break;
        case '|':
            if (match('|')) addToken(TokenType::TOKEN_OR_OR);
            else addToken(TokenType::TOKEN_PIPE);
            break;
        case '<':
            if (match('<')) addToken(TokenType::TOKEN_LSHIFT);
            else if (match('=')) addToken(TokenType::TOKEN_LESS_EQUAL);
            else addToken(TokenType::TOKEN_LESS);
            break;
        case '>':
            if (match('>')) addToken(TokenType::TOKEN_RSHIFT);
            else if (match('=')) addToken(TokenType::TOKEN_GREATER_EQUAL);
            else addToken(TokenType::TOKEN_GREATER);
            break;
        case '^': addToken(TokenType::TOKEN_CARET); break;
        case '~': addToken(TokenType::TOKEN_TILDE); break;
        case '#':
            // Comment
            while (peek() != '\n' && !isAtEnd()) advance();
            break;
        
        case ' ':
        case '\r':
        case '\t':
            // Ignore whitespace
            break;
            
        case '\n':
            line++;
            column = 1;
            break;
            
        case '"': string(); break;
        
        default:
            if (std::isdigit(c)) {
                number();
            } else if (std::isalpha(c) || c == '_') {
                identifier();
            } else {
                // Unexpected character
            }
            break;
    }
}

void Lexer::string() {
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\n') {
            line++;
            column = 1;
        }
        advance();
    }
    
    if (isAtEnd()) {
        // Unterminated string
        return;
    }
    
    advance(); // Closing "
    addToken(TokenType::TOKEN_STRING);
}

void Lexer::number() {
    while (std::isdigit(peek())) advance();
    
    if (peek() == '.' && std::isdigit(peekNext())) {
        advance(); // Consume .
        while (std::isdigit(peek())) advance();
    }
    
    addToken(TokenType::TOKEN_NUMBER);
}

void Lexer::identifier() {
    while (std::isalnum(peek()) || peek() == '_') advance();
    
    std::string_view text = source.substr(start, current - start);
    
    TokenType type = TokenType::TOKEN_IDENTIFIER;
    if (text == "let") type = TokenType::TOKEN_LET;
    else if (text == "const") type = TokenType::TOKEN_CONST;
    else if (text == "fn") type = TokenType::TOKEN_FN;
    else if (text == "if") type = TokenType::TOKEN_IF;
    else if (text == "else") type = TokenType::TOKEN_ELSE;
    else if (text == "while") type = TokenType::TOKEN_WHILE;
    else if (text == "return") type = TokenType::TOKEN_RETURN;
    else if (text == "true") type = TokenType::TOKEN_TRUE;
    else if (text == "false") type = TokenType::TOKEN_FALSE;
    else if (text == "nil") type = TokenType::TOKEN_NIL;
    
    addToken(type);
}
