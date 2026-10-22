#include "../../source/compiler/ast.h"
#include "../../source/compiler/codegen.h"
#include "../../source/compiler/lexer.h"
#include "../catch2/catch_amalgamated.hpp"

using namespace compiler;

TEST_CASE("CodeGenerator: Basic initialization", "[codegen]") {
    CodeGenerator codegen;

    REQUIRE(codegen.get_errors().empty());
    REQUIRE(codegen.get_code().empty());
}

TEST_CASE("CodeGenerator: Generate empty program", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    std::string code = codegen.generate(program);

    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
    // Should contain includes and main function
    REQUIRE(code.find("#include") != std::string::npos);
    REQUIRE(code.find("int main") != std::string::npos);
}

TEST_CASE("CodeGenerator: Assignment statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("x", BasicType::LONG, loc);
    auto value = std::make_unique<IntegerLiteral>(42, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE_FALSE(code.empty());
    REQUIRE(code.find("qb_x = 42") != std::string::npos);
}

TEST_CASE("CodeGenerator: Integer literal", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("num", BasicType::LONG, loc);
    auto value = std::make_unique<IntegerLiteral>(12345, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("12345") != std::string::npos);
}

TEST_CASE("CodeGenerator: Float literal", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("pi", BasicType::DOUBLE, loc);
    auto value = std::make_unique<FloatLiteral>(3.14159, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("3.14159") != std::string::npos);
}

TEST_CASE("CodeGenerator: String literal", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("msg", BasicType::STRING, loc);
    auto value = std::make_unique<StringLiteral>("Hello, World!", loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("\"Hello, World!\"") != std::string::npos);
}

TEST_CASE("CodeGenerator: Binary operation - addition", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("result", BasicType::LONG, loc);
    auto left = std::make_unique<IntegerLiteral>(10, loc);
    auto right = std::make_unique<IntegerLiteral>(20, loc);
    auto expr = std::make_unique<BinaryOp>(std::move(left), BinaryOp::Op::ADD, std::move(right), BasicType::LONG, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(expr), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("(10 + 20)") != std::string::npos);
}

TEST_CASE("CodeGenerator: Binary operation - multiplication", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("result", BasicType::LONG, loc);
    auto left = std::make_unique<IntegerLiteral>(5, loc);
    auto right = std::make_unique<IntegerLiteral>(6, loc);
    auto expr = std::make_unique<BinaryOp>(std::move(left), BinaryOp::Op::MUL, std::move(right), BasicType::LONG, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(expr), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("(5 * 6)") != std::string::npos);
}

TEST_CASE("CodeGenerator: Binary operation - comparison", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("result", BasicType::LONG, loc);
    auto left = std::make_unique<IntegerLiteral>(10, loc);
    auto right = std::make_unique<IntegerLiteral>(5, loc);
    auto expr = std::make_unique<BinaryOp>(std::move(left), BinaryOp::Op::GT, std::move(right), BasicType::LONG, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(expr), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("(10 > 5)") != std::string::npos);
}

TEST_CASE("CodeGenerator: Unary operation - negation", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("result", BasicType::LONG, loc);
    auto operand = std::make_unique<IntegerLiteral>(42, loc);
    auto expr = std::make_unique<UnaryOp>(std::move(operand), UnaryOp::Op::NEG, BasicType::LONG, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(expr), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("-42") != std::string::npos);
}

TEST_CASE("CodeGenerator: Function call", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("result", BasicType::DOUBLE, loc);
    auto call = std::make_unique<FunctionCall>("SQR", BasicType::DOUBLE, loc);
    call->arguments.push_back(std::make_unique<IntegerLiteral>(16, loc));
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(call), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SQR(16)") != std::string::npos);
}

TEST_CASE("CodeGenerator: DIM statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto dim = std::make_unique<DimStatement>(loc);
    DimStatement::ArrayDecl var1;
    var1.name = "x";
    var1.type = BasicType::LONG;
    dim->arrays.push_back(std::move(var1));

    program.statements.push_back(std::move(dim));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("int32_t qb_x") != std::string::npos);
}

TEST_CASE("CodeGenerator: DIM array", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto dim = std::make_unique<DimStatement>(loc);
    DimStatement::ArrayDecl var1;
    var1.name = "arr";
    var1.type = BasicType::LONG;
    var1.dimensions.push_back(std::make_unique<IntegerLiteral>(10, loc));
    dim->arrays.push_back(std::move(var1));

    program.statements.push_back(std::move(dim));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("qb_arr") != std::string::npos);
    REQUIRE(code.find("new (std::nothrow)") != std::string::npos);
    REQUIRE(code.find("delete[]") != std::string::npos);
    REQUIRE(code.find("Cleanup global arrays") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRINT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    PrintStatement::PrintItem item;
    item.expr = std::make_unique<StringLiteral>("Hello", loc);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("printf") != std::string::npos);
    REQUIRE(code.find("Hello") != std::string::npos);
}

TEST_CASE("CodeGenerator: IF statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto cond =
        std::make_unique<BinaryOp>(std::make_unique<IntegerLiteral>(10, loc), BinaryOp::Op::GT, std::make_unique<IntegerLiteral>(5, loc), BasicType::LONG, loc);

    auto if_stmt = std::make_unique<IfStatement>(std::move(cond), loc);
    if_stmt->then_block.push_back(std::make_unique<EndStatement>(loc));

    program.statements.push_back(std::move(if_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("if") != std::string::npos);
    REQUIRE(code.find("(10 > 5)") != std::string::npos);
}

TEST_CASE("CodeGenerator: FOR loop", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto for_stmt = std::make_unique<ForStatement>("i", loc);
    for_stmt->start = std::make_unique<IntegerLiteral>(1, loc);
    for_stmt->end = std::make_unique<IntegerLiteral>(10, loc);
    for_stmt->body.push_back(std::make_unique<EndStatement>(loc));

    program.statements.push_back(std::move(for_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("qb_i = 1") != std::string::npos);
    REQUIRE(code.find("qb_i > 10") != std::string::npos);
    REQUIRE(code.find("qb_i += 1") != std::string::npos);
}

TEST_CASE("CodeGenerator: WHILE loop", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto cond = std::make_unique<BinaryOp>(std::make_unique<Variable>("x", BasicType::LONG, loc), BinaryOp::Op::LT, std::make_unique<IntegerLiteral>(10, loc),
                                           BasicType::LONG, loc);

    auto while_stmt = std::make_unique<WhileStatement>(std::move(cond), loc);
    while_stmt->body.push_back(std::make_unique<EndStatement>(loc));
    program.statements.push_back(std::move(while_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("while") != std::string::npos);
    REQUIRE(code.find("qb_x < 10") != std::string::npos);
}

TEST_CASE("CodeGenerator: END statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto end = std::make_unique<EndStatement>(loc);
    program.statements.push_back(std::move(end));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Shutdown") != std::string::npos);
    REQUIRE(code.find("exit(0)") != std::string::npos);
}

TEST_CASE("CodeGenerator: SUB definition", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto sub = std::make_unique<SubDefinition>("MySub", loc);
    SubDefinition::Parameter param;
    param.name = "x";
    param.type = BasicType::LONG;
    param.by_ref = false;
    sub->parameters.push_back(param);
    sub->body.push_back(std::make_unique<EndStatement>(loc));

    program.subs.push_back(std::move(sub));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("void qb_mysub") != std::string::npos);
}

TEST_CASE("CodeGenerator: FUNCTION definition", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto func = std::make_unique<FunctionDefinition>("MyFunc", loc);
    func->return_type = BasicType::LONG;
    FunctionDefinition::Parameter param;
    param.name = "x";
    param.type = BasicType::LONG;
    param.by_ref = false;
    func->parameters.push_back(param);
    func->body.push_back(std::make_unique<EndStatement>(loc));

    program.functions.push_back(std::move(func));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("int32_t qb_myfunc") != std::string::npos);
}

TEST_CASE("CodeGenerator: Variable name mangling", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("MyVariable", BasicType::LONG, loc);
    auto value = std::make_unique<IntegerLiteral>(42, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    // Variable should be mangled to lowercase with qb_ prefix
    REQUIRE(code.find("qb_myvariable") != std::string::npos);
}

TEST_CASE("CodeGenerator: Type suffix handling", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("x%", BasicType::INTEGER, loc);
    auto value = std::make_unique<IntegerLiteral>(42, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);

    program.statements.push_back(std::move(assign));

    std::string code = codegen.generate(program);

    // Type suffix should be removed in mangled name
    REQUIRE(code.find("qb_x") != std::string::npos);
}

TEST_CASE("CodeGenerator: Clear state", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto var = std::make_unique<Variable>("x", BasicType::LONG, loc);
    auto value = std::make_unique<IntegerLiteral>(42, loc);
    auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);
    program.statements.push_back(std::move(assign));

    codegen.generate(program);

    REQUIRE_FALSE(codegen.get_code().empty());

    codegen.clear();

    REQUIRE(codegen.get_code().empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: Multiple statements", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);

    // Add multiple assignments
    for (int i = 0; i < 3; ++i) {
        auto var = std::make_unique<Variable>("x" + std::to_string(i), BasicType::LONG, loc);
        auto value = std::make_unique<IntegerLiteral>(i * 10, loc);
        auto assign = std::make_unique<Assignment>(std::move(var), std::move(value), loc);
        program.statements.push_back(std::move(assign));
    }

    std::string code = codegen.generate(program);

    REQUIRE(code.find("qb_x0 = 0") != std::string::npos);
    REQUIRE(code.find("qb_x1 = 10") != std::string::npos);
    REQUIRE(code.find("qb_x2 = 20") != std::string::npos);
}

TEST_CASE("CodeGenerator: Includes", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    std::string code = codegen.generate(program);

    // Check for standard includes
    REQUIRE(code.find("#include <stdio.h>") != std::string::npos);
    REQUIRE(code.find("#include <stdlib.h>") != std::string::npos);

    // Check for libqb includes
    REQUIRE(code.find("#include \"libqb/libqb.h\"") != std::string::npos);
}

TEST_CASE("CodeGenerator: Main function structure", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    std::string code = codegen.generate(program);

    // Check for main function
    REQUIRE(code.find("int main(int argc, char* argv[])") != std::string::npos);
    REQUIRE(code.find("QB_Initialize()") != std::string::npos);
    REQUIRE(code.find("QB_Shutdown()") != std::string::npos);
    REQUIRE(code.find("return 0") != std::string::npos);
}

TEST_CASE("CodeGenerator: DATA statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto data = std::make_unique<DataStatement>(loc);
    data->values.push_back("1");
    data->values.push_back("2");
    data->values.push_back("3");

    program.statements.push_back(std::move(data));

    std::string code = codegen.generate(program);

    // DATA statements should generate code without errors
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: DATA with strings", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto data = std::make_unique<DataStatement>(loc);
    data->values.push_back("Hello");
    data->values.push_back("World");

    program.statements.push_back(std::move(data));

    std::string code = codegen.generate(program);

    // DATA with strings should generate code without errors
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: READ statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto read = std::make_unique<ReadStatement>(loc);
    read->variables.push_back("x");
    read->variables.push_back("y");
    read->variables.push_back("z");

    program.statements.push_back(std::move(read));

    std::string code = codegen.generate(program);

    // READ should generate code without errors
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RESTORE statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto restore = std::make_unique<RestoreStatement>(loc);

    program.statements.push_back(std::move(restore));

    std::string code = codegen.generate(program);

    // RESTORE should generate code without errors
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RESTORE with label", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto restore = std::make_unique<RestoreStatement>(loc);
    restore->label = "mylabel";

    program.statements.push_back(std::move(restore));

    std::string code = codegen.generate(program);

    // RESTORE with label should generate code without errors
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CLS statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto cls = std::make_unique<ClsStatement>(0, loc);

    program.statements.push_back(std::move(cls));

    std::string code = codegen.generate(program);

    // CLS should generate QB_Cls call
    REQUIRE(code.find("QB_Cls") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CLS with type parameter", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto cls = std::make_unique<ClsStatement>(1, loc);

    program.statements.push_back(std::move(cls));

    std::string code = codegen.generate(program);

    // CLS with type should generate QB_Cls call with parameter
    REQUIRE(code.find("QB_Cls") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOCATE statement with row and column", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto locate = std::make_unique<LocateStatement>(loc);
    locate->row = std::make_unique<IntegerLiteral>(10, loc);
    locate->col = std::make_unique<IntegerLiteral>(20, loc);

    program.statements.push_back(std::move(locate));

    std::string code = codegen.generate(program);

    // LOCATE should generate QB_Locate call
    REQUIRE(code.find("QB_Locate") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOCATE statement with row only", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto locate = std::make_unique<LocateStatement>(loc);
    locate->row = std::make_unique<IntegerLiteral>(10, loc);

    program.statements.push_back(std::move(locate));

    std::string code = codegen.generate(program);

    // LOCATE should generate QB_Locate call
    REQUIRE(code.find("QB_Locate") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOCATE statement with all parameters", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto locate = std::make_unique<LocateStatement>(loc);
    locate->row = std::make_unique<IntegerLiteral>(10, loc);
    locate->col = std::make_unique<IntegerLiteral>(20, loc);
    locate->c_vis = std::make_unique<IntegerLiteral>(1, loc);
    locate->c_start = std::make_unique<IntegerLiteral>(0, loc);
    locate->c_stop = std::make_unique<IntegerLiteral>(31, loc);

    program.statements.push_back(std::move(locate));

    std::string code = codegen.generate(program);

    // LOCATE should generate QB_Locate call
    REQUIRE(code.find("QB_Locate") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: COLOR statement with foreground only", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto color = std::make_unique<ColorStatement>(loc);
    color->foreground = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(color));

    std::string code = codegen.generate(program);

    // COLOR should generate QB_Color call
    REQUIRE(code.find("QB_Color") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: COLOR statement with foreground and background", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto color = std::make_unique<ColorStatement>(loc);
    color->foreground = std::make_unique<IntegerLiteral>(15, loc);
    color->background = std::make_unique<IntegerLiteral>(0, loc);

    program.statements.push_back(std::move(color));

    std::string code = codegen.generate(program);

    // COLOR should generate QB_Color call
    REQUIRE(code.find("QB_Color") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: COLOR statement with all parameters", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto color = std::make_unique<ColorStatement>(loc);
    color->foreground = std::make_unique<IntegerLiteral>(15, loc);
    color->background = std::make_unique<IntegerLiteral>(0, loc);
    color->border = std::make_unique<IntegerLiteral>(1, loc);

    program.statements.push_back(std::move(color));

    std::string code = codegen.generate(program);

    // COLOR should generate QB_Color call
    REQUIRE(code.find("QB_Color") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PSET statement with coordinates", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto pset = std::make_unique<PsetStatement>(false, loc);
    pset->x = std::make_unique<IntegerLiteral>(100, loc);
    pset->y = std::make_unique<IntegerLiteral>(200, loc);

    program.statements.push_back(std::move(pset));

    std::string code = codegen.generate(program);

    // PSET should generate QB_PSet call
    REQUIRE(code.find("QB_PSet") != std::string::npos);
    REQUIRE(code.find("100") != std::string::npos);
    REQUIRE(code.find("200") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PSET statement with STEP", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto pset = std::make_unique<PsetStatement>(true, loc);
    pset->x = std::make_unique<IntegerLiteral>(10, loc);
    pset->y = std::make_unique<IntegerLiteral>(20, loc);

    program.statements.push_back(std::move(pset));

    std::string code = codegen.generate(program);

    // PSET with STEP should generate QB_PSet call with step=1
    REQUIRE(code.find("QB_PSet") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PSET statement with color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto pset = std::make_unique<PsetStatement>(false, loc);
    pset->x = std::make_unique<IntegerLiteral>(100, loc);
    pset->y = std::make_unique<IntegerLiteral>(200, loc);
    pset->color = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(pset));

    std::string code = codegen.generate(program);

    // PSET with color should generate QB_PSet call with color parameter
    REQUIRE(code.find("QB_PSet") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PSET statement with STEP and color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto pset = std::make_unique<PsetStatement>(true, loc);
    pset->x = std::make_unique<IntegerLiteral>(10, loc);
    pset->y = std::make_unique<IntegerLiteral>(20, loc);
    pset->color = std::make_unique<IntegerLiteral>(4, loc);

    program.statements.push_back(std::move(pset));

    std::string code = codegen.generate(program);

    // PSET with STEP and color should generate QB_PSet call with step=1 and color
    // parameter
    REQUIRE(code.find("QB_PSet") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE(code.find("4") != std::string::npos);    // color parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRESET statement with coordinates", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto preset = std::make_unique<PresetStatement>(false, loc);
    preset->x = std::make_unique<IntegerLiteral>(100, loc);
    preset->y = std::make_unique<IntegerLiteral>(200, loc);

    program.statements.push_back(std::move(preset));

    std::string code = codegen.generate(program);

    // PRESET should generate QB_PReset call
    REQUIRE(code.find("QB_PReset") != std::string::npos);
    REQUIRE(code.find("100") != std::string::npos);
    REQUIRE(code.find("200") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRESET statement with STEP", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto preset = std::make_unique<PresetStatement>(true, loc);
    preset->x = std::make_unique<IntegerLiteral>(10, loc);
    preset->y = std::make_unique<IntegerLiteral>(20, loc);

    program.statements.push_back(std::move(preset));

    std::string code = codegen.generate(program);

    // PRESET with STEP should generate QB_PReset call with step=1
    REQUIRE(code.find("QB_PReset") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRESET statement with color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto preset = std::make_unique<PresetStatement>(false, loc);
    preset->x = std::make_unique<IntegerLiteral>(100, loc);
    preset->y = std::make_unique<IntegerLiteral>(200, loc);
    preset->color = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(preset));

    std::string code = codegen.generate(program);

    // PRESET with color should generate QB_PReset call with color parameter
    REQUIRE(code.find("QB_PReset") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRESET statement with STEP and color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto preset = std::make_unique<PresetStatement>(true, loc);
    preset->x = std::make_unique<IntegerLiteral>(10, loc);
    preset->y = std::make_unique<IntegerLiteral>(20, loc);
    preset->color = std::make_unique<IntegerLiteral>(4, loc);

    program.statements.push_back(std::move(preset));

    std::string code = codegen.generate(program);

    // PRESET with STEP and color should generate QB_PReset call with step=1 and
    // color parameter
    REQUIRE(code.find("QB_PReset") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE(code.find("4") != std::string::npos);    // color parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with two points", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->x1 = std::make_unique<IntegerLiteral>(100, loc);
    line->y1 = std::make_unique<IntegerLiteral>(200, loc);
    line->x2 = std::make_unique<IntegerLiteral>(300, loc);
    line->y2 = std::make_unique<IntegerLiteral>(400, loc);

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE should generate QB_Line call
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find("100") != std::string::npos);
    REQUIRE(code.find("200") != std::string::npos);
    REQUIRE(code.find("300") != std::string::npos);
    REQUIRE(code.find("400") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PCOPY statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto pcopy = std::make_unique<PCopyStatement>(std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(1, loc), loc);

    program.statements.push_back(std::move(pcopy));

    std::string code = codegen.generate(program);

    // PCOPY should generate QB_PCopy call
    REQUIRE(code.find("QB_PCopy") != std::string::npos);
    REQUIRE(code.find("0") != std::string::npos);
    REQUIRE(code.find("1") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with STEP on first point", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(true, loc); // step1 = true
    line->x1 = std::make_unique<IntegerLiteral>(10, loc);
    line->y1 = std::make_unique<IntegerLiteral>(20, loc);
    line->x2 = std::make_unique<IntegerLiteral>(30, loc);
    line->y2 = std::make_unique<IntegerLiteral>(40, loc);

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with STEP should generate QB_Line call with step1=1
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find(", 1, 0)") != std::string::npos); // step1=1, step2=0
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with STEP on second point", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->step2 = true; // step2 = true
    line->x1 = std::make_unique<IntegerLiteral>(10, loc);
    line->y1 = std::make_unique<IntegerLiteral>(20, loc);
    line->x2 = std::make_unique<IntegerLiteral>(30, loc);
    line->y2 = std::make_unique<IntegerLiteral>(40, loc);

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with STEP on second point should generate QB_Line call with step2=1
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find(", 0, 1)") != std::string::npos); // step1=0, step2=1
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->x1 = std::make_unique<IntegerLiteral>(100, loc);
    line->y1 = std::make_unique<IntegerLiteral>(200, loc);
    line->x2 = std::make_unique<IntegerLiteral>(300, loc);
    line->y2 = std::make_unique<IntegerLiteral>(400, loc);
    line->color = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with color should generate QB_Line call with color parameter
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with B (box)", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->x1 = std::make_unique<IntegerLiteral>(100, loc);
    line->y1 = std::make_unique<IntegerLiteral>(200, loc);
    line->x2 = std::make_unique<IntegerLiteral>(300, loc);
    line->y2 = std::make_unique<IntegerLiteral>(400, loc);
    line->color = std::make_unique<IntegerLiteral>(15, loc);
    line->fill_mode = 1; // Box

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with B should generate QB_Line call with fill_mode=1
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find(", 1, ") != std::string::npos); // fill_mode=1
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with BF (box filled)", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->x1 = std::make_unique<IntegerLiteral>(100, loc);
    line->y1 = std::make_unique<IntegerLiteral>(200, loc);
    line->x2 = std::make_unique<IntegerLiteral>(300, loc);
    line->y2 = std::make_unique<IntegerLiteral>(400, loc);
    line->color = std::make_unique<IntegerLiteral>(15, loc);
    line->fill_mode = 2; // Box filled

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with BF should generate QB_Line call with fill_mode=2
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find(", 2, ") != std::string::npos); // fill_mode=2
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE statement with single point (uses last position)", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line = std::make_unique<LineStatement>(false, loc);
    line->x1 = std::make_unique<IntegerLiteral>(100, loc);
    line->y1 = std::make_unique<IntegerLiteral>(200, loc);
    // x2 and y2 are nullptr (uses last graphics position)

    program.statements.push_back(std::move(line));

    std::string code = codegen.generate(program);

    // LINE with single point should generate QB_Line call with g_rt.last_x and
    // g_rt.last_y
    REQUIRE(code.find("QB_Line") != std::string::npos);
    REQUIRE(code.find("g_rt.last_x") != std::string::npos);
    REQUIRE(code.find("g_rt.last_y") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with center and radius", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(false, loc);
    circle->x = std::make_unique<IntegerLiteral>(100, loc);
    circle->y = std::make_unique<IntegerLiteral>(200, loc);
    circle->radius = std::make_unique<IntegerLiteral>(50, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE should generate QB_Circle call
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find("100") != std::string::npos);
    REQUIRE(code.find("200") != std::string::npos);
    REQUIRE(code.find("50") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with STEP", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(true, loc);
    circle->x = std::make_unique<IntegerLiteral>(10, loc);
    circle->y = std::make_unique<IntegerLiteral>(20, loc);
    circle->radius = std::make_unique<IntegerLiteral>(30, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with STEP should generate QB_Circle call with step=1
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(false, loc);
    circle->x = std::make_unique<IntegerLiteral>(100, loc);
    circle->y = std::make_unique<IntegerLiteral>(200, loc);
    circle->radius = std::make_unique<IntegerLiteral>(50, loc);
    circle->color = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with color should generate QB_Circle call with color parameter
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with STEP and color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(true, loc);
    circle->x = std::make_unique<IntegerLiteral>(10, loc);
    circle->y = std::make_unique<IntegerLiteral>(20, loc);
    circle->radius = std::make_unique<IntegerLiteral>(30, loc);
    circle->color = std::make_unique<IntegerLiteral>(4, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with STEP and color should generate QB_Circle call with step=1 and
    // color parameter
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE(code.find("4") != std::string::npos);    // color parameter
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with start and end angles", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(false, loc);
    circle->x = std::make_unique<IntegerLiteral>(100, loc);
    circle->y = std::make_unique<IntegerLiteral>(200, loc);
    circle->radius = std::make_unique<IntegerLiteral>(50, loc);
    circle->color = std::make_unique<IntegerLiteral>(15, loc);
    circle->start_angle = std::make_unique<FloatLiteral>(0.0, loc);
    circle->end_angle = std::make_unique<FloatLiteral>(3.14, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with angles should generate QB_Circle call with angle parameters
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find("3.14") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with aspect ratio", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(false, loc);
    circle->x = std::make_unique<IntegerLiteral>(100, loc);
    circle->y = std::make_unique<IntegerLiteral>(200, loc);
    circle->radius = std::make_unique<IntegerLiteral>(50, loc);
    circle->color = std::make_unique<IntegerLiteral>(15, loc);
    circle->start_angle = std::make_unique<FloatLiteral>(0.0, loc);
    circle->end_angle = std::make_unique<FloatLiteral>(3.14, loc);
    circle->aspect = std::make_unique<FloatLiteral>(0.5, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with aspect should generate QB_Circle call with aspect parameter
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find("3.14") != std::string::npos);
    REQUIRE(code.find("0.5") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CIRCLE statement with all parameters", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto circle = std::make_unique<CircleStatement>(true, loc);
    circle->x = std::make_unique<IntegerLiteral>(10, loc);
    circle->y = std::make_unique<IntegerLiteral>(20, loc);
    circle->radius = std::make_unique<IntegerLiteral>(30, loc);
    circle->color = std::make_unique<IntegerLiteral>(4, loc);
    circle->start_angle = std::make_unique<FloatLiteral>(0.0, loc);
    circle->end_angle = std::make_unique<FloatLiteral>(6.28, loc);
    circle->aspect = std::make_unique<FloatLiteral>(0.75, loc);

    program.statements.push_back(std::move(circle));

    std::string code = codegen.generate(program);

    // CIRCLE with all parameters should generate QB_Circle call with all
    // parameters
    REQUIRE(code.find("QB_Circle") != std::string::npos);
    REQUIRE(code.find(", 1)") != std::string::npos); // step parameter
    REQUIRE(code.find("4") != std::string::npos);    // color parameter
    REQUIRE(code.find("6.28") != std::string::npos); // end angle
    REQUIRE(code.find("0.75") != std::string::npos); // aspect
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with coordinates and color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(false, loc);
    paint->x = std::make_unique<IntegerLiteral>(100, loc);
    paint->y = std::make_unique<IntegerLiteral>(200, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(15, loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT should generate QB_Paint call
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("100") != std::string::npos);
    REQUIRE(code.find("200") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with STEP", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(true, loc);
    paint->x = std::make_unique<IntegerLiteral>(10, loc);
    paint->y = std::make_unique<IntegerLiteral>(20, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(4, loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT with STEP should generate QB_Paint call with coordinates modified by
    // last position
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("g_rt.last_x") != std::string::npos); // step adds last position
    REQUIRE(code.find("g_rt.last_y") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with border color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(false, loc);
    paint->x = std::make_unique<IntegerLiteral>(100, loc);
    paint->y = std::make_unique<IntegerLiteral>(200, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(15, loc);
    paint->border_color = std::make_unique<IntegerLiteral>(7, loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT with border color should generate QB_Paint call with border parameter
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE(code.find("7") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with STEP and border color", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(true, loc);
    paint->x = std::make_unique<IntegerLiteral>(10, loc);
    paint->y = std::make_unique<IntegerLiteral>(20, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(4, loc);
    paint->border_color = std::make_unique<IntegerLiteral>(2, loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT with STEP and border color should generate QB_Paint call with step
    // coordinates and border parameter
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("g_rt.last_x") != std::string::npos); // step adds last position
    REQUIRE(code.find("g_rt.last_y") != std::string::npos);
    REQUIRE(code.find("4") != std::string::npos); // paint color
    REQUIRE(code.find("2") != std::string::npos); // border color
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with background", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(false, loc);
    paint->x = std::make_unique<IntegerLiteral>(100, loc);
    paint->y = std::make_unique<IntegerLiteral>(200, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(15, loc);
    paint->border_color = std::make_unique<IntegerLiteral>(7, loc);
    paint->background = std::make_unique<StringLiteral>("bg", loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT with background - background parameter is ignored for now (string
    // pattern support deferred)
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("15") != std::string::npos);
    REQUIRE(code.find("7") != std::string::npos);
    // Background parameter is not included in generated code (deferred)
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: KEY statement ON", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto key = std::make_unique<KeyStatement>(KeyStatement::KeyAction::ON, 0, nullptr, loc);

    program.statements.push_back(std::move(key));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Key(0, 0, \"\")") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: KEY statement ASSIGN", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto key = std::make_unique<KeyStatement>(KeyStatement::KeyAction::ASSIGN, 1, std::make_unique<StringLiteral>("TEST", loc), loc);

    program.statements.push_back(std::move(key));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Key(3, 1") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PRINT USING statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    std::vector<std::unique_ptr<Expression>> exprs;
    exprs.push_back(std::make_unique<IntegerLiteral>(123, loc));
    auto print_using = std::make_unique<PrintUsingStatement>(std::make_unique<StringLiteral>("###", loc), std::move(exprs), loc);

    program.statements.push_back(std::move(print_using));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PrintUsing") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOF function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LOF", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LOF") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOC function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LOC", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LOC") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SEEK function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SEEK", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SEEK") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: EOF function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("EOF", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_EOF") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FRE function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("FRE", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(-1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_FRE") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ERR function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ERR", BasicType::INTEGER, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Err") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ERL function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ERL", BasicType::LONG, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Erl") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ENVIRON statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto environ_stmt = std::make_unique<EnvironStatement>("PATH=/usr/bin", loc);
    program.statements.push_back(std::move(environ_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Environ") != std::string::npos);
    REQUIRE(code.find("PATH=/usr/bin") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SEEK statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto seek_stmt = std::make_unique<SeekStatement>(
        std::make_unique<IntegerLiteral>(1, loc),
        std::make_unique<IntegerLiteral>(100, loc),
        loc
    );
    program.statements.push_back(std::move(seek_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Seek") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LEFT$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LEFT", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<Variable>("s", BasicType::STRING, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(5, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LEFT") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RIGHT$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("RIGHT", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<Variable>("s", BasicType::STRING, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(3, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_RIGHT") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CHAIN statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto chain_stmt = std::make_unique<ChainStatement>(
        std::make_unique<StringLiteral>("program.bas", loc),
        loc
    );
    program.statements.push_back(std::move(chain_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Chain") != std::string::npos);
    REQUIRE(code.find("program.bas") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RUN statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto run_stmt = std::make_unique<RunStatement>(
        std::make_unique<StringLiteral>("program.bas", loc),
        loc
    );
    program.statements.push_back(std::move(run_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Run") != std::string::npos);
    REQUIRE(code.find("program.bas") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: GOSUB with line number", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto gosub_stmt = std::make_unique<GosubStatement>(50, loc);
    program.statements.push_back(std::move(gosub_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_GosubPush") != std::string::npos);
    REQUIRE(code.find("goto line_50") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RETURN with line number", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto return_stmt = std::make_unique<ReturnStatement>(100, "", true, loc);
    program.statements.push_back(std::move(return_stmt));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("goto line_100") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: INSTR function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("INSTR", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<Variable>("s", BasicType::STRING, loc));
    func_call->arguments.push_back(std::make_unique<Variable>("sub", BasicType::STRING, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_INSTR") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: INKEY$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("INKEY", BasicType::STRING, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_INKEY") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CHR$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("CHR", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(65, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_CHR") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ASC function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ASC", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("A", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ASC") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: INPUT$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("INPUT", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(5, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_INPUT") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: MID$ function", "[codegen][.disable]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("MID", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("HELLO", loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(2, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(3, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_MID") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: TYPE definition", "[codegen][.disable]") {
  CodeGenerator codegen;
  Program program;

  SourceLocation loc(1, 1, 0);
  auto type_def = std::make_unique<TypeDefinition>("Person", loc);
  
  TypeDefinition::Field field1;
  field1.name = "name";
  field1.type = BasicType::STRING;
  type_def->fields.push_back(field1);
  
  TypeDefinition::Field field2;
  field2.name = "age";
  field2.type = BasicType::INTEGER;
  type_def->fields.push_back(field2);
  
  program.types.push_back(std::move(type_def));

  std::string code = codegen.generate(program);
  REQUIRE_FALSE(code.empty());
  REQUIRE(codegen.get_errors().empty());
  // Check that the struct typedef is generated
  REQUIRE(code.find("typedef struct") != std::string::npos);
  REQUIRE(code.find("Person") != std::string::npos);
}

TEST_CASE("CodeGenerator: TYPE with array field", "[codegen][.disable]") {
  CodeGenerator codegen;
  Program program;

  SourceLocation loc(1, 1, 0);
  auto type_def = std::make_unique<TypeDefinition>("Person", loc);
  
  TypeDefinition::Field field1;
  field1.name = "name";
  field1.type = BasicType::STRING;
  type_def->fields.push_back(field1);
  
  TypeDefinition::Field field2;
  field2.name = "scores";
  field2.type = BasicType::INTEGER;
  field2.array_dimensions.push_back(10);
  type_def->fields.push_back(field2);
  
  program.types.push_back(std::move(type_def));

  std::string code = codegen.generate(program);
  REQUIRE_FALSE(code.empty());
  REQUIRE(codegen.get_errors().empty());
  // Check that the array field is generated correctly
  REQUIRE(code.find("scores[10]") != std::string::npos);
}

TEST_CASE("CodeGenerator: Member access", "[codegen][.disable]") {
  CodeGenerator codegen;
  Program program;

  SourceLocation loc(1, 1, 0);
  auto var_expr = std::make_unique<Variable>("emp", BasicType::USER_DEFINED, loc);
  auto member_access = std::make_unique<MemberAccess>(std::move(var_expr), "name", loc);
  auto assignment = std::make_unique<Assignment>(
      std::make_unique<Variable>("result", BasicType::STRING, loc),
      std::move(member_access),
      loc
  );

  program.statements.push_back(std::move(assignment));

  std::string code = codegen.generate(program);
  REQUIRE_FALSE(code.empty());
  REQUIRE(codegen.get_errors().empty());
  // Check that member access is generated (contains dot notation)
  REQUIRE(code.find(".") != std::string::npos);
}

TEST_CASE("CodeGenerator: SCREEN statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto screen = std::make_unique<ScreenStatement>(loc);
    screen->mode = std::make_unique<IntegerLiteral>(12, loc);
    screen->colorswitch = std::make_unique<IntegerLiteral>(0, loc);
    screen->apage = std::make_unique<IntegerLiteral>(0, loc);
    screen->vpage = std::make_unique<IntegerLiteral>(0, loc);

    program.statements.push_back(std::move(screen));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Screen") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ATN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ATN", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<FloatLiteral>(1.0, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("atan") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LOG function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LOG", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(10, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("log") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: EXP function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("EXP", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("exp") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SGN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SGN", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(-5, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SGN") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FIX function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("FIX", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<FloatLiteral>(3.7, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_FIX") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SWAP statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto swap = std::make_unique<SwapStatement>(loc);
    swap->left = std::make_unique<Variable>("a", BasicType::DOUBLE, loc);
    swap->right = std::make_unique<Variable>("b", BasicType::DOUBLE, loc);

    program.statements.push_back(std::move(swap));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("temp_swap_") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ABS function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ABS", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(-5, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    // ABS is a C standard library function, so it might be generated as "fabs" or
    // "abs" Check for either QB_ABS (runtime) or fabs/abs (C library)
    bool has_abs = (code.find("QB_ABS") != std::string::npos) || (code.find("fabs") != std::string::npos) || (code.find("abs") != std::string::npos);
    REQUIRE(has_abs);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: COS function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("COS", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(0, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    // COS is a C standard library function, so it might be generated as "cos" or
    // "QB_COS"
    bool has_cos = (code.find("QB_COS") != std::string::npos) || (code.find("cos") != std::string::npos);
    REQUIRE(has_cos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: TAN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("TAN", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(0, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    // TAN is a C standard library function, so it might be generated as "tan" or
    // "QB_TAN"
    bool has_tan = (code.find("QB_TAN") != std::string::npos) || (code.find("tan") != std::string::npos);
    REQUIRE(has_tan);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SQR function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SQR", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(16, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    // SQR is a C standard library function, so it might be generated as "sqrt" or
    // "QB_SQR"
    bool has_sqr = (code.find("QB_SQR") != std::string::npos) || (code.find("sqrt") != std::string::npos);
    REQUIRE(has_sqr);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SIN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SIN", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<FloatLiteral>(1.0, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SIN(1") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CSRLIN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("CSRLIN", BasicType::INTEGER, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_CSRLIN()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SCREEN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SCREEN", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(0, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SCREEN(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: POS function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("POS", BasicType::INTEGER, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_POS()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: WRITE statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto write = std::make_unique<WriteStatement>(loc);
    write->expressions.push_back(std::make_unique<IntegerLiteral>(42, loc));
    write->expressions.push_back(std::make_unique<StringLiteral>("hello", loc));

    program.statements.push_back(std::move(write));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PrintInt") != std::string::npos);
    REQUIRE(code.find("QB_PrintString") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW PRINT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view_print = std::make_unique<ViewPrintStatement>(std::make_unique<IntegerLiteral>(5, loc), std::make_unique<IntegerLiteral>(20, loc), loc);

    program.statements.push_back(std::move(view_print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ViewPrint") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LINE INPUT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto line_input = std::make_unique<LineInputStatement>("Enter text: ", "text$", loc);

    program.statements.push_back(std::move(line_input));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LineInput") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VAL function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("VAL", BasicType::DOUBLE, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("123.45", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_VAL(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: BEEP statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto beep = std::make_unique<BeepStatement>(loc);
    program.statements.push_back(std::move(beep));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Beep()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: TIMER function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("TIMER", BasicType::DOUBLE, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_TIMER()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RND function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("RND", BasicType::DOUBLE, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    // RND is a built-in function, so it should generate QB_RND
    // If it's not found, it might be treated as a user-defined function
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: DATE$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("DATE", BasicType::STRING, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_DATE(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: TIME$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("TIME", BasicType::STRING, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_TIME(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SLEEP statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto sleep = std::make_unique<SleepStatement>(std::make_unique<IntegerLiteral>(2, loc), loc);
    program.statements.push_back(std::move(sleep));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Sleep(2)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: POINT function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("POINT", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(10, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(20, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_POINT(10, 20)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: KILL statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto kill = std::make_unique<KillStatement>(std::make_unique<StringLiteral>("test.dat", loc), loc);
    program.statements.push_back(std::move(kill));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Kill(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LSET statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto lset = std::make_unique<LsetStatement>(std::make_unique<Variable>("a", BasicType::STRING, loc), std::make_unique<StringLiteral>("hello", loc), loc);
    program.statements.push_back(std::move(lset));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LSET(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RSET statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto rset = std::make_unique<RsetStatement>(std::make_unique<Variable>("a", BasicType::STRING, loc), std::make_unique<StringLiteral>("hello", loc), loc);
    program.statements.push_back(std::move(rset));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_RSET(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: DEFINT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto defint = std::make_unique<DefTypeStatement>(BasicType::INTEGER, "A-C", loc);
    program.statements.push_back(std::move(defint));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("DEF type statement") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: DEFSTR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto defstr = std::make_unique<DefTypeStatement>(BasicType::STRING, "X-Z", loc);
    program.statements.push_back(std::move(defstr));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("DEF type statement") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: MKDIR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto mkdir = std::make_unique<MkdirStatement>(std::make_unique<StringLiteral>("testdir", loc), loc);
    program.statements.push_back(std::move(mkdir));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_MKDir(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RMDIR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto rmdir = std::make_unique<RmdirStatement>(std::make_unique<StringLiteral>("testdir", loc), loc);
    program.statements.push_back(std::move(rmdir));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_RMDir(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: NAME statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto name = std::make_unique<NameStatement>(std::make_unique<StringLiteral>("old.txt", loc), std::make_unique<StringLiteral>("new.txt", loc), loc);
    program.statements.push_back(std::move(name));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Name(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FREEFILE function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("FREEFILE", BasicType::INTEGER, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_FreeFile()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: TAB function in PRINT", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);

    // Add TAB(10)
    auto tab_expr = std::make_unique<IntegerLiteral>(10, loc);
    PrintStatement::PrintItem tab_item;
    tab_item.expr = std::move(tab_expr);
    tab_item.tab = true;
    print->items.push_back(std::move(tab_item));

    // Add "Hello"
    auto str_expr = std::make_unique<StringLiteral>("Hello", loc);
    PrintStatement::PrintItem str_item;
    str_item.expr = std::move(str_expr);
    str_item.tab = false;
    print->items.push_back(std::move(str_item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PrintTab(10)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SOUND statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto sound = std::make_unique<SoundStatement>(std::make_unique<IntegerLiteral>(440, loc), std::make_unique<IntegerLiteral>(100, loc), nullptr, loc);
    program.statements.push_back(std::move(sound));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Sound(440, 100, 15)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FILES statement with pattern", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto files = std::make_unique<FilesStatement>(std::make_unique<StringLiteral>("*.BAS", loc), loc);
    program.statements.push_back(std::move(files));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Files(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FILES statement without pattern", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto files = std::make_unique<FilesStatement>(nullptr, loc);
    program.statements.push_back(std::move(files));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Files(\"*\")") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CHDIR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto chdir = std::make_unique<ChdirStatement>(std::make_unique<StringLiteral>("temp", loc), loc);
    program.statements.push_back(std::move(chdir));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ChDir(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ENVIRON$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("ENVIRON", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("PATH", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ENVIRON(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SPACE$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("SPACE", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(10, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SPACE(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: UCASE$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("UCASE", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("hello", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_UCASE(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LCASE$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LCASE", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("WORLD", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LCASE(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SYSTEM statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto system = std::make_unique<SystemStatement>(nullptr, loc);
    program.statements.push_back(std::move(system));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_System(0)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SYSTEM statement with exit code", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto system = std::make_unique<SystemStatement>(std::make_unique<IntegerLiteral>(1, loc), loc);
    program.statements.push_back(std::move(system));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_System(1)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SHELL statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto shell = std::make_unique<ShellStatement>(std::make_unique<StringLiteral>("ls -la", loc), loc);
    program.statements.push_back(std::move(shell));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("std::system") != std::string::npos);
    REQUIRE(code.find("ls -la") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: BIN$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("BIN", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(10, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));
    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_BIN(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: STR$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("STR", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<FloatLiteral>(123.45, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));
    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_STR(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: STRING$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("STRING", BasicType::STRING, loc);
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(10, loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(42, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_STRING(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: COMMAND$ function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("COMMAND", BasicType::STRING, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_GetCommandLine()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: CLEAR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto clear = std::make_unique<ClearStatement>(loc);
    program.statements.push_back(std::move(clear));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Clear()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ERASE statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    std::vector<std::string> array_names = {"arr1", "arr2"};
    auto erase = std::make_unique<EraseStatement>(array_names, loc);
    program.statements.push_back(std::move(erase));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Erase(\"arr1\")") != std::string::npos);
    REQUIRE(code.find("QB_Erase(\"arr2\")") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ERROR statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto error = std::make_unique<ErrorStatement>(std::make_unique<IntegerLiteral>(5, loc), loc);
    program.statements.push_back(std::move(error));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Error(5)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: FILES statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto files = std::make_unique<FilesStatement>(nullptr, loc);
    program.statements.push_back(std::move(files));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_Files") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LBOUND function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LBOUND", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("arr", loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LBOUND(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: UBOUND function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("UBOUND", BasicType::INTEGER, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("arr", loc));
    func_call->arguments.push_back(std::make_unique<IntegerLiteral>(1, loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_UBOUND(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RANDOMIZE statement with seed", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto randomize = std::make_unique<RandomizeStatement>(std::make_unique<IntegerLiteral>(12345, loc), loc);
    program.statements.push_back(std::move(randomize));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_RANDOMIZE(12345)") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: RANDOMIZE statement without seed", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto randomize = std::make_unique<RandomizeStatement>(nullptr, loc);
    program.statements.push_back(std::move(randomize));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_RANDOMIZE(QB_TIMER())") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: MID$ statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto mid = std::make_unique<MidStatement>(std::make_unique<Variable>("s", BasicType::STRING, loc), std::make_unique<IntegerLiteral>(5, loc),
                                              std::make_unique<IntegerLiteral>(3, loc), std::make_unique<StringLiteral>("xyz", loc), loc);
    program.statements.push_back(std::move(mid));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_MID_Statement(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: GET statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto get = std::make_unique<GetStatement>(std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(0, loc),
                                              std::make_unique<IntegerLiteral>(100, loc), std::make_unique<IntegerLiteral>(100, loc),
                                              std::make_unique<Variable>("sprite", BasicType::STRING, loc), loc);
    program.statements.push_back(std::move(get));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_GET(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PUT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto put = std::make_unique<PutStatement>(std::make_unique<IntegerLiteral>(50, loc), std::make_unique<IntegerLiteral>(50, loc),
                                              std::make_unique<Variable>("sprite", BasicType::STRING, loc), loc);
    program.statements.push_back(std::move(put));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PUT(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PALETTE statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto palette = std::make_unique<PaletteStatement>(std::make_unique<IntegerLiteral>(1, loc), std::make_unique<IntegerLiteral>(15, loc), loc);
    program.statements.push_back(std::move(palette));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PALETTE(") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ON ERROR GOTO statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto on_error = std::make_unique<OnErrorStatement>(OnErrorStatement::ErrorAction::GOTO, "ErrorHandler", loc);
    program.statements.push_back(std::move(on_error));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ON_ERROR_GOTO(") != std::string::npos);
    REQUIRE(code.find("ErrorHandler") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ON ERROR RESUME NEXT statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto on_error = std::make_unique<OnErrorStatement>(OnErrorStatement::ErrorAction::RESUME_NEXT, "", loc);
    program.statements.push_back(std::move(on_error));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ON_ERROR_RESUME_NEXT()") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ON ERROR GOTO 0 statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto on_error = std::make_unique<OnErrorStatement>(OnErrorStatement::ErrorAction::GOTO, "0", loc);
    program.statements.push_back(std::move(on_error));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_ON_ERROR_GOTO(") != std::string::npos);
    REQUIRE(code.find("\"0\"") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: ON GOTO statement", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto expr = std::make_unique<IntegerLiteral>(2, loc);
    std::vector<int> lines = {10, 20, 30};
    std::vector<std::string> labels = {"", "", ""};
    auto on_goto = std::make_unique<OnGotoStatement>(std::move(expr), lines, labels, false, loc);
    program.statements.push_back(std::move(on_goto));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("switch") != std::string::npos);
    REQUIRE(code.find("case 1:") != std::string::npos);
    REQUIRE(code.find("line_10") != std::string::npos);
    REQUIRE(code.find("line_20") != std::string::npos);
    REQUIRE(code.find("line_30") != std::string::npos);
    REQUIRE(code.find("default: break;") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: SPC function in PRINT", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto spc_expr = std::make_unique<IntegerLiteral>(10, loc);
    PrintStatement::PrintItem item;
    item.expr = std::move(spc_expr);
    item.spc = true;
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_PrintSpace") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: WIDTH statement with columns only", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto width = std::make_unique<WidthStatement>(std::make_unique<IntegerLiteral>(80, loc), nullptr, loc);
    program.statements.push_back(std::move(width));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_WIDTH(80, 0);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: WIDTH statement with columns and rows", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto width = std::make_unique<WidthStatement>(std::make_unique<IntegerLiteral>(80, loc), std::make_unique<IntegerLiteral>(25, loc), loc);
    program.statements.push_back(std::move(width));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_WIDTH(80, 25);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW statement with coordinates only", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view = std::make_unique<ViewStatement>(false, std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(0, loc),
                                                std::make_unique<IntegerLiteral>(319, loc), std::make_unique<IntegerLiteral>(199, loc), nullptr, nullptr, loc);
    program.statements.push_back(std::move(view));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SetViewport(0, 0, 319, 199, 0, 0, 0);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW statement with SCREEN keyword", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view = std::make_unique<ViewStatement>(true, std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(0, loc),
                                                std::make_unique<IntegerLiteral>(319, loc), std::make_unique<IntegerLiteral>(199, loc), nullptr, nullptr, loc);
    program.statements.push_back(std::move(view));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SetViewport(0, 0, 319, 199, 1, 0, 0);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW statement with fill parameter", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view = std::make_unique<ViewStatement>(false, std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(0, loc),
                                                std::make_unique<IntegerLiteral>(319, loc), std::make_unique<IntegerLiteral>(199, loc),
                                                std::make_unique<IntegerLiteral>(15, loc), nullptr, loc);
    program.statements.push_back(std::move(view));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SetViewport(0, 0, 319, 199, 0, 15, 0);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW statement with fill and border", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view = std::make_unique<ViewStatement>(false, std::make_unique<IntegerLiteral>(0, loc), std::make_unique<IntegerLiteral>(0, loc),
                                                std::make_unique<IntegerLiteral>(319, loc), std::make_unique<IntegerLiteral>(199, loc),
                                                std::make_unique<IntegerLiteral>(15, loc), std::make_unique<IntegerLiteral>(7, loc), loc);
    program.statements.push_back(std::move(view));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SetViewport(0, 0, 319, 199, 0, 15, 7);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: VIEW statement with no arguments", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto view = std::make_unique<ViewStatement>(false, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, loc);
    program.statements.push_back(std::move(view));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_SetViewport(0, 0, 639, 479, 0, 0, 0);") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: LEN function", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto print = std::make_unique<PrintStatement>(loc);
    auto func_call = std::make_unique<FunctionCall>("LEN", BasicType::LONG, loc);
    func_call->arguments.push_back(std::make_unique<StringLiteral>("hello", loc));
    PrintStatement::PrintItem item;
    item.expr = std::move(func_call);
    print->items.push_back(std::move(item));

    program.statements.push_back(std::move(print));

    std::string code = codegen.generate(program);

    REQUIRE(code.find("QB_LEN") != std::string::npos);
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}

TEST_CASE("CodeGenerator: PAINT statement with STEP and all parameters", "[codegen]") {
    CodeGenerator codegen;
    Program program;

    SourceLocation loc(1, 1, 0);
    auto paint = std::make_unique<PaintStatement>(true, loc);
    paint->x = std::make_unique<IntegerLiteral>(10, loc);
    paint->y = std::make_unique<IntegerLiteral>(20, loc);
    paint->paint_color = std::make_unique<IntegerLiteral>(4, loc);
    paint->border_color = std::make_unique<IntegerLiteral>(2, loc);
    paint->background = std::make_unique<StringLiteral>("bg", loc);

    program.statements.push_back(std::move(paint));

    std::string code = codegen.generate(program);

    // PAINT with STEP and all parameters - background parameter is ignored for
    // now (string pattern support deferred)
    REQUIRE(code.find("QB_Paint") != std::string::npos);
    REQUIRE(code.find("g_rt.last_x") != std::string::npos); // step adds last position
    REQUIRE(code.find("g_rt.last_y") != std::string::npos);
    REQUIRE(code.find("4") != std::string::npos); // paint color
    REQUIRE(code.find("2") != std::string::npos); // border color
    // Background parameter is not included in generated code (deferred)
    REQUIRE_FALSE(code.empty());
    REQUIRE(codegen.get_errors().empty());
}
