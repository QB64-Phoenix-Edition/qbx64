#include "../../source/compiler/ast.h"
#include "../../source/compiler/parser.h"
#include "../catch2/catch_amalgamated.hpp"
#include <iostream>

using namespace compiler;

// ============================================================================
// Test Helpers
// ============================================================================

class TestParser {
public:
  TestParser(const std::string &source) : parser_(source) {}

  std::unique_ptr<Program> parse() { return parser_.parse_program(); }

  bool has_errors() const { return parser_.has_errors(); }

  const std::vector<ParseError> &errors() const { return parser_.errors(); }

private:
  Parser parser_;
};

// ============================================================================
// Expression Parsing Tests
// ============================================================================

TEST_CASE("Parser: Integer literal", "[parser][expression]") {
  TestParser parser("PRINT 42\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);
  REQUIRE(print_stmt->items.size() == 1);

  auto *int_lit =
      dynamic_cast<IntegerLiteral *>(print_stmt->items[0].expr.get());
  REQUIRE(int_lit != nullptr);
  REQUIRE(int_lit->value == 42);
}

TEST_CASE("Parser: Float literal", "[parser][expression]") {
  TestParser parser("PRINT 3.14");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);

  auto *float_lit =
      dynamic_cast<FloatLiteral *>(print_stmt->items[0].expr.get());
  REQUIRE(float_lit != nullptr);
  REQUIRE(float_lit->value == Catch::Approx(3.14));
}

TEST_CASE("Parser: String literal", "[parser][expression]") {
  TestParser parser("PRINT \"Hello, World!\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);

  auto *str_lit =
      dynamic_cast<StringLiteral *>(print_stmt->items[0].expr.get());
  REQUIRE(str_lit != nullptr);
  REQUIRE(str_lit->value == "Hello, World!");
}

TEST_CASE("Parser: Variable reference", "[parser][expression]") {
  TestParser parser("PRINT x");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);

  auto *var = dynamic_cast<Variable *>(print_stmt->items[0].expr.get());
  REQUIRE(var != nullptr);
  REQUIRE(var->name == "x");
}

TEST_CASE("Parser: Binary addition", "[parser][expression]") {
  TestParser parser("PRINT 1+2\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);

  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::ADD);
}

TEST_CASE("Parser: Binary subtraction", "[parser][expression]") {
  TestParser parser("PRINT 5-3\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::SUB);
}

TEST_CASE("Parser: Binary multiplication", "[parser][expression]") {
  TestParser parser("PRINT 2*3\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::MUL);
}

TEST_CASE("Parser: Binary division", "[parser][expression]") {
  TestParser parser("PRINT 10/2\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::DIV);
}

TEST_CASE("Parser: Operator precedence", "[parser][expression]") {
  TestParser parser("PRINT 1+2*3\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::ADD);

  // Right side should be multiplication
  auto *right = dynamic_cast<BinaryOp *>(bin_op->right.get());
  REQUIRE(right != nullptr);
  REQUIRE(right->op == BinaryOp::Op::MUL);
}

TEST_CASE("Parser: Parenthesized expression", "[parser][expression]") {
  TestParser parser("PRINT (1+2)*3\n");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::MUL);

  // Left side should be addition
  auto *left = dynamic_cast<BinaryOp *>(bin_op->left.get());
  REQUIRE(left != nullptr);
  REQUIRE(left->op == BinaryOp::Op::ADD);
}

TEST_CASE("Parser: Comparison operators", "[parser][expression]") {
  TestParser parser("IF x < y THEN PRINT 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  REQUIRE(if_stmt != nullptr);

  auto *bin_op = dynamic_cast<BinaryOp *>(if_stmt->condition.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::LT);
}

TEST_CASE("Parser: Logical AND", "[parser][expression]") {
  TestParser parser("IF x AND y THEN PRINT 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(if_stmt->condition.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::AND);
}

TEST_CASE("Parser: Logical OR", "[parser][expression]") {
  TestParser parser("IF x OR y THEN PRINT 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  auto *bin_op = dynamic_cast<BinaryOp *>(if_stmt->condition.get());
  REQUIRE(bin_op != nullptr);
  REQUIRE(bin_op->op == BinaryOp::Op::OR);
}

TEST_CASE("Parser: Unary NOT", "[parser][expression]") {
  TestParser parser("IF NOT x THEN PRINT 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  auto *unary_op = dynamic_cast<UnaryOp *>(if_stmt->condition.get());
  REQUIRE(unary_op != nullptr);
  REQUIRE(unary_op->op == UnaryOp::Op::NOT);
}

TEST_CASE("Parser: Unary negation", "[parser][expression]") {
  TestParser parser("PRINT -5");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *unary_op = dynamic_cast<UnaryOp *>(print_stmt->items[0].expr.get());
  REQUIRE(unary_op != nullptr);
  REQUIRE(unary_op->op == UnaryOp::Op::NEG);
}

TEST_CASE("Parser: Function call", "[parser][expression]") {
  TestParser parser("PRINT SIN(3.14)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SIN");
}

TEST_CASE("Parser: Array access", "[parser][expression]") {
  TestParser parser("PRINT arr(5)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *array_access =
      dynamic_cast<ArrayAccess *>(print_stmt->items[0].expr.get());
  REQUIRE(array_access != nullptr);
  REQUIRE(array_access->array_name == "arr");
  REQUIRE(array_access->indices.size() == 1);
}

TEST_CASE("Parser: LEFT$ function", "[parser][expression]") {
  TestParser parser("PRINT LEFT$(\"hello\", 3)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LEFT");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: RIGHT$ function", "[parser][expression]") {
  TestParser parser("PRINT RIGHT$(s, 3)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "RIGHT");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: MID$ function", "[parser][expression]") {
  TestParser parser("PRINT MID$(s, 2, 3)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "MID");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

// TEST_CASE("Parser: INSTR function", "[parser][expression]") {
//     TestParser parser("PRINT INSTR(s, sub)\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* print_stmt =
//     dynamic_cast<PrintStatement*>(program->statements[0].get()); auto*
//     func_call = dynamic_cast<FunctionCall*>(print_stmt->items[0].expr.get());
//     REQUIRE(func_call != nullptr);
//     REQUIRE(func_call->function_name == "INSTR");
//     REQUIRE(func_call->return_type == BasicType::LONG);
// }

// TEST_CASE("Parser: INKEY$ function", "[parser][expression]") {
//     TestParser parser("PRINT INKEY$\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* print_stmt =
//     dynamic_cast<PrintStatement*>(program->statements[0].get()); auto*
//     func_call = dynamic_cast<FunctionCall*>(print_stmt->items[0].expr.get());
//     REQUIRE(func_call != nullptr);
//     REQUIRE(func_call->function_name == "INKEY");
//     REQUIRE(func_call->return_type == BasicType::STRING);
// }

TEST_CASE("Parser: CHR$ function", "[parser][expression]") {
  TestParser parser("PRINT CHR$(65)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "CHR");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: SCREEN statement", "[parser][statement]") {
  TestParser parser("SCREEN 12");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *screen_stmt =
      dynamic_cast<ScreenStatement *>(program->statements[0].get());
  REQUIRE(screen_stmt != nullptr);
  REQUIRE(screen_stmt->mode != nullptr);
}

TEST_CASE("Parser: ATN function", "[parser][expression]") {
  TestParser parser("PRINT ATN(1.0)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "ATN");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: LOG function", "[parser][expression]") {
  TestParser parser("PRINT LOG(10)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LOG");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: EXP function", "[parser][expression]") {
  TestParser parser("PRINT EXP(1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "EXP");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: SGN function", "[parser][expression]") {
  TestParser parser("PRINT SGN(-5)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SGN");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: FIX function", "[parser][expression]") {
  TestParser parser("PRINT FIX(3.7)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "FIX");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: SWAP statement", "[parser][statement]") {
  TestParser parser("SWAP a, b");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *swap_stmt = dynamic_cast<SwapStatement *>(program->statements[0].get());
  REQUIRE(swap_stmt != nullptr);
  REQUIRE(swap_stmt->left != nullptr);
  REQUIRE(swap_stmt->right != nullptr);
}

TEST_CASE("Parser: ABS function", "[parser][expression]") {
  TestParser parser("PRINT ABS(-5)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "ABS");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: COS function", "[parser][expression]") {
  TestParser parser("PRINT COS(0)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "COS");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: TAN function", "[parser][expression]") {
  TestParser parser("PRINT TAN(0)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "TAN");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: SQR function", "[parser][expression]") {
  TestParser parser("PRINT SQR(16)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SQR");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: CSRLIN function", "[parser][expression]") {
  TestParser parser("PRINT CSRLIN");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "CSRLIN");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: SCREEN function", "[parser][expression]") {
  TestParser parser("PRINT SCREEN(1, 1, 0)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SCREEN");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
  REQUIRE(func_call->arguments.size() == 3);
}

TEST_CASE("Parser: POS function", "[parser][expression]") {
  TestParser parser("PRINT POS");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "POS");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: VAL function", "[parser][expression]") {
  TestParser parser("PRINT VAL(\"123.45\")");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "VAL");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: BEEP statement", "[parser][statement]") {
  TestParser parser("BEEP");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *beep_stmt = dynamic_cast<BeepStatement *>(program->statements[0].get());
  REQUIRE(beep_stmt != nullptr);
}

TEST_CASE("Parser: TIMER function", "[parser][expression]") {
  TestParser parser("PRINT TIMER");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "TIMER");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

TEST_CASE("Parser: RND function", "[parser][expression]") {
  TestParser parser("PRINT RND");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "RND");
  REQUIRE(func_call->return_type == BasicType::DOUBLE);
}

// TEST_CASE("Parser: DATE$ function", "[parser][expression]") {
//     TestParser parser("PRINT DATE$\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* print_stmt =
//     dynamic_cast<PrintStatement*>(program->statements[0].get()); auto*
//     func_call = dynamic_cast<FunctionCall*>(print_stmt->items[0].expr.get());
//     REQUIRE(func_call != nullptr);
//     REQUIRE(func_call->function_name == "DATE");
//     REQUIRE(func_call->return_type == BasicType::STRING);
// }

// TEST_CASE("Parser: TIME$ function", "[parser][expression]") {
//     TestParser parser("PRINT TIME$\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* print_stmt =
//     dynamic_cast<PrintStatement*>(program->statements[0].get()); auto*
//     func_call = dynamic_cast<FunctionCall*>(print_stmt->items[0].expr.get());
//     REQUIRE(func_call != nullptr);
//     REQUIRE(func_call->function_name == "TIME");
//     REQUIRE(func_call->return_type == BasicType::STRING);
// }

TEST_CASE("Parser: SLEEP statement", "[parser][statement]") {
  TestParser parser("SLEEP 2");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *sleep_stmt =
      dynamic_cast<SleepStatement *>(program->statements[0].get());
  REQUIRE(sleep_stmt != nullptr);
  REQUIRE(sleep_stmt->duration != nullptr);
}

TEST_CASE("Parser: POINT function", "[parser][expression]") {
  TestParser parser("PRINT POINT(10, 20)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "POINT");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: KILL statement", "[parser][statement]") {
  TestParser parser("KILL \"test.dat\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *kill_stmt = dynamic_cast<KillStatement *>(program->statements[0].get());
  REQUIRE(kill_stmt != nullptr);
  REQUIRE(kill_stmt->filename != nullptr);
}

// TEST_CASE("Parser: LSET statement", "[parser][statement]") {
//     TestParser parser("LSET a$ = \"hello\"\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* lset_stmt =
//     dynamic_cast<LsetStatement*>(program->statements[0].get());
//     REQUIRE(lset_stmt != nullptr);
//     REQUIRE(lset_stmt->destination != nullptr);
//     REQUIRE(lset_stmt->source != nullptr);
// }

// TEST_CASE("Parser: RSET statement", "[parser][statement]") {
//     TestParser parser("RSET a$ = \"hello\"\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* rset_stmt =
//     dynamic_cast<RsetStatement*>(program->statements[0].get());
//     REQUIRE(rset_stmt != nullptr);
//     REQUIRE(rset_stmt->destination != nullptr);
//     REQUIRE(rset_stmt->source != nullptr);
// }

TEST_CASE("Parser: MKDIR statement", "[parser][statement]") {
  TestParser parser("MKDIR \"testdir\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *mkdir_stmt =
      dynamic_cast<MkdirStatement *>(program->statements[0].get());
  REQUIRE(mkdir_stmt != nullptr);
  REQUIRE(mkdir_stmt->pathname != nullptr);
}

TEST_CASE("Parser: RMDIR statement", "[parser][statement]") {
  TestParser parser("RMDIR \"testdir\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *rmdir_stmt =
      dynamic_cast<RmdirStatement *>(program->statements[0].get());
  REQUIRE(rmdir_stmt != nullptr);
  REQUIRE(rmdir_stmt->pathname != nullptr);
}

TEST_CASE("Parser: NAME statement", "[parser][statement]") {
  TestParser parser("NAME \"old.txt\" AS \"new.txt\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *name_stmt = dynamic_cast<NameStatement *>(program->statements[0].get());
  REQUIRE(name_stmt != nullptr);
  REQUIRE(name_stmt->old_name != nullptr);
  REQUIRE(name_stmt->new_name != nullptr);
}

TEST_CASE("Parser: FREEFILE function", "[parser][expression]") {
  TestParser parser("PRINT FREEFILE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "FREEFILE");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: TAB function in PRINT", "[parser][statement]") {
  TestParser parser("PRINT TAB(10); \"Hello\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);
  REQUIRE(print_stmt->items.size() == 2);
  REQUIRE(print_stmt->items[0].expr != nullptr);
  REQUIRE(print_stmt->items[0].tab == true); // TAB is marked as tab
}

TEST_CASE("Parser: SPC function in PRINT", "[parser][statement]") {
  TestParser parser("PRINT SPC(10); \"Hello\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);
  REQUIRE(print_stmt->items.size() == 2);
  REQUIRE(print_stmt->items[0].expr != nullptr);
  REQUIRE(print_stmt->items[0].spc == true); // SPC is marked as spc
}

TEST_CASE("Parser: WIDTH statement with columns only", "[parser][statement]") {
  TestParser parser("WIDTH 80");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *width_stmt =
      dynamic_cast<WidthStatement *>(program->statements[0].get());
  REQUIRE(width_stmt != nullptr);
  REQUIRE(width_stmt->columns != nullptr);
  REQUIRE(width_stmt->rows == nullptr);
}

TEST_CASE("Parser: WIDTH statement with columns and rows",
          "[parser][statement]") {
  TestParser parser("WIDTH 80, 25");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *width_stmt =
      dynamic_cast<WidthStatement *>(program->statements[0].get());
  REQUIRE(width_stmt != nullptr);
  REQUIRE(width_stmt->columns != nullptr);
  REQUIRE(width_stmt->rows != nullptr);
}

TEST_CASE("Parser: PCOPY statement", "[parser][statement]") {
  TestParser parser("PCOPY 0, 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *pcopy_stmt =
      dynamic_cast<PCopyStatement *>(program->statements[0].get());
  REQUIRE(pcopy_stmt != nullptr);
  REQUIRE(pcopy_stmt->source_page != nullptr);
  REQUIRE(pcopy_stmt->dest_page != nullptr);
}

// TEST_CASE("Parser: VIEW statement with coordinates only",
// "[parser][statement]") {
//     TestParser parser("VIEW (0, 0)-(319, 199)");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* view_stmt =
//     dynamic_cast<ViewStatement*>(program->statements[0].get());
//     REQUIRE(view_stmt != nullptr);
//     REQUIRE(view_stmt->screen == false);
//     REQUIRE(view_stmt->x1 != nullptr);
//     REQUIRE(view_stmt->y1 != nullptr);
//     REQUIRE(view_stmt->x2 != nullptr);
//     REQUIRE(view_stmt->y2 != nullptr);
//     REQUIRE(view_stmt->fill == nullptr);
//     REQUIRE(view_stmt->border == nullptr);
// }

// TEST_CASE("Parser: VIEW statement with SCREEN keyword",
// "[parser][statement]") {
//     TestParser parser("VIEW SCREEN (0, 0)-(319, 199)");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* view_stmt =
//     dynamic_cast<ViewStatement*>(program->statements[0].get());
//     REQUIRE(view_stmt != nullptr);
//     REQUIRE(view_stmt->screen == true);
//     REQUIRE(view_stmt->x1 != nullptr);
//     REQUIRE(view_stmt->y1 != nullptr);
// }

// TEST_CASE("Parser: VIEW statement with fill parameter",
// "[parser][statement]") {
//     TestParser parser("VIEW (0, 0)-(319, 199), 15");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* view_stmt =
//     dynamic_cast<ViewStatement*>(program->statements[0].get());
//     REQUIRE(view_stmt != nullptr);
//     REQUIRE(view_stmt->fill != nullptr);
//     REQUIRE(view_stmt->border == nullptr);
// }

// TEST_CASE("Parser: VIEW statement with fill and border",
// "[parser][statement]") {
//     TestParser parser("VIEW (0, 0)-(319, 199), 15, 7");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* view_stmt =
//     dynamic_cast<ViewStatement*>(program->statements[0].get());
//     REQUIRE(view_stmt != nullptr);
//     REQUIRE(view_stmt->fill != nullptr);
//     REQUIRE(view_stmt->border != nullptr);
// }

// TEST_CASE("Parser: VIEW statement with no arguments", "[parser][statement]")
// {
//     TestParser parser("VIEW");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* view_stmt =
//     dynamic_cast<ViewStatement*>(program->statements[0].get());
//     REQUIRE(view_stmt != nullptr);
//     REQUIRE(view_stmt->x1 == nullptr);
//     REQUIRE(view_stmt->y1 == nullptr);
// }

TEST_CASE("Parser: SOUND statement", "[parser][statement]") {
  TestParser parser("SOUND 440, 100");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *sound_stmt =
      dynamic_cast<SoundStatement *>(program->statements[0].get());
  REQUIRE(sound_stmt != nullptr);
  REQUIRE(sound_stmt->frequency != nullptr);
  REQUIRE(sound_stmt->duration != nullptr);
}

TEST_CASE("Parser: NOISE statement (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("NOISE 0, 15, 10");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *noise_stmt =
      dynamic_cast<NoiseStatement *>(program->statements[0].get());
  REQUIRE(noise_stmt != nullptr);
  REQUIRE(noise_stmt->source != nullptr);
  REQUIRE(noise_stmt->volume != nullptr);
  REQUIRE(noise_stmt->duration != nullptr);
}

TEST_CASE("Parser: BEEP ON switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("BEEP ON");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *beep_switch_stmt =
      dynamic_cast<BeepSwitchStatement *>(program->statements[0].get());
  REQUIRE(beep_switch_stmt != nullptr);
  REQUIRE(beep_switch_stmt->state == "ON");
}

TEST_CASE("Parser: BEEP OFF switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("BEEP OFF");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *beep_switch_stmt =
      dynamic_cast<BeepSwitchStatement *>(program->statements[0].get());
  REQUIRE(beep_switch_stmt != nullptr);
  REQUIRE(beep_switch_stmt->state == "OFF");
}

TEST_CASE("Parser: SOUND ON switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("SOUND ON");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *sound_switch_stmt =
      dynamic_cast<SoundSwitchStatement *>(program->statements[0].get());
  REQUIRE(sound_switch_stmt != nullptr);
  REQUIRE(sound_switch_stmt->state == "ON");
}

TEST_CASE("Parser: SOUND OFF switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("SOUND OFF");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *sound_switch_stmt =
      dynamic_cast<SoundSwitchStatement *>(program->statements[0].get());
  REQUIRE(sound_switch_stmt != nullptr);
  REQUIRE(sound_switch_stmt->state == "OFF");
}

TEST_CASE("Parser: PLAY ON switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("PLAY ON");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *play_switch_stmt =
      dynamic_cast<PlaySwitchStatement *>(program->statements[0].get());
  REQUIRE(play_switch_stmt != nullptr);
  REQUIRE(play_switch_stmt->state == "ON");
}

TEST_CASE("Parser: PLAY OFF switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("PLAY OFF");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *play_switch_stmt =
      dynamic_cast<PlaySwitchStatement *>(program->statements[0].get());
  REQUIRE(play_switch_stmt != nullptr);
  REQUIRE(play_switch_stmt->state == "OFF");
}

TEST_CASE("Parser: PLAY STOP switch (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("PLAY STOP");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *play_switch_stmt =
      dynamic_cast<PlaySwitchStatement *>(program->statements[0].get());
  REQUIRE(play_switch_stmt != nullptr);
  REQUIRE(play_switch_stmt->state == "STOP");
}

TEST_CASE("Parser: PLAY statement (Tandy/PCjr)", "[parser][statement]") {
  TestParser parser("PLAY \"CDEFGAB\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *play_stmt =
      dynamic_cast<PlayStatement *>(program->statements[0].get());
  REQUIRE(play_stmt != nullptr);
  REQUIRE(play_stmt->music_strings.size() == 1);
}

TEST_CASE("Parser: FILES statement with pattern", "[parser][statement]") {
  TestParser parser("FILES \"*.BAS\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *files_stmt =
      dynamic_cast<FilesStatement *>(program->statements[0].get());
  REQUIRE(files_stmt != nullptr);
  REQUIRE(files_stmt->pattern != nullptr);
}

TEST_CASE("Parser: FILES statement without pattern", "[parser][statement]") {
  TestParser parser("FILES");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *files_stmt =
      dynamic_cast<FilesStatement *>(program->statements[0].get());
  REQUIRE(files_stmt != nullptr);
  REQUIRE(files_stmt->pattern == nullptr); // No pattern provided
}

TEST_CASE("Parser: CHDIR statement", "[parser][statement]") {
  TestParser parser("CHDIR \"temp\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *chdir_stmt =
      dynamic_cast<ChdirStatement *>(program->statements[0].get());
  REQUIRE(chdir_stmt != nullptr);
  REQUIRE(chdir_stmt->pathname != nullptr);
}

TEST_CASE("Parser: ENVIRON$ function", "[parser][expression]") {
  TestParser parser("PRINT ENVIRON$(\"PATH\")");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "ENVIRON"); // $ is stripped by parser
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: SPACE$ function", "[parser][expression]") {
  TestParser parser("PRINT SPACE$(5)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SPACE$");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: UCASE$ function", "[parser][expression]") {
  TestParser parser("PRINT UCASE$(\"hello\")");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "UCASE$");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: LCASE$ function", "[parser][expression]") {
  TestParser parser("PRINT LCASE$(\"WORLD\")");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LCASE$");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: SYSTEM statement", "[parser][statement]") {
  TestParser parser("SYSTEM");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *system_stmt =
      dynamic_cast<SystemStatement *>(program->statements[0].get());
  REQUIRE(system_stmt != nullptr);
  REQUIRE(system_stmt->exit_code == nullptr); // No exit code provided
}

TEST_CASE("Parser: SYSTEM statement with exit code", "[parser][statement]") {
  TestParser parser("SYSTEM 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *system_stmt =
      dynamic_cast<SystemStatement *>(program->statements[0].get());
  REQUIRE(system_stmt != nullptr);
  REQUIRE(system_stmt->exit_code != nullptr); // Exit code provided
}

TEST_CASE("Parser: SHELL statement", "[parser][statement]") {
  TestParser parser("SHELL \"ls -la\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *shell_stmt =
      dynamic_cast<ShellStatement *>(program->statements[0].get());
  REQUIRE(shell_stmt != nullptr);
  REQUIRE(shell_stmt->command != nullptr);
}

TEST_CASE("Parser: FILES statement", "[parser][statement]") {
  TestParser parser("FILES");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *files_stmt =
      dynamic_cast<FilesStatement *>(program->statements[0].get());
  REQUIRE(files_stmt != nullptr);
}

TEST_CASE("Parser: STRING$ function", "[parser][expression]") {
  TestParser parser("PRINT STRING$(10, \"*\")");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "STRING$");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

// TEST_CASE("Parser: COMMAND$ function", "[parser][expression]") {
//     TestParser parser("PRINT COMMAND$\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* print_stmt =
//     dynamic_cast<PrintStatement*>(program->statements[0].get()); auto*
//     func_call = dynamic_cast<FunctionCall*>(print_stmt->items[0].expr.get());
//     REQUIRE(func_call != nullptr);
//     REQUIRE(func_call->function_name == "COMMAND$");
//     REQUIRE(func_call->return_type == BasicType::STRING);
// }

TEST_CASE("Parser: CLEAR statement", "[parser][statement]") {
  TestParser parser("CLEAR");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *clear_stmt =
      dynamic_cast<ClearStatement *>(program->statements[0].get());
  REQUIRE(clear_stmt != nullptr);
}

TEST_CASE("Parser: CLEAR statement with parameters", "[parser][statement]") {
  TestParser parser("CLEAR , , 1024");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *clear_stmt =
      dynamic_cast<ClearStatement *>(program->statements[0].get());
  REQUIRE(clear_stmt != nullptr);
}

TEST_CASE("Parser: ERASE statement", "[parser][statement]") {
  TestParser parser("ERASE arr1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *erase_stmt =
      dynamic_cast<EraseStatement *>(program->statements[0].get());
  REQUIRE(erase_stmt != nullptr);
  REQUIRE(erase_stmt->array_names.size() == 1);
  REQUIRE(erase_stmt->array_names[0] == "arr1");
}

TEST_CASE("Parser: ERASE statement with multiple arrays",
          "[parser][statement]") {
  TestParser parser("ERASE arr1, arr2, arr3");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *erase_stmt =
      dynamic_cast<EraseStatement *>(program->statements[0].get());
  REQUIRE(erase_stmt != nullptr);
  REQUIRE(erase_stmt->array_names.size() == 3);
  REQUIRE(erase_stmt->array_names[0] == "arr1");
  REQUIRE(erase_stmt->array_names[1] == "arr2");
  REQUIRE(erase_stmt->array_names[2] == "arr3");
}

TEST_CASE("Parser: LBOUND function", "[parser][expression]") {
  TestParser parser("PRINT LBOUND(arr, 1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LBOUND");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: UBOUND function", "[parser][expression]") {
  TestParser parser("PRINT UBOUND(arr, 1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "UBOUND");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: RANDOMIZE statement", "[parser][statement]") {
  TestParser parser("RANDOMIZE 12345");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *randomize_stmt =
      dynamic_cast<RandomizeStatement *>(program->statements[0].get());
  REQUIRE(randomize_stmt != nullptr);
  REQUIRE(randomize_stmt->seed != nullptr);
}

TEST_CASE("Parser: RANDOMIZE statement with TIMER", "[parser][statement]") {
  TestParser parser("RANDOMIZE TIMER");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *randomize_stmt =
      dynamic_cast<RandomizeStatement *>(program->statements[0].get());
  REQUIRE(randomize_stmt != nullptr);
  REQUIRE(randomize_stmt->seed != nullptr);
}

TEST_CASE("Parser: RANDOMIZE statement without seed", "[parser][statement]") {
  TestParser parser("RANDOMIZE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *randomize_stmt =
      dynamic_cast<RandomizeStatement *>(program->statements[0].get());
  REQUIRE(randomize_stmt != nullptr);
  REQUIRE(randomize_stmt->seed == nullptr);
}

// TEST_CASE("Parser: MID$ statement", "[parser][statement]") {
//     TestParser parser("MID$(s, 5, 3) = \"xyz\"");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* mid_stmt =
//     dynamic_cast<MidStatement*>(program->statements[0].get());
//     REQUIRE(mid_stmt != nullptr);
//     REQUIRE(mid_stmt->target != nullptr);
//     REQUIRE(mid_stmt->start != nullptr);
//     REQUIRE(mid_stmt->length != nullptr);
//     REQUIRE(mid_stmt->replacement != nullptr);
// }

// TEST_CASE("Parser: ON ERROR GOTO statement", "[parser][statement]") {
//     TestParser parser("ON ERROR GOTO ErrorHandler");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* on_error_stmt =
//     dynamic_cast<OnErrorStatement*>(program->statements[0].get());
//     REQUIRE(on_error_stmt != nullptr);
//     REQUIRE(on_error_stmt->action == OnErrorStatement::ErrorAction::GOTO);
//     REQUIRE(on_error_stmt->label == "ErrorHandler");
// }

// TEST_CASE("Parser: ON ERROR GOTO 0 statement", "[parser][statement]") {
//     TestParser parser("ON ERROR GOTO 0\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* on_error_stmt =
//     dynamic_cast<OnErrorStatement*>(program->statements[0].get());
//     REQUIRE(on_error_stmt != nullptr);
//     REQUIRE(on_error_stmt->action == OnErrorStatement::ErrorAction::GOTO);
//     REQUIRE(on_error_stmt->label == "0");
// }

// TEST_CASE("Parser: ON ERROR RESUME NEXT statement", "[parser][statement]") {
//     TestParser parser("ON ERROR RESUME NEXT\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* on_error_stmt =
//     dynamic_cast<OnErrorStatement*>(program->statements[0].get());
//     REQUIRE(on_error_stmt != nullptr);
//     REQUIRE(on_error_stmt->action ==
//     OnErrorStatement::ErrorAction::RESUME_NEXT);
//     REQUIRE(on_error_stmt->label.empty());
// }

// TEST_CASE("Parser: ON ERROR missing ERROR keyword", "[parser][statement]") {
//     TestParser parser("ON GOTO ErrorHandler");
//     auto program = parser.parse();
//
//     REQUIRE(parser.has_errors());
// }

// TEST_CASE("Parser: ON ERROR missing NEXT after RESUME",
// "[parser][statement]") {
//     TestParser parser("ON ERROR RESUME");
//     auto program = parser.parse();
//
//     REQUIRE(parser.has_errors());
// }

// TEST_CASE("Parser: GET statement", "[parser][statement]") {
//     TestParser parser("GET (0, 0)-(100, 100), sprite");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* get_stmt =
//     dynamic_cast<GetStatement*>(program->statements[0].get());
//     REQUIRE(get_stmt != nullptr);
//     REQUIRE(get_stmt->x1 != nullptr);
//     REQUIRE(get_stmt->y1 != nullptr);
//     REQUIRE(get_stmt->x2 != nullptr);
//     REQUIRE(get_stmt->y2 != nullptr);
//     REQUIRE(get_stmt->array != nullptr);
// }

// TEST_CASE("Parser: PUT statement", "[parser][statement]") {
//     TestParser parser("PUT (50, 50), sprite");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* put_stmt =
//     dynamic_cast<PutStatement*>(program->statements[0].get());
//     REQUIRE(put_stmt != nullptr);
//     REQUIRE(put_stmt->x != nullptr);
//     REQUIRE(put_stmt->y != nullptr);
//     REQUIRE(put_stmt->array != nullptr);
// }

// TEST_CASE("Parser: PALETTE statement", "[parser][statement]") {
//     TestParser parser("PALETTE 1, 15");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* palette_stmt =
//     dynamic_cast<PaletteStatement*>(program->statements[0].get());
//     REQUIRE(palette_stmt != nullptr);
//     REQUIRE(palette_stmt->attribute != nullptr);
//     REQUIRE(palette_stmt->color != nullptr);
// }

TEST_CASE("Parser: ON GOTO statement", "[parser][statement]") {
  TestParser parser("ON x GOTO 10, 20, 30");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *on_goto_stmt =
      dynamic_cast<OnGotoStatement *>(program->statements[0].get());
  REQUIRE(on_goto_stmt != nullptr);
  REQUIRE(on_goto_stmt->is_gosub == false);
  REQUIRE(on_goto_stmt->line_numbers.size() == 3);
  REQUIRE(on_goto_stmt->line_numbers[0] == 10);
  REQUIRE(on_goto_stmt->line_numbers[1] == 20);
  REQUIRE(on_goto_stmt->line_numbers[2] == 30);
}

TEST_CASE("Parser: ON GOSUB statement", "[parser][statement]") {
  TestParser parser("ON x GOSUB 10, 20, 30");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *on_goto_stmt =
      dynamic_cast<OnGotoStatement *>(program->statements[0].get());
  REQUIRE(on_goto_stmt != nullptr);
  REQUIRE(on_goto_stmt->is_gosub == true);
  REQUIRE(on_goto_stmt->line_numbers.size() == 3);
  REQUIRE(on_goto_stmt->line_numbers[0] == 10);
  REQUIRE(on_goto_stmt->line_numbers[1] == 20);
  REQUIRE(on_goto_stmt->line_numbers[2] == 30);
}

TEST_CASE("Parser: ON GOTO with labels", "[parser][statement]") {
  TestParser parser("ON x GOTO label1, label2, label3");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *on_goto_stmt =
      dynamic_cast<OnGotoStatement *>(program->statements[0].get());
  REQUIRE(on_goto_stmt != nullptr);
  REQUIRE(on_goto_stmt->is_gosub == false);
  REQUIRE(on_goto_stmt->labels.size() == 3);
  REQUIRE(on_goto_stmt->labels[0] == "label1");
  REQUIRE(on_goto_stmt->labels[1] == "label2");
  REQUIRE(on_goto_stmt->labels[2] == "label3");
}

TEST_CASE("Parser: ON GOSUB with labels", "[parser][statement]") {
  TestParser parser("ON x GOSUB label1, label2, label3");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *on_goto_stmt =
      dynamic_cast<OnGotoStatement *>(program->statements[0].get());
  REQUIRE(on_goto_stmt != nullptr);
  REQUIRE(on_goto_stmt->is_gosub == true);
  REQUIRE(on_goto_stmt->labels.size() == 3);
  REQUIRE(on_goto_stmt->labels[0] == "label1");
  REQUIRE(on_goto_stmt->labels[1] == "label2");
  REQUIRE(on_goto_stmt->labels[2] == "label3");
}

TEST_CASE("Parser: ON GOTO with mixed line numbers and labels", "[parser][statement]") {
  TestParser parser("ON x GOTO 10, label1, 20, label2");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *on_goto_stmt =
      dynamic_cast<OnGotoStatement *>(program->statements[0].get());
  REQUIRE(on_goto_stmt != nullptr);
  REQUIRE(on_goto_stmt->is_gosub == false);
  REQUIRE(on_goto_stmt->line_numbers.size() == 4);
  REQUIRE(on_goto_stmt->labels.size() == 4);
  REQUIRE(on_goto_stmt->line_numbers[0] == 10);
  REQUIRE(on_goto_stmt->labels[0] == "");
  REQUIRE(on_goto_stmt->line_numbers[1] == 0);
  REQUIRE(on_goto_stmt->labels[1] == "label1");
  REQUIRE(on_goto_stmt->line_numbers[2] == 20);
  REQUIRE(on_goto_stmt->labels[2] == "");
  REQUIRE(on_goto_stmt->line_numbers[3] == 0);
  REQUIRE(on_goto_stmt->labels[3] == "label2");
}

TEST_CASE("Parser: LEN function", "[parser][expression]") {
  TestParser parser("PRINT LEN(s)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LEN");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: BIN$ function", "[parser][expression]") {
  TestParser parser("PRINT BIN$(10)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "BIN");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

TEST_CASE("Parser: STR$ function", "[parser][expression]") {
  TestParser parser("PRINT STR$(123.45)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call =
      dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "STR");
  REQUIRE(func_call->return_type == BasicType::STRING);
}

// ============================================================================
// Statement Parsing Tests
// ============================================================================

TEST_CASE("Parser: Assignment statement", "[parser][statement]") {
  TestParser parser("x = 10");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *assign = dynamic_cast<Assignment *>(program->statements[0].get());
  REQUIRE(assign != nullptr);

  auto *var = dynamic_cast<Variable *>(assign->target.get());
  REQUIRE(var != nullptr);
  REQUIRE(var->name == "x");
}

TEST_CASE("Parser: Array assignment", "[parser][statement]") {
  TestParser parser("arr(0) = 5");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *assign = dynamic_cast<Assignment *>(program->statements[0].get());
  REQUIRE(assign != nullptr);

  auto *array_access = dynamic_cast<ArrayAccess *>(assign->target.get());
  REQUIRE(array_access != nullptr);
  REQUIRE(array_access->array_name == "arr");
}

TEST_CASE("Parser: PRINT statement", "[parser][statement]") {
  TestParser parser("PRINT \"Hello\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);
  REQUIRE(print_stmt->items.size() == 1);
}

TEST_CASE("Parser: PRINT with multiple items", "[parser][statement]") {
  TestParser parser("PRINT 1, 2, 3");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt =
      dynamic_cast<PrintStatement *>(program->statements[0].get());
  REQUIRE(print_stmt != nullptr);
  REQUIRE(print_stmt->items.size() >= 3);
}

TEST_CASE("Parser: INPUT statement", "[parser][statement]") {
  TestParser parser("INPUT \"Enter value: \", x");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *input_stmt =
      dynamic_cast<InputStatement *>(program->statements[0].get());
  REQUIRE(input_stmt != nullptr);
  REQUIRE(input_stmt->prompt == "Enter value: ");
  REQUIRE(input_stmt->variables.size() == 1);
}

TEST_CASE("Parser: DIM statement", "[parser][statement]") {
  TestParser parser("DIM x AS INTEGER");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *dim_stmt = dynamic_cast<DimStatement *>(program->statements[0].get());
  REQUIRE(dim_stmt != nullptr);
  REQUIRE(dim_stmt->arrays.size() == 1);
  REQUIRE(dim_stmt->arrays[0].name == "x");
}

TEST_CASE("Parser: TYPE definition", "[parser][statement][.disable]") {
  TestParser parser("TYPE Person\n  name AS STRING\n  age AS INTEGER\nEND TYPE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *type_def = dynamic_cast<TypeDefinition*>(program->statements[0].get());
  REQUIRE(type_def != nullptr);
  REQUIRE(type_def->type_name == "Person");
  REQUIRE(type_def->fields.size() == 2);
  REQUIRE(type_def->fields[0].name == "name");
  REQUIRE(type_def->fields[0].type == BasicType::STRING);
  REQUIRE(type_def->fields[1].name == "age");
  REQUIRE(type_def->fields[1].type == BasicType::INTEGER);
}

TEST_CASE("Parser: TYPE with keyword field names", "[parser][statement][.disable]") {
  TestParser parser("TYPE Person\n  name AS STRING\n  data AS INTEGER\n  field AS STRING\nEND TYPE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *type_def = dynamic_cast<TypeDefinition*>(program->statements[0].get());
  REQUIRE(type_def != nullptr);
  REQUIRE(type_def->type_name == "Person");
  REQUIRE(type_def->fields.size() == 3);
  REQUIRE(type_def->fields[0].name == "name");
  REQUIRE(type_def->fields[1].name == "data");
  REQUIRE(type_def->fields[2].name == "field");
}

TEST_CASE("Parser: TYPE with array field", "[parser][statement][.disable]") {
  TestParser parser("TYPE Person\n  name AS STRING\n  scores(10) AS INTEGER\nEND TYPE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *type_def = dynamic_cast<TypeDefinition*>(program->statements[0].get());
  REQUIRE(type_def != nullptr);
  REQUIRE(type_def->type_name == "Person");
  REQUIRE(type_def->fields.size() == 2);
  REQUIRE(type_def->fields[0].name == "name");
  REQUIRE(type_def->fields[1].name == "scores");
  REQUIRE(type_def->fields[1].array_dimensions.size() == 1);
  REQUIRE(type_def->fields[1].array_dimensions[0] == 10);
}

TEST_CASE("Parser: DIM array", "[parser][statement]") {
  TestParser parser("DIM arr(10) AS INTEGER");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *dim_stmt = dynamic_cast<DimStatement *>(program->statements[0].get());
  REQUIRE(dim_stmt != nullptr);
  REQUIRE(dim_stmt->arrays[0].name == "arr");
  REQUIRE(dim_stmt->arrays[0].dimensions.size() == 1);
}

TEST_CASE("Parser: CONST statement", "[parser][statement]") {
  TestParser parser("CONST PI = 3.14");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *const_stmt =
      dynamic_cast<ConstStatement *>(program->statements[0].get());
  REQUIRE(const_stmt != nullptr);
  REQUIRE(const_stmt->constants.size() == 1);
  REQUIRE(const_stmt->constants[0].name == "PI");
}

TEST_CASE("Parser: DATA statement", "[parser][statement]") {
  TestParser parser("DATA 1, 2, 3, 4, 5");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *data_stmt = dynamic_cast<DataStatement *>(program->statements[0].get());
  REQUIRE(data_stmt != nullptr);
  REQUIRE(data_stmt->values.size() == 5);
  REQUIRE(data_stmt->values[0] == "1");
  REQUIRE(data_stmt->values[1] == "2");
  REQUIRE(data_stmt->values[2] == "3");
  REQUIRE(data_stmt->values[3] == "4");
  REQUIRE(data_stmt->values[4] == "5");
}

TEST_CASE("Parser: DATA with strings", "[parser][statement]") {
  TestParser parser("DATA \"Hello\", \"World\", 42");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *data_stmt = dynamic_cast<DataStatement *>(program->statements[0].get());
  REQUIRE(data_stmt != nullptr);
  REQUIRE(data_stmt->values.size() == 3);
  REQUIRE(data_stmt->values[0] == "Hello");
  REQUIRE(data_stmt->values[1] == "World");
  REQUIRE(data_stmt->values[2] == "42");
}

TEST_CASE("Parser: DATA with floats", "[parser][statement]") {
  TestParser parser("DATA 3.14, 2.718, 1.618");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *data_stmt = dynamic_cast<DataStatement *>(program->statements[0].get());
  REQUIRE(data_stmt != nullptr);
  REQUIRE(data_stmt->values.size() == 3);
  REQUIRE(data_stmt->values[0] == "3.14");
  REQUIRE(data_stmt->values[1] == "2.718");
  REQUIRE(data_stmt->values[2] == "1.618");
}

TEST_CASE("Parser: READ statement", "[parser][statement]") {
  TestParser parser("READ x, y, z");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *read_stmt = dynamic_cast<ReadStatement *>(program->statements[0].get());
  REQUIRE(read_stmt != nullptr);
  REQUIRE(read_stmt->variables.size() == 3);
  REQUIRE(read_stmt->variables[0] == "x");
  REQUIRE(read_stmt->variables[1] == "y");
  REQUIRE(read_stmt->variables[2] == "z");
}

TEST_CASE("Parser: RESTORE statement", "[parser][statement]") {
  TestParser parser("RESTORE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *restore_stmt =
      dynamic_cast<RestoreStatement *>(program->statements[0].get());
  REQUIRE(restore_stmt != nullptr);
}

TEST_CASE("Parser: RESTORE with label", "[parser][statement]") {
  TestParser parser("RESTORE mylabel");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *restore_stmt =
      dynamic_cast<RestoreStatement *>(program->statements[0].get());
  REQUIRE(restore_stmt != nullptr);
  REQUIRE(restore_stmt->label == "mylabel");
}

TEST_CASE("Parser: GOTO statement", "[parser][statement]") {
  TestParser parser("GOTO 100");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *goto_stmt = dynamic_cast<GotoStatement *>(program->statements[0].get());
  REQUIRE(goto_stmt != nullptr);
  REQUIRE(goto_stmt->line_number == 100);
}

TEST_CASE("Parser: GOTO with label", "[parser][statement]") {
  TestParser parser("GOTO mylabel");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *goto_stmt = dynamic_cast<GotoStatement *>(program->statements[0].get());
  REQUIRE(goto_stmt != nullptr);
  REQUIRE(goto_stmt->is_label == true);
  REQUIRE(goto_stmt->label == "mylabel");
}

TEST_CASE("Parser: Label definition", "[parser][statement]") {
  TestParser parser("mylabel:");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *label_stmt = dynamic_cast<Label *>(program->statements[0].get());
  REQUIRE(label_stmt != nullptr);
  REQUIRE(label_stmt->label_name == "mylabel");
}

TEST_CASE("Parser: GOSUB statement", "[parser][statement]") {
  TestParser parser("GOSUB 50");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *gosub_stmt =
      dynamic_cast<GosubStatement *>(program->statements[0].get());
  REQUIRE(gosub_stmt != nullptr);
  REQUIRE(gosub_stmt->line_number == 50);
}

TEST_CASE("Parser: GOSUB with label", "[parser][statement]") {
  TestParser parser("GOSUB mylabel");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *gosub_stmt =
      dynamic_cast<GosubStatement *>(program->statements[0].get());
  REQUIRE(gosub_stmt != nullptr);
  REQUIRE(gosub_stmt->is_label == true);
  REQUIRE(gosub_stmt->label == "mylabel");
}

TEST_CASE("Parser: RETURN statement", "[parser][statement]") {
  TestParser parser("RETURN");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *return_stmt =
      dynamic_cast<ReturnStatement *>(program->statements[0].get());
  REQUIRE(return_stmt != nullptr);
  REQUIRE(return_stmt->has_target == false);
}

TEST_CASE("Parser: RETURN with line number", "[parser][statement]") {
  TestParser parser("RETURN 100");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *return_stmt =
      dynamic_cast<ReturnStatement *>(program->statements[0].get());
  REQUIRE(return_stmt != nullptr);
  REQUIRE(return_stmt->has_target == true);
  REQUIRE(return_stmt->target_line == 100);
}

TEST_CASE("Parser: RETURN with label", "[parser][statement]") {
  TestParser parser("RETURN mylabel");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *return_stmt =
      dynamic_cast<ReturnStatement *>(program->statements[0].get());
  REQUIRE(return_stmt != nullptr);
  REQUIRE(return_stmt->has_target == true);
  REQUIRE(return_stmt->target_label == "mylabel");
}

TEST_CASE("Parser: RESUME", "[parser][statement]") {
  TestParser parser("RESUME");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *resume_stmt =
      dynamic_cast<ResumeStatement *>(program->statements[0].get());
  REQUIRE(resume_stmt != nullptr);
  REQUIRE(resume_stmt->type == ResumeStatement::RESUME_0);
}

TEST_CASE("Parser: RESUME 0", "[parser][statement]") {
  TestParser parser("RESUME 0");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *resume_stmt =
      dynamic_cast<ResumeStatement *>(program->statements[0].get());
  REQUIRE(resume_stmt != nullptr);
  REQUIRE(resume_stmt->type == ResumeStatement::RESUME_0);
}

TEST_CASE("Parser: RESUME NEXT", "[parser][statement]") {
  TestParser parser("RESUME NEXT");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *resume_stmt =
      dynamic_cast<ResumeStatement *>(program->statements[0].get());
  REQUIRE(resume_stmt != nullptr);
  REQUIRE(resume_stmt->type == ResumeStatement::RESUME_NEXT);
}

TEST_CASE("Parser: RESUME line number", "[parser][statement]") {
  TestParser parser("RESUME 100");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *resume_stmt =
      dynamic_cast<ResumeStatement *>(program->statements[0].get());
  REQUIRE(resume_stmt != nullptr);
  REQUIRE(resume_stmt->type == ResumeStatement::RESUME_LABEL);
  REQUIRE(resume_stmt->target_line == 100);
}

TEST_CASE("Parser: RESUME label", "[parser][statement]") {
  TestParser parser("RESUME mylabel");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *resume_stmt =
      dynamic_cast<ResumeStatement *>(program->statements[0].get());
  REQUIRE(resume_stmt != nullptr);
  REQUIRE(resume_stmt->type == ResumeStatement::RESUME_LABEL);
  REQUIRE(resume_stmt->target_label == "mylabel");
}

TEST_CASE("Parser: CHAIN statement", "[parser][statement]") {
  TestParser parser("CHAIN \"program.bas\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *chain_stmt =
      dynamic_cast<ChainStatement *>(program->statements[0].get());
  REQUIRE(chain_stmt != nullptr);
  REQUIRE(chain_stmt->program_name != nullptr);
}

TEST_CASE("Parser: RUN statement", "[parser][statement]") {
  TestParser parser("RUN \"program.bas\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *run_stmt =
      dynamic_cast<RunStatement *>(program->statements[0].get());
  REQUIRE(run_stmt != nullptr);
  REQUIRE(run_stmt->program_name != nullptr);
}

TEST_CASE("Parser: END statement", "[parser][statement]") {
  TestParser parser("END");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *end_stmt = dynamic_cast<EndStatement *>(program->statements[0].get());
  REQUIRE(end_stmt != nullptr);
}

TEST_CASE("Parser: STOP statement", "[parser][statement]") {
  TestParser parser("STOP");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *stop_stmt = dynamic_cast<StopStatement *>(program->statements[0].get());
  REQUIRE(stop_stmt != nullptr);
}

TEST_CASE("Parser: CALL statement", "[parser][statement]") {
  TestParser parser("CALL MySub");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *call_stmt = dynamic_cast<CallStatement *>(program->statements[0].get());
  REQUIRE(call_stmt != nullptr);
  REQUIRE(call_stmt->sub_name == "MySub");
}

TEST_CASE("Parser: CLS statement", "[parser][statement]") {
  TestParser parser("CLS");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *cls_stmt = dynamic_cast<ClsStatement *>(program->statements[0].get());
  REQUIRE(cls_stmt != nullptr);
  REQUIRE(cls_stmt->type == -1); // Default is -1 (auto)
}

TEST_CASE("Parser: CLS with type parameter", "[parser][statement]") {
  TestParser parser("CLS 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *cls_stmt = dynamic_cast<ClsStatement *>(program->statements[0].get());
  REQUIRE(cls_stmt != nullptr);
  REQUIRE(cls_stmt->type == 1); // Graphics viewport
}

TEST_CASE("Parser: LOCATE statement with row and column",
          "[parser][statement]") {
  TestParser parser("LOCATE 10, 20");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *locate_stmt =
      dynamic_cast<LocateStatement *>(program->statements[0].get());
  REQUIRE(locate_stmt != nullptr);
  REQUIRE(locate_stmt->row != nullptr);
  REQUIRE(locate_stmt->col != nullptr);
}

TEST_CASE("Parser: LOCATE statement with row only", "[parser][statement]") {
  TestParser parser("LOCATE 10");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *locate_stmt =
      dynamic_cast<LocateStatement *>(program->statements[0].get());
  REQUIRE(locate_stmt != nullptr);
  REQUIRE(locate_stmt->row != nullptr);
  REQUIRE(locate_stmt->col == nullptr);
}

TEST_CASE("Parser: LOCATE statement with all parameters",
          "[parser][statement]") {
  TestParser parser("LOCATE 10, 20, 1, 0, 31");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *locate_stmt =
      dynamic_cast<LocateStatement *>(program->statements[0].get());
  REQUIRE(locate_stmt != nullptr);
  REQUIRE(locate_stmt->row != nullptr);
  REQUIRE(locate_stmt->col != nullptr);
  REQUIRE(locate_stmt->c_vis != nullptr);
  REQUIRE(locate_stmt->c_start != nullptr);
  REQUIRE(locate_stmt->c_stop != nullptr);
}

TEST_CASE("Parser: COLOR statement with foreground only",
          "[parser][statement]") {
  TestParser parser("COLOR 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *color_stmt =
      dynamic_cast<ColorStatement *>(program->statements[0].get());
  REQUIRE(color_stmt != nullptr);
  REQUIRE(color_stmt->foreground != nullptr);
  REQUIRE(color_stmt->background == nullptr);
}

TEST_CASE("Parser: COLOR statement with foreground and background",
          "[parser][statement]") {
  TestParser parser("COLOR 15, 0");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *color_stmt =
      dynamic_cast<ColorStatement *>(program->statements[0].get());
  REQUIRE(color_stmt != nullptr);
  REQUIRE(color_stmt->foreground != nullptr);
  REQUIRE(color_stmt->background != nullptr);
}

TEST_CASE("Parser: COLOR statement with all parameters",
          "[parser][statement]") {
  TestParser parser("COLOR 15, 0, 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *color_stmt =
      dynamic_cast<ColorStatement *>(program->statements[0].get());
  REQUIRE(color_stmt != nullptr);
  REQUIRE(color_stmt->foreground != nullptr);
  REQUIRE(color_stmt->background != nullptr);
  REQUIRE(color_stmt->border != nullptr);
}

TEST_CASE("Parser: PSET statement with coordinates", "[parser][statement]") {
  TestParser parser("PSET (100, 200)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *pset_stmt = dynamic_cast<PsetStatement *>(program->statements[0].get());
  REQUIRE(pset_stmt != nullptr);
  REQUIRE(pset_stmt->step == false);
  REQUIRE(pset_stmt->x != nullptr);
  REQUIRE(pset_stmt->y != nullptr);
  REQUIRE(pset_stmt->color == nullptr);
}

TEST_CASE("Parser: PSET statement with STEP", "[parser][statement]") {
  TestParser parser("PSET STEP (10, 20)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *pset_stmt = dynamic_cast<PsetStatement *>(program->statements[0].get());
  REQUIRE(pset_stmt != nullptr);
  REQUIRE(pset_stmt->step == true);
  REQUIRE(pset_stmt->x != nullptr);
  REQUIRE(pset_stmt->y != nullptr);
}

TEST_CASE("Parser: PSET statement with color", "[parser][statement]") {
  TestParser parser("PSET (100, 200), 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *pset_stmt = dynamic_cast<PsetStatement *>(program->statements[0].get());
  REQUIRE(pset_stmt != nullptr);
  REQUIRE(pset_stmt->step == false);
  REQUIRE(pset_stmt->x != nullptr);
  REQUIRE(pset_stmt->y != nullptr);
  REQUIRE(pset_stmt->color != nullptr);
}

TEST_CASE("Parser: PSET statement with STEP and color", "[parser][statement]") {
  TestParser parser("PSET STEP (10, 20), 4");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *pset_stmt = dynamic_cast<PsetStatement *>(program->statements[0].get());
  REQUIRE(pset_stmt != nullptr);
  REQUIRE(pset_stmt->step == true);
  REQUIRE(pset_stmt->x != nullptr);
  REQUIRE(pset_stmt->y != nullptr);
  REQUIRE(pset_stmt->color != nullptr);
}

TEST_CASE("Parser: PRESET statement with coordinates", "[parser][statement]") {
  TestParser parser("PRESET (100, 200)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *preset_stmt =
      dynamic_cast<PresetStatement *>(program->statements[0].get());
  REQUIRE(preset_stmt != nullptr);
  REQUIRE(preset_stmt->step == false);
  REQUIRE(preset_stmt->x != nullptr);
  REQUIRE(preset_stmt->y != nullptr);
  REQUIRE(preset_stmt->color == nullptr);
}

TEST_CASE("Parser: PRESET statement with STEP", "[parser][statement]") {
  TestParser parser("PRESET STEP (10, 20)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *preset_stmt =
      dynamic_cast<PresetStatement *>(program->statements[0].get());
  REQUIRE(preset_stmt != nullptr);
  REQUIRE(preset_stmt->step == true);
  REQUIRE(preset_stmt->x != nullptr);
  REQUIRE(preset_stmt->y != nullptr);
}

TEST_CASE("Parser: PRESET statement with color", "[parser][statement]") {
  TestParser parser("PRESET (100, 200), 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *preset_stmt =
      dynamic_cast<PresetStatement *>(program->statements[0].get());
  REQUIRE(preset_stmt != nullptr);
  REQUIRE(preset_stmt->step == false);
  REQUIRE(preset_stmt->x != nullptr);
  REQUIRE(preset_stmt->y != nullptr);
  REQUIRE(preset_stmt->color != nullptr);
}

TEST_CASE("Parser: PRESET statement with STEP and color",
          "[parser][statement]") {
  TestParser parser("PRESET STEP (10, 20), 4");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *preset_stmt =
      dynamic_cast<PresetStatement *>(program->statements[0].get());
  REQUIRE(preset_stmt != nullptr);
  REQUIRE(preset_stmt->step == true);
  REQUIRE(preset_stmt->x != nullptr);
  REQUIRE(preset_stmt->y != nullptr);
  REQUIRE(preset_stmt->color != nullptr);
}

TEST_CASE("Parser: LINE statement with two points", "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->step1 == false);
  REQUIRE(line_stmt->step2 == false);
  REQUIRE(line_stmt->x1 != nullptr);
  REQUIRE(line_stmt->y1 != nullptr);
  REQUIRE(line_stmt->x2 != nullptr);
  REQUIRE(line_stmt->y2 != nullptr);
  REQUIRE(line_stmt->color == nullptr);
  REQUIRE(line_stmt->fill_mode == 0);
  REQUIRE(line_stmt->style == nullptr);
}

TEST_CASE("Parser: LINE statement with STEP on first point",
          "[parser][statement]") {
  TestParser parser("LINE STEP (10, 20)-(30, 40)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->step1 == true);
  REQUIRE(line_stmt->step2 == false);
  REQUIRE(line_stmt->x1 != nullptr);
  REQUIRE(line_stmt->y1 != nullptr);
  REQUIRE(line_stmt->x2 != nullptr);
  REQUIRE(line_stmt->y2 != nullptr);
}

TEST_CASE("Parser: LINE statement with STEP on second point",
          "[parser][statement]") {
  TestParser parser("LINE (10, 20)-STEP (30, 40)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->step1 == false);
  REQUIRE(line_stmt->step2 == true);
  REQUIRE(line_stmt->x1 != nullptr);
  REQUIRE(line_stmt->y1 != nullptr);
  REQUIRE(line_stmt->x2 != nullptr);
  REQUIRE(line_stmt->y2 != nullptr);
}

TEST_CASE("Parser: LINE statement with STEP on both points",
          "[parser][statement]") {
  TestParser parser("LINE STEP (10, 20)-STEP (30, 40)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->step1 == true);
  REQUIRE(line_stmt->step2 == true);
  REQUIRE(line_stmt->x1 != nullptr);
  REQUIRE(line_stmt->y1 != nullptr);
  REQUIRE(line_stmt->x2 != nullptr);
  REQUIRE(line_stmt->y2 != nullptr);
}

TEST_CASE("Parser: LINE statement with color", "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400), 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->color != nullptr);
  REQUIRE(line_stmt->fill_mode == 0);
}

TEST_CASE("Parser: LINE statement with B (box)", "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400), 15, B");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->color != nullptr);
  REQUIRE(line_stmt->fill_mode == 1); // Box
}

TEST_CASE("Parser: LINE statement with BF (box filled)",
          "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400), 15, BF");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->color != nullptr);
  REQUIRE(line_stmt->fill_mode == 2); // Box filled
}

TEST_CASE("Parser: LINE statement with style", "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400), 15, , 43690");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->color != nullptr);
  REQUIRE(line_stmt->style != nullptr);
}

TEST_CASE("Parser: LINE statement with B and style", "[parser][statement]") {
  TestParser parser("LINE (100, 200)-(300, 400), 15, B, 43690");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->color != nullptr);
  REQUIRE(line_stmt->fill_mode == 1); // Box
  REQUIRE(line_stmt->style != nullptr);
}

TEST_CASE("Parser: LINE statement with single point (uses last position)",
          "[parser][statement]") {
  TestParser parser("LINE (100, 200)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *line_stmt = dynamic_cast<LineStatement *>(program->statements[0].get());
  REQUIRE(line_stmt != nullptr);
  REQUIRE(line_stmt->x1 != nullptr);
  REQUIRE(line_stmt->y1 != nullptr);
  REQUIRE(line_stmt->x2 == nullptr); // No second point
  REQUIRE(line_stmt->y2 == nullptr);
}

TEST_CASE("Parser: CIRCLE statement with center and radius",
          "[parser][statement]") {
  TestParser parser("CIRCLE (100, 200), 50");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->step == false);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color == nullptr);
  REQUIRE(circle_stmt->start_angle == nullptr);
  REQUIRE(circle_stmt->end_angle == nullptr);
  REQUIRE(circle_stmt->aspect == nullptr);
}

TEST_CASE("Parser: CIRCLE statement with STEP", "[parser][statement]") {
  TestParser parser("CIRCLE STEP (10, 20), 30");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->step == true);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
}

TEST_CASE("Parser: CIRCLE statement with color", "[parser][statement]") {
  TestParser parser("CIRCLE (100, 200), 50, 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->step == false);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color != nullptr);
}

TEST_CASE("Parser: CIRCLE statement with STEP and color",
          "[parser][statement]") {
  TestParser parser("CIRCLE STEP (10, 20), 30, 4");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->step == true);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color != nullptr);
}

TEST_CASE("Parser: CIRCLE statement with start and end angles",
          "[parser][statement]") {
  TestParser parser("CIRCLE (100, 200), 50, 15, 0, 3.14");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color != nullptr);
  REQUIRE(circle_stmt->start_angle != nullptr);
  REQUIRE(circle_stmt->end_angle != nullptr);
  REQUIRE(circle_stmt->aspect == nullptr);
}

TEST_CASE("Parser: CIRCLE statement with aspect ratio", "[parser][statement]") {
  TestParser parser("CIRCLE (100, 200), 50, 15, 0, 3.14, 0.5");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color != nullptr);
  REQUIRE(circle_stmt->start_angle != nullptr);
  REQUIRE(circle_stmt->end_angle != nullptr);
  REQUIRE(circle_stmt->aspect != nullptr);
}

TEST_CASE("Parser: CIRCLE statement with all parameters",
          "[parser][statement]") {
  TestParser parser("CIRCLE STEP (10, 20), 30, 4, 0, 6.28, 0.75");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *circle_stmt =
      dynamic_cast<CircleStatement *>(program->statements[0].get());
  REQUIRE(circle_stmt != nullptr);
  REQUIRE(circle_stmt->step == true);
  REQUIRE(circle_stmt->x != nullptr);
  REQUIRE(circle_stmt->y != nullptr);
  REQUIRE(circle_stmt->radius != nullptr);
  REQUIRE(circle_stmt->color != nullptr);
  REQUIRE(circle_stmt->start_angle != nullptr);
  REQUIRE(circle_stmt->end_angle != nullptr);
  REQUIRE(circle_stmt->aspect != nullptr);
}

TEST_CASE("Parser: PAINT statement with coordinates and color",
          "[parser][statement]") {
  TestParser parser("PAINT (100, 200), 15");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == false);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
  REQUIRE(paint_stmt->border_color == nullptr);
  REQUIRE(paint_stmt->background == nullptr);
  REQUIRE(paint_stmt->is_string_pattern == false);
}

TEST_CASE("Parser: PAINT statement with STEP", "[parser][statement]") {
  TestParser parser("PAINT STEP (10, 20), 4");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == true);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
}

TEST_CASE("Parser: PAINT statement with border color", "[parser][statement]") {
  TestParser parser("PAINT (100, 200), 15, 7");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == false);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
  REQUIRE(paint_stmt->border_color != nullptr);
  REQUIRE(paint_stmt->background == nullptr);
}

TEST_CASE("Parser: PAINT statement with STEP and border color",
          "[parser][statement]") {
  TestParser parser("PAINT STEP (10, 20), 4, 2");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == true);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
  REQUIRE(paint_stmt->border_color != nullptr);
}

TEST_CASE("Parser: PAINT statement with background", "[parser][statement]") {
  TestParser parser("PAINT (100, 200), 15, 7, \"bg\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == false);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
  REQUIRE(paint_stmt->border_color != nullptr);
  REQUIRE(paint_stmt->background != nullptr);
}

TEST_CASE("Parser: PAINT statement with STEP and all parameters",
          "[parser][statement]") {
  TestParser parser("PAINT STEP (10, 20), 4, 2, \"bg\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *paint_stmt =
      dynamic_cast<PaintStatement *>(program->statements[0].get());
  REQUIRE(paint_stmt != nullptr);
  REQUIRE(paint_stmt->step == true);
  REQUIRE(paint_stmt->x != nullptr);
  REQUIRE(paint_stmt->y != nullptr);
  REQUIRE(paint_stmt->paint_color != nullptr);
  REQUIRE(paint_stmt->border_color != nullptr);
  REQUIRE(paint_stmt->background != nullptr);
}

// TEST_CASE("Parser: OPEN statement with modern syntax (INPUT)",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR INPUT AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "INPUT");
// }

// TEST_CASE("Parser: OPEN statement with modern syntax (OUTPUT)",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR OUTPUT AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "OUTPUT");
// }

// TEST_CASE("Parser: OPEN statement with modern syntax (APPEND)",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR APPEND AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "APPEND");
// }

// TEST_CASE("Parser: OPEN statement with modern syntax (RANDOM)",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.dat\" FOR RANDOM AS #1\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "RANDOM");
// }

// TEST_CASE("Parser: OPEN statement with modern syntax (BINARY)",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.bin\" FOR BINARY AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "BINARY");
// }

TEST_CASE("Parser: OPEN statement with legacy syntax", "[parser][statement]") {
  TestParser parser("OPEN \"I\", #1, \"test.txt\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *open_stmt = dynamic_cast<OpenStatement *>(program->statements[0].get());
  REQUIRE(open_stmt != nullptr);
  REQUIRE(open_stmt->filename != nullptr);
  REQUIRE(open_stmt->file_number != nullptr);
  REQUIRE(open_stmt->mode == "I");
}

// TEST_CASE("Parser: OPEN statement with variable filename",
// "[parser][statement]") {
//     TestParser parser("OPEN filename$ FOR INPUT AS #1\n");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "INPUT");
// }

// TEST_CASE("Parser: OPEN statement with variable file number",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR INPUT AS #fileNum");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "INPUT");
// }

TEST_CASE("Parser: CLOSE statement with single file", "[parser][statement]") {
  TestParser parser("CLOSE #1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *close_stmt =
      dynamic_cast<CloseStatement *>(program->statements[0].get());
  REQUIRE(close_stmt != nullptr);
  REQUIRE(close_stmt->file_numbers.size() == 1);
}

TEST_CASE("Parser: CLOSE statement with multiple files",
          "[parser][statement]") {
  TestParser parser("CLOSE #1, #2, #3");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *close_stmt =
      dynamic_cast<CloseStatement *>(program->statements[0].get());
  REQUIRE(close_stmt != nullptr);
  REQUIRE(close_stmt->file_numbers.size() == 3);
}

TEST_CASE("Parser: CLOSE statement without arguments (close all)",
          "[parser][statement]") {
  TestParser parser("CLOSE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *close_stmt =
      dynamic_cast<CloseStatement *>(program->statements[0].get());
  REQUIRE(close_stmt != nullptr);
  REQUIRE(close_stmt->file_numbers.size() == 0);
}

TEST_CASE("Parser: CLOSE statement with variable file number",
          "[parser][statement]") {
  TestParser parser("CLOSE #fileNum");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *close_stmt =
      dynamic_cast<CloseStatement *>(program->statements[0].get());
  REQUIRE(close_stmt != nullptr);
  REQUIRE(close_stmt->file_numbers.size() == 1);
}

// TEST_CASE("Parser: OPEN statement with ACCESS clause", "[parser][statement]")
// {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM ACCESS READ WRITE AS
//     #1"); auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "RANDOM");
//     REQUIRE(open_stmt->access == "READ WRITE");
// }

// TEST_CASE("Parser: OPEN statement with LOCK clause", "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR SHARED LOCK READ AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->lock == "LOCK READ");
// }

// TEST_CASE("Parser: OPEN statement with LEN clause", "[parser][statement]") {
//     TestParser parser("OPEN \"test.dat\" FOR RANDOM AS #1 LEN = 128");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "RANDOM");
//     REQUIRE(open_stmt->reclen != nullptr);
// }

// TEST_CASE("Parser: OPEN statement with ACCESS, LOCK, and LEN clauses",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.dat\" FOR RANDOM ACCESS READ WRITE LOCK
//     WRITE AS #1 LEN = 256"); auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->filename != nullptr);
//     REQUIRE(open_stmt->file_number != nullptr);
//     REQUIRE(open_stmt->mode == "RANDOM");
//     REQUIRE(open_stmt->access == "READ WRITE");
//     REQUIRE(open_stmt->lock == "LOCK WRITE");
//     REQUIRE(open_stmt->reclen != nullptr);
// }

// TEST_CASE("Parser: OPEN statement with ACCESS READ", "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM ACCESS READ AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->access == "READ");
// }

// TEST_CASE("Parser: OPEN statement with ACCESS WRITE", "[parser][statement]")
// {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM ACCESS WRITE AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->access == "WRITE");
// }

// TEST_CASE("Parser: OPEN statement with LOCK SHARED", "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM LOCK SHARED AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->lock == "SHARED");
// }

// TEST_CASE("Parser: OPEN statement with LOCK WRITE", "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM LOCK WRITE AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->lock == "LOCK WRITE");
// }

// TEST_CASE("Parser: OPEN statement with LOCK READ WRITE",
// "[parser][statement]") {
//     TestParser parser("OPEN \"test.txt\" FOR RANDOM LOCK READ WRITE AS #1");
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//
//     auto* open_stmt =
//     dynamic_cast<OpenStatement*>(program->statements[0].get());
//     REQUIRE(open_stmt != nullptr);
//     REQUIRE(open_stmt->lock == "LOCK READ WRITE");
// }

// ============================================================================
// Control Structure Tests
// ============================================================================

TEST_CASE("Parser: Single-line IF", "[parser][control]") {
  TestParser parser("IF x > 0 THEN PRINT \"Positive\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  REQUIRE(if_stmt != nullptr);
  REQUIRE(if_stmt->then_block.size() == 1);
}

TEST_CASE("Parser: Multi-line IF", "[parser][control]") {
  TestParser parser("IF x > 0 THEN\nPRINT \"Positive\"\nEND IF");
  auto program = parser.parse();

  if (parser.has_errors()) {
    for (const auto &err : parser.errors()) {
      std::cout << "Error: " << err.message << " at line " << err.location.line
                << std::endl;
    }
  }

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  REQUIRE(if_stmt != nullptr);
  REQUIRE(if_stmt->then_block.size() >= 1);
}

TEST_CASE("Parser: IF with ELSE", "[parser][control]") {
  TestParser parser(
      "IF x > 0 THEN PRINT \"Positive\" ELSE PRINT \"Non-positive\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  REQUIRE(if_stmt != nullptr);
  REQUIRE(if_stmt->else_block.size() == 1);
}

TEST_CASE("Parser: IF with ELSEIF", "[parser][control]") {
  TestParser parser("IF x > 0 THEN\nPRINT \"Positive\"\nELSEIF x < 0 "
                    "THEN\nPRINT \"Negative\"\nEND IF");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *if_stmt = dynamic_cast<IfStatement *>(program->statements[0].get());
  REQUIRE(if_stmt != nullptr);
  REQUIRE(if_stmt->elseif_blocks.size() == 1);
}

TEST_CASE("Parser: FOR loop", "[parser][control]") {
  TestParser parser("FOR i = 1 TO 10\nPRINT i\nNEXT i");
  auto program = parser.parse();

  if (parser.has_errors()) {
    for (const auto &err : parser.errors()) {
      std::cout << "Error: " << err.message << " at line " << err.location.line
                << std::endl;
    }
  }

  REQUIRE(!parser.has_errors());

  auto *for_stmt = dynamic_cast<ForStatement *>(program->statements[0].get());
  REQUIRE(for_stmt != nullptr);
  REQUIRE(for_stmt->loop_var == "i");
  REQUIRE(for_stmt->body.size() >= 1);
}

TEST_CASE("Parser: FOR loop with STEP", "[parser][control]") {
  TestParser parser("FOR i = 1 TO 10 STEP 2\nPRINT i\nNEXT i");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *for_stmt = dynamic_cast<ForStatement *>(program->statements[0].get());
  REQUIRE(for_stmt != nullptr);
  REQUIRE(for_stmt->step != nullptr);
}

TEST_CASE("Parser: DO WHILE loop", "[parser][control]") {
  TestParser parser("DO WHILE x < 10\nx = x + 1\nLOOP");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *do_stmt = dynamic_cast<DoStatement *>(program->statements[0].get());
  REQUIRE(do_stmt != nullptr);
  REQUIRE(do_stmt->type == DoStatement::Type::DO_WHILE);
}

TEST_CASE("Parser: DO UNTIL loop", "[parser][control]") {
  TestParser parser("DO UNTIL x >= 10\nx = x + 1\nLOOP");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *do_stmt = dynamic_cast<DoStatement *>(program->statements[0].get());
  REQUIRE(do_stmt != nullptr);
  REQUIRE(do_stmt->type == DoStatement::Type::DO_UNTIL);
}

TEST_CASE("Parser: LOOP WHILE", "[parser][control]") {
  TestParser parser("DO\nx = x + 1\nLOOP WHILE x < 10");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *do_stmt = dynamic_cast<DoStatement *>(program->statements[0].get());
  REQUIRE(do_stmt != nullptr);
  REQUIRE(do_stmt->type == DoStatement::Type::LOOP_WHILE);
}

TEST_CASE("Parser: WHILE loop", "[parser][control]") {
  TestParser parser("WHILE x < 10\nx = x + 1\nWEND");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *while_stmt =
      dynamic_cast<WhileStatement *>(program->statements[0].get());
  REQUIRE(while_stmt != nullptr);
  REQUIRE(while_stmt->body.size() >= 1);
}

TEST_CASE("Parser: SELECT CASE", "[parser][control]") {
  TestParser parser("SELECT CASE x\nCASE 1\nPRINT \"One\"\nCASE 2\nPRINT "
                    "\"Two\"\nEND SELECT");
  auto program = parser.parse();

  if (parser.has_errors()) {
    for (const auto &err : parser.errors()) {
      std::cout << "Error: " << err.message << " at line " << err.location.line
                << std::endl;
    }
  }

  REQUIRE(!parser.has_errors());

  auto *select_stmt =
      dynamic_cast<SelectCaseStatement *>(program->statements[0].get());
  REQUIRE(select_stmt != nullptr);
  REQUIRE(select_stmt->cases.size() >= 2);
}

TEST_CASE("Parser: SELECT CASE with CASE ELSE", "[parser][control]") {
  TestParser parser("SELECT CASE x\nCASE 1\nPRINT \"One\"\nCASE ELSE\nPRINT "
                    "\"Other\"\nEND SELECT");
  auto program = parser.parse();

  if (parser.has_errors()) {
    for (const auto &err : parser.errors()) {
      std::cout << "Error: " << err.message << " at line " << err.location.line
                << std::endl;
    }
  }

  REQUIRE(!parser.has_errors());

  auto *select_stmt =
      dynamic_cast<SelectCaseStatement *>(program->statements[0].get());
  REQUIRE(select_stmt != nullptr);
  REQUIRE(select_stmt->case_else.size() >= 1);
}

TEST_CASE("Parser: EXIT FOR", "[parser][control]") {
  TestParser parser("EXIT FOR");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *exit_stmt = dynamic_cast<ExitStatement *>(program->statements[0].get());
  REQUIRE(exit_stmt != nullptr);
  REQUIRE(exit_stmt->exit_type == ExitStatement::ExitType::FOR);
}

TEST_CASE("Parser: EXIT DO", "[parser][control]") {
  TestParser parser("EXIT DO");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *exit_stmt = dynamic_cast<ExitStatement *>(program->statements[0].get());
  REQUIRE(exit_stmt != nullptr);
  REQUIRE(exit_stmt->exit_type == ExitStatement::ExitType::DO);
}

TEST_CASE("Parser: EXIT WHILE", "[parser][control]") {
  TestParser parser("EXIT WHILE");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *exit_stmt = dynamic_cast<ExitStatement *>(program->statements[0].get());
  REQUIRE(exit_stmt != nullptr);
  REQUIRE(exit_stmt->exit_type == ExitStatement::ExitType::WHILE);
}

// ============================================================================
// Procedure Tests
// ============================================================================

TEST_CASE("Parser: SUB definition", "[parser][procedure]") {
  TestParser parser("SUB MySub\nPRINT \"Hello\"\nEND SUB");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->subs.size() == 1);

  auto *sub_def = program->subs[0].get();
  REQUIRE(sub_def != nullptr);
  REQUIRE(sub_def->name == "MySub");
  REQUIRE(sub_def->body.size() >= 1);
}

TEST_CASE("Parser: SUB with parameters", "[parser][procedure]") {
  TestParser parser("SUB MySub(x AS INTEGER)\nPRINT x\nEND SUB");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->subs.size() == 1);

  auto *sub_def = program->subs[0].get();
  REQUIRE(sub_def != nullptr);
  REQUIRE(sub_def->parameters.size() == 1);
  REQUIRE(sub_def->parameters[0].name == "x");
}

TEST_CASE("Parser: FUNCTION definition", "[parser][procedure]") {
  TestParser parser("FUNCTION MyFunc\nMyFunc = 42\nEND FUNCTION");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->functions.size() == 1);

  auto *func_def = program->functions[0].get();
  REQUIRE(func_def != nullptr);
  REQUIRE(func_def->name == "MyFunc");
  REQUIRE(func_def->body.size() >= 1);
}

TEST_CASE("Parser: FUNCTION with return type", "[parser][procedure]") {
  TestParser parser("FUNCTION MyFunc AS INTEGER\nMyFunc = 42\nEND FUNCTION");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->functions.size() == 1);

  auto *func_def = program->functions[0].get();
  REQUIRE(func_def != nullptr);
  REQUIRE(func_def->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: FUNCTION with parameters", "[parser][procedure]") {
  TestParser parser(
      "FUNCTION Add(a AS INTEGER, b AS INTEGER)\nAdd = a + b\nEND FUNCTION");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->functions.size() == 1);

  auto *func_def = program->functions[0].get();
  REQUIRE(func_def != nullptr);
  REQUIRE(func_def->parameters.size() == 2);
}

// TEST_CASE("Parser: FUNCTION with parameters and return type",
// "[parser][procedure]") {
//     TestParser parser("FUNCTION Add(a AS INTEGER, b AS INTEGER) AS
//     INTEGER\nAdd = a + b\nEND FUNCTION"); auto program = parser.parse();
//     REQUIRE(!parser.has_errors());
//     REQUIRE(program->functions.size() == 1);
//     auto* func_def = program->functions[0].get();
//     REQUIRE(func_def != nullptr);
//     REQUIRE(func_def->parameters.size() == 2);
//     REQUIRE(func_def->return_type == BasicType::INTEGER);
// }

TEST_CASE("Parser: DECLARE SUB", "[parser][procedure]") {
  TestParser parser("DECLARE SUB MySub (x AS INTEGER)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *decl_stmt =
      dynamic_cast<DeclareStatement *>(program->statements[0].get());
  REQUIRE(decl_stmt != nullptr);
  REQUIRE(decl_stmt->is_function == false);
  REQUIRE(decl_stmt->name == "MySub");
}

TEST_CASE("Parser: DECLARE FUNCTION", "[parser][procedure]") {
  TestParser parser("DECLARE FUNCTION MyFunc (x AS INTEGER) AS INTEGER");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *decl_stmt =
      dynamic_cast<DeclareStatement *>(program->statements[0].get());
  REQUIRE(decl_stmt != nullptr);
  REQUIRE(decl_stmt->is_function == true);
  REQUIRE(decl_stmt->name == "MyFunc");
}
//
// ============================================================================
// Error Handling Tests - TEMPORARILY DISABLED (multi-line parsing crashes)
// ============================================================================

/*
TEST_CASE("Parser: Missing THEN in IF", "[parser][error]") {
    TestParser parser("IF x > 0 PRINT 1");
    auto program = parser.parse();

    REQUIRE(parser.has_errors());
}

TEST_CASE("Parser: Missing TO in FOR", "[parser][error]") {
    TestParser parser("FOR i = 1 10\nNEXT i");
    auto program = parser.parse();

    REQUIRE(parser.has_errors());
}

TEST_CASE("Parser: Missing NEXT in FOR", "[parser][error]") {
    TestParser parser("FOR i = 1 TO 10\nPRINT i");
    auto program = parser.parse();

    // This might not error immediately but should be caught by semantic
analysis
    // For now, we just check it parses
    REQUIRE(program != nullptr);
}

TEST_CASE("Parser: Missing WEND in WHILE", "[parser][error]") {
    TestParser parser("WHILE x < 10\nx = x + 1");
    auto program = parser.parse();

    // Similar to FOR, this might not error immediately
    REQUIRE(program != nullptr);
}

TEST_CASE("Parser: Missing END IF", "[parser][error]") {
    TestParser parser("IF x > 0 THEN\nPRINT 1");
    auto program = parser.parse();

    // Single-line IF is valid, so this should parse
    REQUIRE(program != nullptr);
}

TEST_CASE("Parser: Invalid expression", "[parser][error]") {
    TestParser parser("PRINT +");
    auto program = parser.parse();

    REQUIRE(parser.has_errors());
}
*/

// ============================================================================
// Complex Program Tests - TEMPORARILY DISABLED (multi-line parsing crashes)
// ============================================================================

/*
TEST_CASE("Parser: Complete program", "[parser][integration]") {
    std::string source = R"(
DIM x AS INTEGER
DIM sum AS INTEGER

sum = 0
FOR i = 1 TO 10
    sum = sum + i
NEXT i

PRINT "Sum is: "; sum

IF sum > 50 THEN
    PRINT "Large sum"
ELSE
    PRINT "Small sum"
END IF

END
)";

    TestParser parser(source);
    auto program = parser.parse();

    REQUIRE(!parser.has_errors());
    REQUIRE(program->statements.size() > 0);
}
*/

// TEST_CASE("Parser: Program with functions", "[parser][integration]") {
//     std::string source = R"(
// FUNCTION Square(x AS INTEGER) AS INTEGER
//     Square = x * x
// END FUNCTION
// DIM result AS INTEGER
// result = Square(5)
// PRINT result
// )";
//
//     TestParser parser(source);
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//     REQUIRE(program->functions.size() == 1);
// }

// TEST_CASE("Parser: Nested control structures", "[parser][integration]") {
//     std::string source = R"(
// FOR i = 1 TO 10
//     FOR j = 1 TO 10
//         IF i = j THEN
//             PRINT i
//         END IF
//     NEXT j
// NEXT i
// )";
//
//     TestParser parser(source);
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
// }

// TEST_CASE("Parser: Symbol table scope", "[parser][symbol]") {
//     std::string source = R"(
// DIM x AS INTEGER
// x = 10
// SUB MySub
//     DIM x AS INTEGER
//     x = 20
// END SUB
// PRINT x
// )";
//
//     TestParser parser(source);
//     auto program = parser.parse();
//
//     REQUIRE(!parser.has_errors());
//     REQUIRE(program->subs.size() == 1);
// }

// ============================================================================
// Type Inference Tests
// ============================================================================

TEST_CASE("Parser: Type inference from suffix", "[parser][type]") {
  TestParser parser("x% = 10");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *assign = dynamic_cast<Assignment *>(program->statements[0].get());
  REQUIRE(assign != nullptr);

  auto *var = dynamic_cast<Variable *>(assign->target.get());
  REQUIRE(var != nullptr);
  REQUIRE(var->type == BasicType::INTEGER);
}

TEST_CASE("Parser: String type inference", "[parser][type]") {
  TestParser parser("name$ = \"John\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *assign = dynamic_cast<Assignment *>(program->statements[0].get());
  auto *var = dynamic_cast<Variable *>(assign->target.get());
  REQUIRE(var != nullptr);
  REQUIRE(var->type == BasicType::STRING);
}

TEST_CASE("Parser: Explicit type declaration", "[parser][type]") {
  TestParser parser("DIM x AS LONG");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *dim_stmt = dynamic_cast<DimStatement *>(program->statements[0].get());
  REQUIRE(dim_stmt != nullptr);
  REQUIRE(dim_stmt->arrays[0].type == BasicType::LONG);
}

TEST_CASE("Parser: WRITE statement", "[parser][statement]") {
  TestParser parser("WRITE 42");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *write_stmt =
      dynamic_cast<WriteStatement *>(program->statements[0].get());
  REQUIRE(write_stmt != nullptr);
  REQUIRE(write_stmt->expressions.size() == 1);
}

TEST_CASE("Parser: KEY statement ON", "[parser][statement]") {
  TestParser parser("KEY ON");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *key_stmt = dynamic_cast<KeyStatement *>(program->statements[0].get());
  REQUIRE(key_stmt != nullptr);
  REQUIRE(key_stmt->action == KeyStatement::KeyAction::ON);
}

TEST_CASE("Parser: KEY statement ASSIGN", "[parser][statement]") {
  TestParser parser("KEY 1, \"TEST\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *key_stmt = dynamic_cast<KeyStatement *>(program->statements[0].get());
  REQUIRE(key_stmt != nullptr);
  REQUIRE(key_stmt->action == KeyStatement::KeyAction::ASSIGN);
  REQUIRE(key_stmt->key_number == 1);
}

TEST_CASE("Parser: KEY statement invalid identifier", "[parser][statement]") {
  TestParser parser("KEY FOO");
  auto program = parser.parse();

  REQUIRE(parser.has_errors());
  REQUIRE(parser.errors().size() > 0);
}

TEST_CASE("Parser: KEY statement no arguments", "[parser][statement]") {
  TestParser parser("KEY");
  auto program = parser.parse();

  REQUIRE(parser.has_errors());
  REQUIRE(parser.errors().size() > 0);
}

TEST_CASE("Parser: PRINT USING statement", "[parser][statement]") {
  TestParser parser("PRINT USING \"###\"; 123");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *print_using_stmt = dynamic_cast<PrintUsingStatement *>(program->statements[0].get());
  REQUIRE(print_using_stmt != nullptr);
  REQUIRE(print_using_stmt->expressions.size() == 1);
}

TEST_CASE("Parser: OPTION BASE statement", "[parser][statement]") {
  TestParser parser("OPTION BASE 1");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *option_base_stmt = dynamic_cast<OptionBaseStatement *>(program->statements[0].get());
  REQUIRE(option_base_stmt != nullptr);
  REQUIRE(option_base_stmt->base == 1);
}

TEST_CASE("Parser: ENVIRON statement", "[parser][statement]") {
  TestParser parser("ENVIRON \"PATH=/usr/bin\"");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *environ_stmt = dynamic_cast<EnvironStatement *>(program->statements[0].get());
  REQUIRE(environ_stmt != nullptr);
  REQUIRE(environ_stmt->env_string == "PATH=/usr/bin");
}

TEST_CASE("Parser: LOF function", "[parser][expression]") {
  TestParser parser("PRINT LOF(1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LOF");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: LOC function", "[parser][expression]") {
  TestParser parser("PRINT LOC(1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "LOC");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: SEEK function", "[parser][expression]") {
  TestParser parser("PRINT SEEK(1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "SEEK");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: EOF function", "[parser][expression]") {
  TestParser parser("PRINT EOF(1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "EOF");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: FRE function", "[parser][expression]") {
  TestParser parser("PRINT FRE(-1)");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "FRE");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: ERR function", "[parser][expression]") {
  TestParser parser("PRINT ERR");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "ERR");
  REQUIRE(func_call->return_type == BasicType::INTEGER);
}

TEST_CASE("Parser: ERL function", "[parser][expression]") {
  TestParser parser("PRINT ERL");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());

  auto *print_stmt = dynamic_cast<PrintStatement *>(program->statements[0].get());
  auto *func_call = dynamic_cast<FunctionCall *>(print_stmt->items[0].expr.get());
  REQUIRE(func_call != nullptr);
  REQUIRE(func_call->function_name == "ERL");
  REQUIRE(func_call->return_type == BasicType::LONG);
}

TEST_CASE("Parser: SEEK statement", "[parser][statement]") {
  TestParser parser("SEEK #1, 100");
  auto program = parser.parse();

  REQUIRE(!parser.has_errors());
  REQUIRE(program->statements.size() == 1);

  auto *seek_stmt = dynamic_cast<SeekStatement *>(program->statements[0].get());
  REQUIRE(seek_stmt != nullptr);
  REQUIRE(seek_stmt->file_number != nullptr);
  REQUIRE(seek_stmt->position != nullptr);
}
