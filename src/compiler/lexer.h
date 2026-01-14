#ifndef __LEXER_H__
#define __LEXER_H__

#include "token.h"
#include <string>
#include <string_view>
#include <vector>

class Lexer {
public:
    Lexer(std::string_view source);
    std::vector<Token> scanTokens();

private:
    std::string_view source;
    int start = 0;
    int current = 0;
    int line = 1;
    int column = 1;
    int startColumn = 1;
    std::vector<Token> tokens;

    bool isAtEnd();
    char advance();
    char peek();
    char peekNext();
    bool match(char expected);
    void addToken(TokenType type);
    void scanToken();
    void string();
    void number();
    void identifier();
};

#endif
