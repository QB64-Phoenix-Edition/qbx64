#include "../../source/compiler/lexer.h"
#include "../catch2/catch_amalgamated.hpp"

using namespace compiler;

TEST_CASE("Lexer: Basic keywords", "[lexer]") {
  Lexer lexer("PRINT INPUT IF THEN ELSE FOR TO NEXT");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);
  REQUIRE(token.value == "PRINT");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);
  REQUIRE(token.value == "INPUT");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_IF);
  REQUIRE(token.value == "IF");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_THEN);
  REQUIRE(token.value == "THEN");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_ELSE);
  REQUIRE(token.value == "ELSE");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_FOR);
  REQUIRE(token.value == "FOR");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_TO);
  REQUIRE(token.value == "TO");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_NEXT);
  REQUIRE(token.value == "NEXT");
}

TEST_CASE("Lexer: Case-insensitive keywords", "[lexer]") {
  Lexer lexer("print Print PRINT");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);
}

TEST_CASE("Lexer: Arithmetic operators", "[lexer]") {
  Lexer lexer("+ - * / \\ ^");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_PLUS);
  REQUIRE(token.value == "+");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_MINUS);
  REQUIRE(token.value == "-");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_MULTIPLY);
  REQUIRE(token.value == "*");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_DIVIDE);
  REQUIRE(token.value == "/");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_INT_DIVIDE);
  REQUIRE(token.value == "\\");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_POWER);
  REQUIRE(token.value == "^");
}

TEST_CASE("Lexer: Comparison operators", "[lexer]") {
  Lexer lexer("= < > <= >= <> ><");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_ASSIGN);
  REQUIRE(token.value == "=");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_LESS);
  REQUIRE(token.value == "<");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_GREATER);
  REQUIRE(token.value == ">");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_LESS_EQUAL);
  REQUIRE(token.value == "<=");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_GREATER_EQUAL);
  REQUIRE(token.value == ">=");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_NOT_EQUAL);
  REQUIRE(token.value == "<>");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_NOT_EQUAL);
  REQUIRE(token.value == "><");
}

TEST_CASE("Lexer: Punctuation", "[lexer]") {
  Lexer lexer("( ) [ ] , ; : . ? ! # $ % &");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::LPAREN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::RPAREN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LBRACKET);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::RBRACKET);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::COMMA);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::SEMICOLON);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::COLON);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::DOT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::QUESTION);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::EXCLAMATION);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::HASH);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::DOLLAR);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::PERCENT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::AMPERSAND);
}

TEST_CASE("Lexer: String literals", "[lexer]") {
  Lexer lexer("\"Hello\" \"World\" \"\"");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Hello");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "World");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "");
}

TEST_CASE("Lexer: Identifiers", "[lexer]") {
  Lexer lexer("variable myVar _temp x1");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "variable");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "myVar");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "_temp");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "x1");
}

TEST_CASE("Lexer: Line numbers", "[lexer]") {
  Lexer lexer("10 PRINT\n20 INPUT\n30 END");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "10");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::NEWLINE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "20");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::NEWLINE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "30");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_END);
}

TEST_CASE("Lexer: REM comment", "[lexer]") {
  Lexer lexer("PRINT \"Hello\" REM This is a comment\nPRINT \"World\"");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Hello");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "World");
}

TEST_CASE("Lexer: Apostrophe comment", "[lexer]") {
  Lexer lexer("PRINT \"Hello\" ' This is a comment\nPRINT \"World\"");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Hello");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "World");
}

TEST_CASE("Lexer: Complex expression", "[lexer]") {
  Lexer lexer("x = (a + b) * c / 2.5");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "x");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_ASSIGN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LPAREN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "a");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_PLUS);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "b");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::RPAREN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_MULTIPLY);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "c");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_DIVIDE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::FLOAT_LITERAL);
  REQUIRE(token.value == "2.5");
}

TEST_CASE("Lexer: FOR loop", "[lexer]") {
  Lexer lexer("FOR i = 1 TO 10 STEP 2");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_FOR);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "i");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_ASSIGN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::INTEGER_LITERAL);
  REQUIRE(token.value == "1");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_TO);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::INTEGER_LITERAL);
  REQUIRE(token.value == "10");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_STEP);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::INTEGER_LITERAL);
  REQUIRE(token.value == "2");
}

TEST_CASE("Lexer: IF statement", "[lexer]") {
  Lexer lexer("IF x > 0 THEN PRINT \"Positive\"");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_IF);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "x");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::OP_GREATER);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::INTEGER_LITERAL);
  REQUIRE(token.value == "0");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_THEN);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Positive");
}

TEST_CASE("Lexer: Location tracking", "[lexer]") {
  Lexer lexer("PRINT\n\"Hello\"\nPRINT");

  Token token = lexer.next_token();
  REQUIRE(token.location.line == 1);
  REQUIRE(token.location.column == 1);

  token =
      lexer.next_token(); // NEWLINE (reports line 2 after consuming newline)
  REQUIRE(token.location.line == 2);

  token = lexer.next_token(); // "Hello"
  REQUIRE(token.location.line == 2);
  REQUIRE(token.location.column == 1);

  token =
      lexer.next_token(); // NEWLINE (reports line 3 after consuming newline)
  REQUIRE(token.location.line == 3);

  token = lexer.next_token(); // PRINT
  REQUIRE(token.location.line == 3);
  REQUIRE(token.location.column == 1);
}

TEST_CASE("Lexer: End of file", "[lexer]") {
  Lexer lexer("PRINT");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::END_OF_FILE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::END_OF_FILE);
}

TEST_CASE("Lexer: Empty source", "[lexer]") {
  Lexer lexer("");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::END_OF_FILE);
}

TEST_CASE("Lexer: Peek token", "[lexer]") {
  Lexer lexer("PRINT INPUT");

  Token peeked = lexer.peek_token();
  REQUIRE(peeked.type == TokenType::KW_PRINT);

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);
  REQUIRE(token.value == peeked.value);

  peeked = lexer.peek_token();
  REQUIRE(peeked.type == TokenType::KW_INPUT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);
}

TEST_CASE("Lexer: Multi-level peek", "[lexer]") {
  Lexer lexer("PRINT INPUT END");

  Token peeked = lexer.peek_token(0);
  REQUIRE(peeked.type == TokenType::KW_PRINT);

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  peeked = lexer.peek_token(0);
  REQUIRE(peeked.type == TokenType::KW_INPUT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_END);
}

TEST_CASE("Lexer: Reset", "[lexer]") {
  Lexer lexer("PRINT INPUT");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  lexer.reset();

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);
}

TEST_CASE("Lexer: Unterminated string", "[lexer]") {
  Lexer lexer("\"Hello");

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::ERROR);
}

TEST_CASE("Lexer: Token convenience methods", "[lexer]") {
  Lexer lexer("PRINT 123 \"Hello\" x");

  Token token = lexer.next_token();
  REQUIRE(token.is_keyword() == true);
  REQUIRE(token.is_operator() == false);
  REQUIRE(token.is_literal() == false);
  REQUIRE(token.is_identifier() == false);

  token = lexer.next_token();
  REQUIRE(token.is_keyword() == false);
  REQUIRE(token.is_operator() == false);
  REQUIRE(token.is_literal() == true);
  REQUIRE(token.is_identifier() == false);

  token = lexer.next_token();
  REQUIRE(token.is_keyword() == false);
  REQUIRE(token.is_operator() == false);
  REQUIRE(token.is_literal() == true);
  REQUIRE(token.is_identifier() == false);

  token = lexer.next_token();
  REQUIRE(token.is_keyword() == false);
  REQUIRE(token.is_operator() == false);
  REQUIRE(token.is_literal() == false);
  REQUIRE(token.is_identifier() == true);
}

TEST_CASE("Lexer: Multi-line program", "[lexer]") {
  std::string source = "10 PRINT \"Hello, World!\"\n"
                       "20 INPUT \"Name: \", name$\n"
                       "30 PRINT \"Hello, \"; name$\n"
                       "40 END";

  Lexer lexer(source);

  Token token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "10");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Hello, World!");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::NEWLINE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "20");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_INPUT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Name: ");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::COMMA);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "name$");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::NEWLINE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "30");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_PRINT);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::STRING_LITERAL);
  REQUIRE(token.value == "Hello, ");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::SEMICOLON);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::IDENTIFIER);
  REQUIRE(token.value == "name$");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::NEWLINE);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::LINE_NUMBER);
  REQUIRE(token.value == "40");

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::KW_END);

  token = lexer.next_token();
  REQUIRE(token.type == TokenType::END_OF_FILE);
}
