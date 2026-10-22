#include "../../source/compiler/codegen.h"
#include "../../source/compiler/lexer.h"
#include "../../source/compiler/parser.h"
#include "../catch2/catch_amalgamated.hpp"

using namespace compiler;

TEST_CASE("Parser + CodeGen Integration: Simple assignment",
          "[parser][codegen]") {
  std::string source = "x = 42\n";

  Lexer lexer(source);
  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors()); // Should have no errors
  REQUIRE(program->statements.size() > 0);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("qb_x = 42") != std::string::npos);
  INFO("Generated code:\n" << code);
}

TEST_CASE("Parser + CodeGen Integration: PRINT statement",
          "[parser][codegen]") {
  std::string source = "PRINT \"Hello, World!\"\n";

  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors());
  REQUIRE(program->statements.size() > 0);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("Hello, World!") != std::string::npos);
  INFO("Generated code:\n" << code);
}

TEST_CASE("Parser + CodeGen Integration: IF statement", "[parser][codegen]") {
  std::string source = "IF x > 5 THEN\n    y = 10\nEND IF\n";

  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors());
  REQUIRE(program->statements.size() > 0);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("if") != std::string::npos);
  INFO("Generated code:\n" << code);
}

TEST_CASE("Parser + CodeGen Integration: FOR loop", "[parser][codegen]") {
  std::string source = "FOR i = 1 TO 10\n    PRINT i\nNEXT i\n";

  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors());
  REQUIRE(program->statements.size() > 0);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("qb_i = 1") != std::string::npos);
  INFO("Generated code:\n" << code);
}

TEST_CASE("Parser + CodeGen Integration: Multiple statements",
          "[parser][codegen]") {
  std::string source = "x = 10\ny = 20\nz = x + y\n";

  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors());
  REQUIRE(program->statements.size() >= 3);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("qb_x = 10") != std::string::npos);
  REQUIRE(code.find("qb_y = 20") != std::string::npos);
  REQUIRE(code.find("qb_z") != std::string::npos);
  INFO("Generated code:\n" << code);
}

TEST_CASE("Parser + CodeGen Integration: DIM statement", "[parser][codegen]") {
  std::string source = "DIM x AS LONG\n";

  Parser parser(source);
  auto program = parser.parse_program();

  REQUIRE_FALSE(parser.has_errors());
  REQUIRE(program->statements.size() > 0);

  CodeGenerator codegen;
  std::string code = codegen.generate(*program);

  REQUIRE_FALSE(code.empty());
  REQUIRE(code.find("qb_x") != std::string::npos);
  INFO("Generated code:\n" << code);
}
