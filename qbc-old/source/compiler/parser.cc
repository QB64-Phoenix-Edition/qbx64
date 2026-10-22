#include "parser.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <typeinfo>

namespace compiler {

    // ============================================================================
    // AST Helper Functions
    // ============================================================================

    BasicType string_to_type(const std::string &type_str) {
        std::string upper = type_str;
        std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

        if (upper == "INTEGER" || upper == "INT")
            return BasicType::INTEGER;
        if (upper == "LONG")
            return BasicType::LONG;
        if (upper == "SINGLE")
            return BasicType::SINGLE;
        if (upper == "DOUBLE")
            return BasicType::DOUBLE;
        if (upper == "STRING" || upper == "STR")
            return BasicType::STRING;
        return BasicType::UNKNOWN;
    }

    const char *type_to_string(BasicType type) {
        switch (type) {
        case BasicType::INTEGER:
            return "INTEGER";
        case BasicType::LONG:
            return "LONG";
        case BasicType::SINGLE:
            return "SINGLE";
        case BasicType::DOUBLE:
            return "DOUBLE";
        case BasicType::STRING:
            return "STRING";
        default:
            return "UNKNOWN";
        }
    }

    const char *BinaryOp::op_to_string(Op op) {
        switch (op) {
        case Op::ADD:
            return "+";
        case Op::SUB:
            return "-";
        case Op::MUL:
            return "*";
        case Op::DIV:
            return "/";
        case Op::INT_DIV:
            return "\\";
        case Op::MOD:
            return "MOD";
        case Op::POWER:
            return "^";
        case Op::EQ:
            return "=";
        case Op::NE:
            return "<>";
        case Op::LT:
            return "<";
        case Op::GT:
            return ">";
        case Op::LE:
            return "<=";
        case Op::GE:
            return ">=";
        case Op::AND:
            return "AND";
        case Op::OR:
            return "OR";
        case Op::XOR:
            return "XOR";
        case Op::EQV:
            return "EQV";
        case Op::IMP:
            return "IMP";
        default:
            return "?";
        }
    }

    const char *UnaryOp::op_to_string(Op op) {
        switch (op) {
        case Op::NOT:
            return "NOT";
        case Op::NEG:
            return "-";
        case Op::PLUS:
            return "+";
        default:
            return "?";
        }
    }

    // ============================================================================
    // SymbolTable Implementation
    // ============================================================================

    SymbolTable::SymbolTable() : in_procedure_(false) {
        // Enter global scope
        enter_scope("global");
    }

    void SymbolTable::enter_scope(const std::string &scope_name) {
        Scope scope;
        scope.name = scope_name;
        scopes_.push_back(scope);
    }

    void SymbolTable::exit_scope() {
        if (scopes_.size() > 1) {
            scopes_.pop_back();
        }
    }

    bool SymbolTable::add_symbol(const Symbol &symbol) {
        if (scopes_.empty())
            return false;

        auto &current_scope = scopes_.back();
        if (current_scope.symbols.find(symbol.name) != current_scope.symbols.end()) {
            return false; // Symbol already exists in current scope
        }

        current_scope.symbols[symbol.name] = symbol;
        return true;
    }

    Symbol *SymbolTable::lookup(const std::string &name) {
        // Search from innermost scope outward
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->symbols.find(name);
            if (found != it->symbols.end()) {
                return &found->second;
            }
        }
        return nullptr;
    }

    Symbol *SymbolTable::lookup_in_current_scope(const std::string &name) {
        if (scopes_.empty())
            return nullptr;

        auto &current_scope = scopes_.back();
        auto found = current_scope.symbols.find(name);
        if (found != current_scope.symbols.end()) {
            return &found->second;
        }
        return nullptr;
    }

    bool SymbolTable::add_label(const std::string &label_name, int line_number, const SourceLocation &loc) {
        if (scopes_.empty())
            return false;

        auto &current_scope = scopes_.back();
        if (current_scope.symbols.find(label_name) != current_scope.symbols.end()) {
            return false; // Label already exists in current scope
        }

        Symbol sym(label_name, Symbol::Kind::LABEL, BasicType::UNKNOWN, loc);
        current_scope.symbols[label_name] = sym;
        return true;
    }

    // ============================================================================
    // Parser Implementation
    // ============================================================================

    Parser::Parser(const std::string &source) : lexer_(source) {
        // Initialize current token
        current_ = lexer_.next_token();
    }

    std::unique_ptr<Program> Parser::parse_program() {
        auto program = std::make_unique<Program>();

        parse_program_body(*program);

        return program;
    }

    void Parser::parse_program_body(Program &program) {
        while (!current_.is(TokenType::END_OF_FILE)) {
            try {
                size_t previous_offset = current_.location.offset;
                auto stmt = parse_statement();
                if (!stmt && current_.location.offset == previous_offset) {
                    synchronize();
                    continue;
                }

                if (stmt) {
                    // Check if it's a procedure definition
                    bool is_procedure = false;
                    if (dynamic_cast<SubDefinition *>(stmt.get())) {
                        program.subs.push_back(std::unique_ptr<SubDefinition>(static_cast<SubDefinition *>(stmt.release())));
                        is_procedure = true;
                    } else if (dynamic_cast<FunctionDefinition *>(stmt.get())) {
                        program.functions.push_back(std::unique_ptr<FunctionDefinition>(static_cast<FunctionDefinition *>(stmt.release())));
                        is_procedure = true;
                    } else if (dynamic_cast<TypeDefinition *>(stmt.get())) {
                        program.types.push_back(std::unique_ptr<TypeDefinition>(static_cast<TypeDefinition *>(stmt.release())));
                        is_procedure = true;
                    } else {
                        program.statements.push_back(std::move(stmt));
                    }

                    // Consume end of statement (colon or newline)
                    // Procedure definitions handle their own trailing tokens (END SUB, END
                    // FUNCTION, END TYPE) so we should NOT consume the newline after them
                    if (!is_procedure) {
                        if (current_.is(TokenType::COLON) || current_.is(TokenType::NEWLINE)) {
                            advance();
                        }
                    }
                }
            } catch (const ParseError &e) {
                errors_.push_back(e);
                synchronize();
            }
        }
    }

    // ============================================================================
    // Token Management
    // ============================================================================

    void Parser::advance() {
        current_ = lexer_.next_token();
    }

    void Parser::consume(TokenType type, const std::string &error_msg) {
        if (current_.is(type)) {
            advance();
            return;
        }
        error_at_current(error_msg);
    }

    bool Parser::match(TokenType type) {
        if (current_.is(type)) {
            advance();
            return true;
        }
        return false;
    }

    bool Parser::check(TokenType type) {
        return current_.is(type);
    }

    // ============================================================================
    // Error Reporting
    // ============================================================================

    void Parser::error(const std::string &message, const SourceLocation &loc) {
        errors_.push_back(ParseError(message, loc));
    }

    void Parser::error_at_current(const std::string &message) {
        error(message, current_.location);
    }

    void Parser::synchronize() {
        // Always advance at least one token to prevent infinite loops
        advance();

        // Add iteration limit to prevent infinite loops
        int iterations = 0;
        const int MAX_ITERATIONS = 1000;

        // Skip tokens until we find a statement boundary
        while (!current_.is(TokenType::END_OF_FILE) && iterations < MAX_ITERATIONS) {
            iterations++;

            if (is_end_of_statement()) {
                advance();
                return;
            }

            // Skip to known statement starters
            if (current_.is(TokenType::KW_IF) || current_.is(TokenType::KW_FOR) || current_.is(TokenType::KW_DO) || current_.is(TokenType::KW_WHILE) ||
                current_.is(TokenType::KW_SELECT) || current_.is(TokenType::KW_SUB) || current_.is(TokenType::KW_FUNCTION) || current_.is(TokenType::KW_DIM) ||
                current_.is(TokenType::KW_REDIM) || current_.is(TokenType::KW_CONST) || current_.is(TokenType::KW_DECLARE) || current_.is(TokenType::KW_TYPE) ||
                current_.is(TokenType::KW_END) || current_.is(TokenType::KW_EXIT) || current_.is(TokenType::KW_RETURN) || current_.is(TokenType::KW_GOTO) ||
                current_.is(TokenType::KW_GOSUB) || current_.is(TokenType::KW_CALL) || current_.is(TokenType::KW_PRINT) || current_.is(TokenType::KW_LINE) ||
                current_.is(TokenType::KW_INPUT) || current_.is(TokenType::KW_DATA) || current_.is(TokenType::KW_READ) || current_.is(TokenType::KW_RESTORE)) {
                return;
            }

            advance();
        }
    }

    // ============================================================================
    // Statement Parsing
    // ============================================================================

    std::unique_ptr<Statement> Parser::parse_statement_without_label() {
        // Check for declarations first
        if (check(TokenType::KW_DIM))
            return parse_dim_statement();
        if (check(TokenType::KW_REDIM))
            return parse_redim_statement();
        if (check(TokenType::KW_CONST))
            return parse_const_statement();
        if (check(TokenType::KW_TYPE))
            return parse_type_definition();
        if (check(TokenType::KW_DECLARE))
            return parse_declare_statement();
        if (check(TokenType::KW_SUB))
            return parse_sub_definition();
        if (check(TokenType::KW_FUNCTION))
            return parse_function_definition();

        // Check for control structures
        if (check(TokenType::KW_IF))
            return parse_if_statement();
        if (check(TokenType::KW_FOR))
            return parse_for_statement();
        if (check(TokenType::KW_DO))
            return parse_do_statement();
        if (check(TokenType::KW_WHILE))
            return parse_while_statement();
        if (check(TokenType::KW_SELECT))
            return parse_select_case_statement();

        // Check for other statements
        if (check(TokenType::KW_GOTO))
            return parse_goto_statement();
        if (check(TokenType::KW_GOSUB))
            return parse_gosub_statement();
        if (check(TokenType::KW_RETURN))
            return parse_return_statement();
        if (check(TokenType::KW_RESUME))
            return parse_resume_statement();
        if (check(TokenType::KW_CHAIN))
            return parse_chain_statement();
        if (check(TokenType::KW_RUN))
            return parse_run_statement();
        if (check(TokenType::KW_EXIT))
            return parse_exit_statement();
        if (check(TokenType::KW_END))
            return parse_end_statement();
        if (check(TokenType::KW_STOP))
            return parse_stop_statement();
        if (check(TokenType::KW_SYSTEM))
            return parse_system_statement();
        if (check(TokenType::KW_SHELL))
            return parse_shell_statement();
        if (check(TokenType::KW_ERROR))
            return parse_error_statement();
        if (check(TokenType::KW_CALL))
            return parse_call_statement();
        if (check(TokenType::KW_PRINT) || check(TokenType::QUESTION))
            return parse_print_statement();
        if (check(TokenType::KW_WRITE))
            return parse_write_statement();
        if (check(TokenType::KW_CLS))
            return parse_cls_statement();
        if (check(TokenType::KW_CLEAR))
            return parse_clear_statement();
        if (check(TokenType::KW_ERASE))
            return parse_erase_statement();
        if (check(TokenType::KW_BEEP))
            return parse_beep_statement();
        if (check(TokenType::KW_KEY))
            return parse_key_statement();
        if (check(TokenType::KW_NOISE))
            return parse_noise_statement();
        if (check(TokenType::KW_PLAY))
            return parse_play_statement();
        if (check(TokenType::KW_SOUND))
            return parse_sound_statement();
        if (check(TokenType::KW_OPTION))
            return parse_option_base_statement();
        if (check(TokenType::KW_ENVIRON))
            return parse_environ_statement();
        if (check(TokenType::KW_SLEEP))
            return parse_sleep_statement();
        if (check(TokenType::KW_RANDOMIZE))
            return parse_randomize_statement();
        if (check(TokenType::KW_KILL))
            return parse_kill_statement();
        if (check(TokenType::KW_LSET))
            return parse_lset_statement();
        if (check(TokenType::KW_MID))
            return parse_mid_statement();
        if (check(TokenType::KW_RSET))
            return parse_rset_statement();
        if (check(TokenType::KW_MKDIR))
            return parse_mkdir_statement();
        if (check(TokenType::KW_RMDIR))
            return parse_rmdir_statement();
        if (check(TokenType::KW_FILES))
            return parse_files_statement();
        if (check(TokenType::KW_CHDIR))
            return parse_chdir_statement();
        if (check(TokenType::KW_NAME))
            return parse_name_statement();
        if (check(TokenType::KW_LOCATE))
            return parse_locate_statement();
        if (check(TokenType::KW_COLOR))
            return parse_color_statement();
        if (check(TokenType::KW_PASET))
            return parse_pset_statement();
        if (check(TokenType::KW_PRESET))
            return parse_preset_statement();
        if (check(TokenType::KW_LINE))
            return parse_line_statement();
        if (check(TokenType::KW_CIRCLE))
            return parse_circle_statement();
        if (check(TokenType::KW_PAINT))
            return parse_paint_statement();
        if (check(TokenType::KW_SCREEN))
            return parse_screen_statement();
        if (check(TokenType::KW_GET))
            return parse_get_statement();
        if (check(TokenType::KW_PUT))
            return parse_put_statement();
        if (check(TokenType::KW_PALETTE))
            return parse_palette_statement();
        if (check(TokenType::KW_PCOPY))
            return parse_pcopy_statement();
        if (check(TokenType::KW_WIDTH))
            return parse_width_statement();
        if (check(TokenType::KW_VIEW))
            return parse_view_statement();
        if (check(TokenType::KW_VIEW_PRINT))
            return parse_view_print_statement();
        if (check(TokenType::KW_SWAP))
            return parse_swap_statement();
        if (check(TokenType::KW_ON)) {
            // Check if this is ON ERROR (error handling) or ON GOTO/GOSUB (computed
            // branch)
            if (lexer_.peek_token().type == TokenType::KW_ERROR) {
                return parse_on_error_statement();
            }
            return parse_on_goto_statement();
        }
        if (check(TokenType::KW_OPEN))
            return parse_open_statement();
        if (check(TokenType::KW_CLOSE))
            return parse_close_statement();
        if (check(TokenType::KW_SEEK))
            return parse_seek_statement();
        if (check(TokenType::KW_INPUT) || check(TokenType::KW_LINE_INPUT))
            return parse_input_statement();
        if (check(TokenType::KW_DATA))
            return parse_data_statement();
        if (check(TokenType::KW_READ))
            return parse_read_statement();
        if (check(TokenType::KW_RESTORE))
            return parse_restore_statement();
        if (check(TokenType::KW_DEFINT))
            return parse_deftype_statement(BasicType::INTEGER);
        if (check(TokenType::KW_DEFSNG))
            return parse_deftype_statement(BasicType::SINGLE);
        if (check(TokenType::KW_DEFDBL))
            return parse_deftype_statement(BasicType::DOUBLE);
        if (check(TokenType::KW_DEFSTR))
            return parse_deftype_statement(BasicType::STRING);

        // NOTE: This function does NOT check for LINE_NUMBER labels
        // This prevents infinite recursion when parse_statement calls itself

        // Check for identifier (could be assignment or label)
        if (check(TokenType::IDENTIFIER)) {
            // For now, always try to parse as assignment
            // Labels are rare and can be handled separately
            return parse_assignment();
        }

        // Check for label (identifier followed by colon)
        if (check(TokenType::LABEL)) {
            return parse_label_statement();
        }

        error_at_current("Expected statement");
        return nullptr;
    }

    std::unique_ptr<Statement> Parser::parse_statement() {
        // Check for declarations first
        if (check(TokenType::KW_DIM))
            return parse_dim_statement();
        if (check(TokenType::KW_REDIM))
            return parse_redim_statement();
        if (check(TokenType::KW_CONST))
            return parse_const_statement();
        if (check(TokenType::KW_TYPE))
            return parse_type_definition();
        if (check(TokenType::KW_DECLARE))
            return parse_declare_statement();
        if (check(TokenType::KW_SUB))
            return parse_sub_definition();
        if (check(TokenType::KW_FUNCTION))
            return parse_function_definition();

        // Check for control structures
        if (check(TokenType::KW_IF))
            return parse_if_statement();
        if (check(TokenType::KW_FOR))
            return parse_for_statement();
        if (check(TokenType::KW_DO))
            return parse_do_statement();
        if (check(TokenType::KW_WHILE))
            return parse_while_statement();
        if (check(TokenType::KW_SELECT))
            return parse_select_case_statement();

        // Check for other statements
        if (check(TokenType::KW_GOTO))
            return parse_goto_statement();
        if (check(TokenType::KW_GOSUB))
            return parse_gosub_statement();
        if (check(TokenType::KW_RETURN))
            return parse_return_statement();
        if (check(TokenType::KW_RESUME))
            return parse_resume_statement();
        if (check(TokenType::KW_CHAIN))
            return parse_chain_statement();
        if (check(TokenType::KW_RUN))
            return parse_run_statement();
        if (check(TokenType::KW_EXIT))
            return parse_exit_statement();
        if (check(TokenType::KW_END))
            return parse_end_statement();
        if (check(TokenType::KW_STOP))
            return parse_stop_statement();
        if (check(TokenType::KW_SYSTEM))
            return parse_system_statement();
        if (check(TokenType::KW_SHELL))
            return parse_shell_statement();
        if (check(TokenType::KW_ERROR))
            return parse_error_statement();
        if (check(TokenType::KW_CALL))
            return parse_call_statement();
        if (check(TokenType::KW_PRINT) || check(TokenType::QUESTION))
            return parse_print_statement();
        if (check(TokenType::KW_WRITE))
            return parse_write_statement();
        if (check(TokenType::KW_CLS))
            return parse_cls_statement();
        if (check(TokenType::KW_CLEAR))
            return parse_clear_statement();
        if (check(TokenType::KW_ERASE))
            return parse_erase_statement();
        if (check(TokenType::KW_BEEP))
            return parse_beep_statement();
        if (check(TokenType::KW_KEY))
            return parse_key_statement();
        if (check(TokenType::KW_NOISE))
            return parse_noise_statement();
        if (check(TokenType::KW_PLAY))
            return parse_play_statement();
        if (check(TokenType::KW_SOUND))
            return parse_sound_statement();
        if (check(TokenType::KW_OPTION))
            return parse_option_base_statement();
        if (check(TokenType::KW_ENVIRON))
            return parse_environ_statement();
        if (check(TokenType::KW_SLEEP))
            return parse_sleep_statement();
        if (check(TokenType::KW_RANDOMIZE))
            return parse_randomize_statement();
        if (check(TokenType::KW_KILL))
            return parse_kill_statement();
        if (check(TokenType::KW_LSET))
            return parse_lset_statement();
        if (check(TokenType::KW_MID))
            return parse_mid_statement();
        if (check(TokenType::KW_RSET))
            return parse_rset_statement();
        if (check(TokenType::KW_MKDIR))
            return parse_mkdir_statement();
        if (check(TokenType::KW_RMDIR))
            return parse_rmdir_statement();
        if (check(TokenType::KW_FILES))
            return parse_files_statement();
        if (check(TokenType::KW_CHDIR))
            return parse_chdir_statement();
        if (check(TokenType::KW_NAME))
            return parse_name_statement();
        if (check(TokenType::KW_LOCATE))
            return parse_locate_statement();
        if (check(TokenType::KW_COLOR))
            return parse_color_statement();
        if (check(TokenType::KW_PASET))
            return parse_pset_statement();
        if (check(TokenType::KW_PRESET))
            return parse_preset_statement();
        if (check(TokenType::KW_LINE))
            return parse_line_statement();
        if (check(TokenType::KW_CIRCLE))
            return parse_circle_statement();
        if (check(TokenType::KW_PAINT))
            return parse_paint_statement();
        if (check(TokenType::KW_SCREEN))
            return parse_screen_statement();
        if (check(TokenType::KW_GET))
            return parse_get_statement();
        if (check(TokenType::KW_PUT))
            return parse_put_statement();
        if (check(TokenType::KW_PALETTE))
            return parse_palette_statement();
        if (check(TokenType::KW_PCOPY))
            return parse_pcopy_statement();
        if (check(TokenType::KW_WIDTH))
            return parse_width_statement();
        if (check(TokenType::KW_VIEW))
            return parse_view_statement();
        if (check(TokenType::KW_VIEW_PRINT))
            return parse_view_print_statement();
        if (check(TokenType::KW_SWAP))
            return parse_swap_statement();
        if (check(TokenType::KW_ON)) {
            // Check if this is ON ERROR (error handling) or ON GOTO/GOSUB (computed
            // branch)
            if (lexer_.peek_token().type == TokenType::KW_ERROR) {
                return parse_on_error_statement();
            }
            return parse_on_goto_statement();
        }
        if (check(TokenType::KW_OPEN))
            return parse_open_statement();
        if (check(TokenType::KW_CLOSE))
            return parse_close_statement();
        if (check(TokenType::KW_SEEK))
            return parse_seek_statement();
        if (check(TokenType::KW_INPUT) || check(TokenType::KW_LINE_INPUT))
            return parse_input_statement();
        if (check(TokenType::KW_DATA))
            return parse_data_statement();
        if (check(TokenType::KW_READ))
            return parse_read_statement();
        if (check(TokenType::KW_RESTORE))
            return parse_restore_statement();
        if (check(TokenType::KW_DEFINT))
            return parse_deftype_statement(BasicType::INTEGER);
        if (check(TokenType::KW_DEFSNG))
            return parse_deftype_statement(BasicType::SINGLE);
        if (check(TokenType::KW_DEFDBL))
            return parse_deftype_statement(BasicType::DOUBLE);
        if (check(TokenType::KW_DEFSTR))
            return parse_deftype_statement(BasicType::STRING);

        // Check for line number label
        if (check(TokenType::LINE_NUMBER)) {
            int line_num = std::stoi(current_.value);
            SourceLocation label_loc = current_.location;
            advance();

            // Create label with name "L_" + line number (matching legacy qbc)
            auto label = std::make_unique<Label>(line_num, label_loc);

            // Register label in symbol table
            symbol_table_.add_label(label->label_name, line_num, label_loc);

            // Check if there's a statement after the label
            // If the next token is newline or colon, there's no statement
            if (check(TokenType::NEWLINE) || check(TokenType::COLON) || check(TokenType::END_OF_FILE)) {
                // No statement after label, return just the label
                return label;
            }

            // Parse the rest of the line (the statement after the label)
            auto stmt = parse_statement_without_label();

            // If there's a statement after the label, chain them
            if (stmt) {
                stmt->line_number = line_num; // Set line number on the statement
                stmt->set_prev(std::move(label));
                return stmt;
            } else {
                // No statement after label, return just the label
                return label;
            }
        }

        // Check for identifier (could be assignment or label)
        if (check(TokenType::IDENTIFIER)) {
            // For now, always try to parse as assignment
            // Labels are rare and can be handled separately
            return parse_assignment();
        }

        // Check for label (identifier followed by colon)
        if (check(TokenType::LABEL)) {
            return parse_label_statement();
        }

        error_at_current("Expected statement");
        return nullptr;
    }

    std::unique_ptr<Statement> Parser::parse_dim_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume DIM

        auto stmt = std::make_unique<DimStatement>(loc);

        int iteration = 0;
        do {
            iteration++;
            if (iteration > 100) {
                error("DIM statement parsing exceeded maximum iterations", current_.location);
                break;
            }

            std::string name = parse_identifier();
            BasicType type = infer_type_from_name(name);

            // Check for array dimensions FIRST (before AS type check)
            DimStatement::ArrayDecl decl;
            decl.name = name;
            decl.type = type;

            if (match(TokenType::LPAREN)) {
                // Parse array dimensions - use simple expressions to avoid recursion
                int dim_iteration = 0;
                do {
                    dim_iteration++;
                    if (dim_iteration > 50) {
                        error("Array dimension parsing exceeded maximum iterations", current_.location);
                        break;
                    }

                    // Parse simple dimension (literal or variable) to avoid recursion
                    if (check(TokenType::INTEGER_LITERAL)) {
                        std::string value = current_.value;
                        SourceLocation dim_loc = current_.location;
                        advance();
                        int64_t int_value = std::stoll(value);
                        decl.dimensions.push_back(std::make_unique<IntegerLiteral>(int_value, dim_loc));
                    } else if (check(TokenType::IDENTIFIER)) {
                        std::string var_name = current_.value;
                        SourceLocation dim_loc = current_.location;
                        advance();
                        BasicType var_type = infer_type_from_name(var_name);
                        decl.dimensions.push_back(std::make_unique<Variable>(var_name, var_type, dim_loc));
                    } else {
                        error("Expected integer literal or variable for array dimension", current_.location);
                        break;
                    }
                } while (match(TokenType::COMMA));
                consume(TokenType::RPAREN, "Expected ')' after array dimensions");
            }

            // Check for explicit type declaration AFTER array dimensions
            if (match(TokenType::KW_AS)) {
                TypeResult type_result = parse_type_with_name();
                decl.type = type_result.type;
                decl.is_user_type = (type_result.type == BasicType::USER_DEFINED);
                decl.user_type_name = type_result.user_type_name;
            }

            stmt->arrays.push_back(std::move(decl));

            // Add to symbol table
            Symbol sym(name, Symbol::Kind::VARIABLE, type, loc);
            symbol_table_.add_symbol(sym);

        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_redim_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume REDIM

        bool preserve = false;
        if (match(TokenType::KW_PRESERVE)) {
            preserve = true;
        }

        auto stmt = std::make_unique<RedimStatement>(preserve, loc);

        int iteration = 0;
        do {
            iteration++;
            if (iteration > 1000) {
                error("REDIM statement parsing exceeded maximum iterations", current_.location);
                break;
            }

            std::string name = parse_identifier();
            BasicType type = infer_type_from_name(name);

            if (match(TokenType::LPAREN)) {
                RedimStatement::ArrayDecl decl;
                decl.name = name;
                decl.type = type;

                int dim_iteration = 0;
                do {
                    dim_iteration++;
                    if (dim_iteration > 1000) {
                        error("REDIM dimension parsing exceeded maximum iterations", current_.location);
                        break;
                    }

                    // Parse dimension as a simple expression (avoid recursion)
                    if (check(TokenType::INTEGER_LITERAL)) {
                        std::string value = current_.value;
                        SourceLocation dim_loc = current_.location;
                        advance();
                        int64_t int_value = std::stoll(value);
                        decl.dimensions.push_back(std::make_unique<IntegerLiteral>(int_value, dim_loc));
                    } else if (check(TokenType::IDENTIFIER)) {
                        std::string var_name = current_.value;
                        SourceLocation dim_loc = current_.location;
                        advance();
                        BasicType var_type = infer_type_from_name(var_name);
                        decl.dimensions.push_back(std::make_unique<Variable>(var_name, var_type, dim_loc));
                    } else {
                        error("Expected integer literal or variable for array dimension", current_.location);
                        break;
                    }
                } while (match(TokenType::COMMA));

                consume(TokenType::RPAREN, "Expected ')' after array dimensions");
                stmt->arrays.push_back(std::move(decl));
            }

        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_const_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CONST

        auto stmt = std::make_unique<ConstStatement>(loc);

        int iteration = 0;
        do {
            iteration++;
            if (iteration > 1000) {
                error("CONST statement parsing exceeded maximum iterations", current_.location);
                break;
            }

            std::string name = parse_identifier();
            BasicType type = infer_type_from_name(name);

            if (match(TokenType::KW_AS)) {
                type = parse_type();
            }

            consume(TokenType::OP_ASSIGN, "Expected '=' after constant name");
            auto value = parse_expression();

            ConstStatement::ConstDecl decl;
            decl.name = name;
            decl.type = type;
            decl.value = std::move(value);
            stmt->constants.push_back(std::move(decl));

            // Add to symbol table
            Symbol sym(name, Symbol::Kind::CONSTANT, type, loc);
            symbol_table_.add_symbol(sym);

        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_type_definition() {
        SourceLocation loc = current_.location;
        advance(); // Consume TYPE

        std::string type_name = parse_identifier();
        auto stmt = std::make_unique<TypeDefinition>(type_name, loc);

        consume(TokenType::NEWLINE, "Expected newline after TYPE name");

        int iteration = 0;
        while (!check(TokenType::KW_END)) {
            iteration++;
            if (iteration > 100) {
                error("TYPE definition parsing exceeded maximum iterations", current_.location);
                break;
            }

            // In TYPE definitions, field names can be keywords (e.g., "name", "field", "data")
            // Accept both IDENTIFIER and keyword tokens
            std::string field_name;
            if (check(TokenType::IDENTIFIER)) {
                field_name = parse_identifier();
            } else if (current_.is_keyword()) {
                field_name = current_.value;
                advance();
            } else {
                error_at_current("Expected identifier or keyword for field name");
                skip_to_end_of_statement();
                continue;
            }
            
            // Check for array dimensions (e.g., field(10) AS INTEGER)
            std::vector<int> array_dimensions;
            if (match(TokenType::LPAREN)) {
                int dim_iteration = 0;
                do {
                    dim_iteration++;
                    if (dim_iteration > 10) {
                        error("Array dimension parsing exceeded maximum iterations", current_.location);
                        break;
                    }
                    if (check(TokenType::INTEGER_LITERAL)) {
                        std::string value = current_.value;
                        advance();
                        array_dimensions.push_back(std::stoi(value));
                    } else {
                        error("Expected integer literal for array dimension", current_.location);
                        break;
                    }
                } while (match(TokenType::COMMA));
                consume(TokenType::RPAREN, "Expected ')' after array dimensions");
            }
            
            consume(TokenType::KW_AS, "Expected AS in field declaration");
            TypeResult type_result = parse_type_with_name();
            
            TypeDefinition::Field field;
            field.name = field_name;
            field.type = type_result.type;
            field.user_type_name = type_result.user_type_name;
            field.array_dimensions = array_dimensions;
            stmt->fields.push_back(field);

            // Consume end of statement (colon or newline)
            if (current_.is(TokenType::COLON)) {
                advance();
            } else if (current_.is(TokenType::NEWLINE)) {
                advance();
            }
        }

        consume(TokenType::KW_END, "Expected END TYPE");
        consume(TokenType::KW_TYPE, "Expected TYPE after END");

        // Add to symbol table
        Symbol sym(type_name, Symbol::Kind::TYPE, BasicType::UNKNOWN, loc);
        symbol_table_.add_symbol(sym);

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_declare_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume DECLARE

        bool is_function = false;
        if (match(TokenType::KW_FUNCTION)) {
            is_function = true;
        } else if (match(TokenType::KW_SUB)) {
            is_function = false;
        } else {
            error_at_current("Expected FUNCTION or SUB after DECLARE");
            return nullptr;
        }

        std::string name = parse_identifier();
        auto stmt = std::make_unique<DeclareStatement>(is_function, name, loc);

        // Parse parameters
        if (match(TokenType::LPAREN)) {
            stmt->parameters = parse_parameter_list();
            consume(TokenType::RPAREN, "Expected ')' after parameter list");
        }

        // Parse return type for functions
        if (is_function && match(TokenType::KW_AS)) {
            stmt->return_type = parse_type();
        }

        // Add to symbol table
        Symbol::Kind kind = is_function ? Symbol::Kind::FUNCTION : Symbol::Kind::SUB;
        Symbol sym(name, kind, stmt->return_type, loc);
        symbol_table_.add_symbol(sym);

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_sub_definition() {
        SourceLocation loc = current_.location;
        advance(); // Consume SUB

        std::string name = parse_identifier();
        auto stmt = std::make_unique<SubDefinition>(name, loc);

        // Parse parameters
        if (match(TokenType::LPAREN)) {
            int iteration = 0;
            while (!check(TokenType::RPAREN) && !check(TokenType::END_OF_FILE)) {
                iteration++;
                if (iteration > 1000) {
                    error("SUB parameter parsing exceeded maximum iterations", current_.location);
                    break;
                }

                SubDefinition::Parameter param;

                bool by_ref = true; // Default is BYREF in QB
                if (match(TokenType::KW_BYVAL)) {
                    by_ref = false;
                } else if (match(TokenType::KW_BYREF)) {
                    by_ref = true;
                }

                param.name = parse_identifier();
                param.type = infer_type_from_name(param.name);

                if (match(TokenType::KW_AS)) {
                    param.type = parse_type();
                }

                param.by_ref = by_ref;
                stmt->parameters.push_back(param);

                if (!match(TokenType::COMMA))
                    break;
            }
            consume(TokenType::RPAREN, "Expected ')' after parameter list");
        }

        // Check for STATIC
        if (match(TokenType::KW_STATIC)) {
            stmt->is_static = true;
        }

        // Enter new scope for the sub with RAII guard
        symbol_table_.enter_scope(name);
        symbol_table_.set_procedure_context(true);
        ScopeGuard scope_guard(*this);

        // Add parameters to symbol table
        for (const auto &param : stmt->parameters) {
            Symbol sym(param.name, Symbol::Kind::VARIABLE, param.type, loc);
            symbol_table_.add_symbol(sym);
        }

        // Parse body using statement sequence
        std::vector<TokenType> stop_tokens = {TokenType::KW_END_SUB};
        auto body_statements = parse_statement_sequence(stop_tokens, true);
        for (auto &s : body_statements) {
            stmt->body.push_back(std::move(s));
        }

        consume(TokenType::KW_END_SUB, "Expected END SUB");

        // Scope is automatically exited when scope_guard goes out of scope
        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_function_definition() {
        SourceLocation loc = current_.location;
        advance(); // Consume FUNCTION

        std::string name = parse_identifier();
        BasicType return_type = infer_type_from_name(name);

        if (match(TokenType::KW_AS)) {
            return_type = parse_type();
        }

        auto stmt = std::make_unique<FunctionDefinition>(name, loc);
        stmt->return_type = return_type;

        // Parse parameters
        if (match(TokenType::LPAREN)) {
            int iteration = 0;
            while (!check(TokenType::RPAREN) && !check(TokenType::END_OF_FILE)) {
                iteration++;
                if (iteration > 1000) {
                    error("FUNCTION parameter parsing exceeded maximum iterations", current_.location);
                    break;
                }

                FunctionDefinition::Parameter param;

                bool by_ref = true;
                if (match(TokenType::KW_BYVAL)) {
                    by_ref = false;
                } else if (match(TokenType::KW_BYREF)) {
                    by_ref = true;
                }

                param.name = parse_identifier();
                param.type = infer_type_from_name(param.name);

                if (match(TokenType::KW_AS)) {
                    param.type = parse_type();
                }

                param.by_ref = by_ref;
                stmt->parameters.push_back(param);

                if (!match(TokenType::COMMA))
                    break;
            }
            consume(TokenType::RPAREN, "Expected ')' after parameter list");
        }

        // Check for STATIC
        if (match(TokenType::KW_STATIC)) {
            stmt->is_static = true;
        }

        // Enter new scope for the function with RAII guard
        symbol_table_.enter_scope(name);
        symbol_table_.set_procedure_context(true);
        ScopeGuard scope_guard(*this);

        // Add parameters to symbol table
        for (const auto &param : stmt->parameters) {
            Symbol sym(param.name, Symbol::Kind::VARIABLE, param.type, loc);
            symbol_table_.add_symbol(sym);
        }

        // Add function name as variable for return value
        Symbol return_sym(name, Symbol::Kind::VARIABLE, return_type, loc);
        symbol_table_.add_symbol(return_sym);

        // Parse body using statement sequence
        std::vector<TokenType> stop_tokens = {TokenType::KW_END_FUNCTION};
        auto body_statements = parse_statement_sequence(stop_tokens, true);
        for (auto &s : body_statements) {
            stmt->body.push_back(std::move(s));
        }

        consume(TokenType::KW_END_FUNCTION, "Expected END FUNCTION");

        // Scope is automatically exited when scope_guard goes out of scope
        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_assignment() {
        std::string name = parse_identifier();
        SourceLocation loc = current_.location;

        std::unique_ptr<Expression> target;
        BasicType type = infer_type_from_name(name);
        auto var_expr = std::make_unique<Variable>(name, type, loc);

        // Check for member access (dot notation)
        if (match(TokenType::DOT)) {
            std::string field_name = parse_identifier();
            target = std::make_unique<MemberAccess>(std::move(var_expr), field_name, loc);
        } else if (match(TokenType::LPAREN)) {
            // Array access
            auto array_access = std::make_unique<ArrayAccess>(name, type, loc);
            do {
                array_access->indices.push_back(parse_expression());
            } while (match(TokenType::COMMA));
            consume(TokenType::RPAREN, "Expected ')' after array indices");
            target = std::move(array_access);
        } else {
            // Simple variable
            target = std::move(var_expr);
        }

        consume(TokenType::OP_ASSIGN, "Expected '=' in assignment");
        auto value = parse_expression();

        return std::make_unique<Assignment>(std::move(target), std::move(value), loc);
    }

    std::unique_ptr<Statement> Parser::parse_print_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PRINT or ?

        // Check for PRINT USING
        if (check(TokenType::KW_USING)) {
            return parse_print_using_statement();
        }

        auto stmt = std::make_unique<PrintStatement>(loc);

        int iteration = 0;
        while (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            iteration++;
            if (iteration > 1000) {
                error("PRINT statement parsing exceeded maximum iterations", current_.location);
                break;
            }

            if (match(TokenType::COMMA)) {
                // Comma means tab to next print zone
                stmt->items.emplace_back(nullptr, true, 0);
            } else if (match(TokenType::SEMICOLON)) {
                // Semicolon means no newline
                stmt->items.emplace_back(nullptr, false, 0);
            } else if (check(TokenType::KW_TAB)) {
                // TAB function for positioning
                advance(); // Consume TAB
                consume(TokenType::LPAREN, "Expected '(' after TAB");
                auto tab_expr = parse_expression();
                consume(TokenType::RPAREN, "Expected ')' after TAB expression");

                // Create a special print item for TAB
                // We'll store the tab expression and mark it as a tab
                stmt->items.emplace_back(std::move(tab_expr), true, 0);

                // Consume separator if present
                if (!match(TokenType::COMMA) && !match(TokenType::SEMICOLON)) {
                    break;
                }
            } else if (check(TokenType::KW_SPC)) {
                // SPC function for spacing
                advance(); // Consume SPC
                consume(TokenType::LPAREN, "Expected '(' after SPC");
                auto spc_expr = parse_expression();
                consume(TokenType::RPAREN, "Expected ')' after SPC expression");

                // Create a special print item for SPC (similar to TAB)
                stmt->items.emplace_back(std::move(spc_expr), false, 0);
                stmt->items.back().spc = true; // Mark as SPC

                // Consume separator if present
                if (!match(TokenType::COMMA) && !match(TokenType::SEMICOLON)) {
                    break;
                }
            } else {
                auto expr = parse_expression();
                stmt->items.emplace_back(std::move(expr), false, 0);

                // Check for separator
                if (!check(TokenType::COMMA) && !check(TokenType::SEMICOLON)) {
                    break;
                }
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_print_using_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume USING

        // Parse format string
        auto format_expr = parse_expression();
        consume(TokenType::SEMICOLON, "Expected ';' after format string in PRINT USING");

        // Parse expressions (separated by comma, semicolon, space, or tab)
        std::vector<std::unique_ptr<Expression>> exprs;
        while (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            auto expr = parse_expression();
            exprs.push_back(std::move(expr));

            if (!match(TokenType::SEMICOLON) && !match(TokenType::COMMA)) {
                break;
            }
        }

        return std::make_unique<PrintUsingStatement>(std::move(format_expr), std::move(exprs), loc);
    }

    std::unique_ptr<Statement> Parser::parse_write_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume WRITE

        auto stmt = std::make_unique<WriteStatement>(loc);

        // Parse expressions separated by commas
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            do {
                auto expr = parse_expression();
                stmt->expressions.push_back(std::move(expr));
            } while (match(TokenType::COMMA));
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_view_print_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume VIEW PRINT

        // Parse top row (required)
        auto top = parse_expression();

        // Parse bottom row (required)
        consume(TokenType::COMMA, "Expected ',' after top row in VIEW PRINT");
        auto bottom = parse_expression();

        return std::make_unique<ViewPrintStatement>(std::move(top), std::move(bottom), loc);
    }

    std::unique_ptr<Statement> Parser::parse_width_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume WIDTH

        // Parse columns expression (required)
        auto columns = parse_expression();

        // Parse optional rows parameter
        std::unique_ptr<Expression> rows = nullptr;
        if (match(TokenType::COMMA)) {
            rows = parse_expression();
        }

        return std::make_unique<WidthStatement>(std::move(columns), std::move(rows), loc);
    }

    std::unique_ptr<Statement> Parser::parse_view_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume VIEW

        // Parse SCREEN keyword (optional)
        bool screen = false;
        if (check(TokenType::KW_SCREEN)) {
            advance(); // Consume SCREEN
            screen = true;
        }

        // Check if VIEW has no arguments (reset viewport to full screen)
        if (is_end_of_statement()) {
            return std::make_unique<ViewStatement>(screen, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, loc);
        }

        // Parse coordinates (x1, y1)-(x2, y2)
        auto x1 = parse_expression();
        consume(TokenType::COMMA, "Expected comma after x1");
        auto y1 = parse_expression();
        consume(TokenType::OP_MINUS, "Expected '-' after y1");
        auto x2 = parse_expression();
        consume(TokenType::COMMA, "Expected comma after x2");
        auto y2 = parse_expression();

        // Parse optional fill and border parameters
        std::unique_ptr<Expression> fill = nullptr;
        std::unique_ptr<Expression> border = nullptr;

        if (match(TokenType::COMMA)) {
            fill = parse_expression();
            if (match(TokenType::COMMA)) {
                border = parse_expression();
            }
        }

        return std::make_unique<ViewStatement>(screen, std::move(x1), std::move(y1), std::move(x2), std::move(y2), std::move(fill), std::move(border), loc);
    }

    std::unique_ptr<Statement> Parser::parse_cls_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CLS

        // Parse optional type parameter (default -1 for auto)
        int type = -1;
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            auto expr = parse_expression();
            if (expr) {
                auto *int_lit = dynamic_cast<IntegerLiteral *>(expr.get());
                if (int_lit) {
                    type = int_lit->value;
                }
            }
        }

        return std::make_unique<ClsStatement>(type, loc);
    }

    std::unique_ptr<Statement> Parser::parse_clear_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CLEAR

        // CLEAR can have optional parameters (stack size, data segment size)
        // For modern implementation, we ignore these parameters
        // Syntax: CLEAR [,[stack_size][,data_segment_size]]
        // Skip any parameters
        while (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            advance();
        }

        return std::make_unique<ClearStatement>(loc);
    }

    std::unique_ptr<Statement> Parser::parse_erase_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume ERASE

        // Parse comma-separated list of array names
        std::vector<std::string> array_names;

        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            array_names.push_back(current_.value);
            advance(); // Consume first array name

            while (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    array_names.push_back(current_.value);
                    advance(); // Consume array name
                }
            }
        }

        return std::make_unique<EraseStatement>(array_names, loc);
    }

    std::unique_ptr<Statement> Parser::parse_beep_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume BEEP

        // Check if BEEP is followed by ON/OFF (Tandy/PCjr switch)
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            if (check(TokenType::KW_ON)) {
                advance(); // Consume ON
                return std::make_unique<BeepSwitchStatement>("ON", loc);
            } else if (check(TokenType::IDENTIFIER)) {
                std::string state = current_.value;
                if (state == "OFF") {
                    advance(); // Consume OFF
                    return std::make_unique<BeepSwitchStatement>("OFF", loc);
                }
            }
        }

        return std::make_unique<BeepStatement>(loc);
    }

    std::unique_ptr<Statement> Parser::parse_randomize_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RANDOMIZE

        // Parse optional seed expression
        std::unique_ptr<Expression> seed = nullptr;
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            seed = parse_expression();
        }

        return std::make_unique<RandomizeStatement>(std::move(seed), loc);
    }

    std::unique_ptr<Statement> Parser::parse_sound_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SOUND

        // Check if SOUND is followed by ON/OFF (Tandy/PCjr switch)
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            if (check(TokenType::KW_ON)) {
                advance(); // Consume ON
                return std::make_unique<SoundSwitchStatement>("ON", loc);
            } else if (check(TokenType::IDENTIFIER)) {
                std::string state = current_.value;
                if (state == "OFF") {
                    advance(); // Consume OFF
                    return std::make_unique<SoundSwitchStatement>("OFF", loc);
                }
            }
        }

        // Parse frequency (first parameter)
        auto frequency = parse_expression();

        // Expect comma
        consume(TokenType::COMMA, "Expected comma after frequency in SOUND statement");

        // Parse duration (second parameter)
        auto duration = parse_expression();

        // Check for optional volume parameter (third parameter)
        std::unique_ptr<Expression> volume;
        if (check(TokenType::COMMA)) {
            advance(); // Consume comma
            volume = parse_expression();
        }

        // Check for optional voice parameter (fourth parameter, Tandy/PCjr)
        std::unique_ptr<Expression> voice;
        if (check(TokenType::COMMA)) {
            advance(); // Consume comma
            voice = parse_expression();
        }

        // If voice parameter is present, use Sound3Statement
        if (voice) {
            return std::make_unique<Sound3Statement>(std::move(frequency), std::move(duration), std::move(volume), std::move(voice), loc);
        }

        // Otherwise use SoundStatement (with optional volume)
        return std::make_unique<SoundStatement>(std::move(frequency), std::move(duration), std::move(volume), loc);
    }

    std::unique_ptr<Statement> Parser::parse_noise_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume NOISE

        // Parse source (0-7)
        auto source = parse_expression();

        // Expect comma
        consume(TokenType::COMMA, "Expected comma after source in NOISE statement");

        // Parse volume (0-15)
        auto volume = parse_expression();

        // Expect comma
        consume(TokenType::COMMA, "Expected comma after volume in NOISE statement");

        // Parse duration
        auto duration = parse_expression();

        return std::make_unique<NoiseStatement>(std::move(source), std::move(volume), std::move(duration), loc);
    }

    std::unique_ptr<Statement> Parser::parse_key_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume KEY

        // Check for ON
        if (check(TokenType::KW_ON)) {
            advance();
            return std::make_unique<KeyStatement>(KeyStatement::KeyAction::ON, 0, nullptr, loc);
        } else if (check(TokenType::IDENTIFIER)) {
            // Check for OFF or LIST (parsed as IDENTIFIER)
            if (current_.value == "OFF") {
                advance();
                return std::make_unique<KeyStatement>(KeyStatement::KeyAction::OFF, 0, nullptr, loc);
            } else if (current_.value == "LIST") {
                advance();
                return std::make_unique<KeyStatement>(KeyStatement::KeyAction::LIST, 0, nullptr, loc);
            } else {
                // Invalid identifier - report error and consume
                error("KEY statement expected ON, OFF, LIST, or key number", current_.location);
                advance();
                return nullptr;
            }
        } else if (check(TokenType::INTEGER_LITERAL)) {
            // KEY n, string$
            int key_num = std::stoi(current_.value);
            advance();
            
            // Validate key number range (1-10 for F1-F10, 30-31 for F11-F12)
            if ((key_num < 1 || key_num > 10) && (key_num < 30 || key_num > 31)) {
                error("KEY number must be 1-10 (F1-F10) or 30-31 (F11-F12)", loc);
            }
            
            consume(TokenType::COMMA, "Expected ',' after key number");
            auto key_str = parse_expression();
            return std::make_unique<KeyStatement>(KeyStatement::KeyAction::ASSIGN, key_num, std::move(key_str), loc);
        }

        // KEY with no arguments - error
        error("KEY statement requires an argument (ON, OFF, LIST, or key number)", loc);
        return nullptr;
    }

    std::unique_ptr<Statement> Parser::parse_play_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PLAY

        // Check if PLAY is followed by ON/OFF/STOP (event switch)
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            if (check(TokenType::KW_ON)) {
                advance(); // Consume ON
                return std::make_unique<PlaySwitchStatement>("ON", loc);
            } else if (check(TokenType::IDENTIFIER)) {
                std::string state = current_.value;
                if (state == "OFF") {
                    advance(); // Consume OFF
                    return std::make_unique<PlaySwitchStatement>("OFF", loc);
                }
            } else if (check(TokenType::KW_STOP)) {
                advance(); // Consume STOP
                return std::make_unique<PlaySwitchStatement>("STOP", loc);
            }
        }

        // Parse music strings (up to 3 for Tandy/PCjr multi-channel)
        std::vector<std::unique_ptr<Expression>> music_strings;
        music_strings.push_back(parse_expression());

        // Check for additional strings (comma-separated)
        while (check(TokenType::COMMA)) {
            advance(); // Consume comma
            music_strings.push_back(parse_expression());
        }

        return std::make_unique<PlayStatement>(std::move(music_strings), loc);
    }

    std::unique_ptr<Statement> Parser::parse_sleep_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SLEEP

        // Parse optional duration (defaults to 1 if not specified)
        std::unique_ptr<Expression> duration;
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            duration = parse_expression();
        } else {
            // Default duration of 1 second
            duration = std::make_unique<IntegerLiteral>(1, loc);
        }

        return std::make_unique<SleepStatement>(std::move(duration), loc);
    }

    std::unique_ptr<Statement> Parser::parse_kill_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume KILL

        // Parse filename (string expression)
        auto filename = parse_expression();

        return std::make_unique<KillStatement>(std::move(filename), loc);
    }

    std::unique_ptr<Statement> Parser::parse_lset_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume LSET

        // Parse destination variable
        auto destination = parse_expression();

        // Expect equals sign
        if (!match(TokenType::OP_EQUAL)) {
            error("Expected '=' after LSET destination", loc);
            return nullptr;
        }

        // Parse source expression
        auto source = parse_expression();

        return std::make_unique<LsetStatement>(std::move(destination), std::move(source), loc);
    }

    std::unique_ptr<Statement> Parser::parse_mid_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume MID
        match(TokenType::DOLLAR);
        match(TokenType::LPAREN);

        auto target = parse_expression();
        match(TokenType::COMMA);
        auto start = parse_expression();

        std::unique_ptr<Expression> length = nullptr;
        if (match(TokenType::COMMA)) {
            length = parse_expression();
        }

        match(TokenType::RPAREN);
        match(TokenType::OP_EQUAL);
        auto replacement = parse_expression();

        return std::make_unique<MidStatement>(std::move(target), std::move(start), std::move(length), std::move(replacement), loc);
    }

    std::unique_ptr<Statement> Parser::parse_rset_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RSET

        // Parse destination variable
        auto destination = parse_expression();

        // Expect equals sign
        if (!match(TokenType::OP_EQUAL)) {
            error("Expected '=' after RSET destination", loc);
            return nullptr;
        }

        // Parse source expression
        auto source = parse_expression();

        return std::make_unique<RsetStatement>(std::move(destination), std::move(source), loc);
    }

    std::unique_ptr<Statement> Parser::parse_get_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume GET

        // Parse coordinates: (x1, y1)-(x2, y2)
        match(TokenType::LPAREN);
        auto x1 = parse_expression();
        match(TokenType::COMMA);
        auto y1 = parse_expression();
        match(TokenType::RPAREN);
        match(TokenType::OP_MINUS);
        match(TokenType::LPAREN);
        auto x2 = parse_expression();
        match(TokenType::COMMA);
        auto y2 = parse_expression();
        match(TokenType::RPAREN);

        // Expect comma before array
        match(TokenType::COMMA);

        // Parse array variable
        auto array = parse_expression();

        return std::make_unique<GetStatement>(std::move(x1), std::move(y1), std::move(x2), std::move(y2), std::move(array), loc);
    }

    std::unique_ptr<Statement> Parser::parse_put_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PUT

        // Parse coordinates: (x, y)
        match(TokenType::LPAREN);
        auto x = parse_expression();
        match(TokenType::COMMA);
        auto y = parse_expression();
        match(TokenType::RPAREN);

        // Expect comma before array
        match(TokenType::COMMA);

        // Parse array variable
        auto array = parse_expression();

        return std::make_unique<PutStatement>(std::move(x), std::move(y), std::move(array), loc);
    }

    std::unique_ptr<Statement> Parser::parse_palette_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PALETTE

        // Parse attribute expression
        auto attribute = parse_expression();

        // Expect comma before color
        match(TokenType::COMMA);

        // Parse color expression
        auto color = parse_expression();

        return std::make_unique<PaletteStatement>(std::move(attribute), std::move(color), loc);
    }

    std::unique_ptr<Statement> Parser::parse_on_error_statement() {
        SourceLocation loc = current_.location;
        // ON already consumed by caller
        if (!match(TokenType::KW_ERROR)) {
            error("Expected ERROR after ON", loc);
            return nullptr;
        }

        // Check for GOTO or RESUME NEXT
        if (check(TokenType::KW_GOTO)) {
            advance(); // Consume GOTO
            std::string label;
            if (check(TokenType::IDENTIFIER)) {
                label = current_.value;
                advance();
            } else if (check(TokenType::LINE_NUMBER)) {
                label = current_.value;
                advance();
            } else if (check(TokenType::INTEGER_LITERAL)) {
                // Handle ON ERROR GOTO 0 (disable error handling)
                label = current_.value;
                advance();
            } else {
                error("Expected label, line number, or 0 after ON ERROR GOTO", loc);
                return nullptr;
            }
            return std::make_unique<OnErrorStatement>(OnErrorStatement::ErrorAction::GOTO, label, loc);
        } else if (check(TokenType::KW_RESUME)) {
            advance(); // Consume RESUME
            if (!match(TokenType::KW_NEXT)) {
                error("Expected NEXT after RESUME", loc);
                return nullptr;
            }
            return std::make_unique<OnErrorStatement>(OnErrorStatement::ErrorAction::RESUME_NEXT, "", loc);
        } else {
            error("Expected GOTO or RESUME NEXT after ON ERROR", loc);
            return nullptr;
        }
    }

    std::unique_ptr<Statement> Parser::parse_mkdir_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume MKDIR

        // Parse pathname (string expression)
        auto pathname = parse_expression();

        return std::make_unique<MkdirStatement>(std::move(pathname), loc);
    }

    std::unique_ptr<Statement> Parser::parse_rmdir_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RMDIR

        // Parse pathname (string expression)
        auto pathname = parse_expression();

        return std::make_unique<RmdirStatement>(std::move(pathname), loc);
    }

    std::unique_ptr<Statement> Parser::parse_files_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume FILES

        // Parse optional pattern (string expression)
        // If no pattern is provided, use "*.*" (all files)
        std::unique_ptr<Expression> pattern = nullptr;

        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            pattern = parse_expression();
        }

        return std::make_unique<FilesStatement>(std::move(pattern), loc);
    }

    std::unique_ptr<Statement> Parser::parse_chdir_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CHDIR

        // Parse pathname (string expression)
        auto pathname = parse_expression();

        return std::make_unique<ChdirStatement>(std::move(pathname), loc);
    }

    std::unique_ptr<Statement> Parser::parse_name_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume NAME

        // Parse old filename (string expression)
        auto old_name = parse_expression();

        // Expect AS keyword
        if (!match(TokenType::KW_AS)) {
            error("Expected AS after NAME", loc);
            return nullptr;
        }

        // Parse new filename (string expression)
        auto new_name = parse_expression();

        return std::make_unique<NameStatement>(std::move(old_name), std::move(new_name), loc);
    }

    std::unique_ptr<Statement> Parser::parse_locate_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume LOCATE

        auto stmt = std::make_unique<LocateStatement>(loc);

        // Parse optional row
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            stmt->row = parse_expression();
        }

        // Parse optional column
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->col = parse_expression();
            }
        }

        // Parse optional cursor visibility
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->c_vis = parse_expression();
            }
        }

        // Parse optional cursor start scan line
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->c_start = parse_expression();
            }
        }

        // Parse optional cursor stop scan line
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->c_stop = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_color_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume COLOR

        auto stmt = std::make_unique<ColorStatement>(loc);

        // Parse optional foreground color
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            stmt->foreground = parse_expression();
        }

        // Parse optional background color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->background = parse_expression();
            }
        }

        // Parse optional border color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->border = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_pset_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PSET

        // Parse optional STEP
        bool step = match(TokenType::KW_STEP);

        auto stmt = std::make_unique<PsetStatement>(step, loc);

        // Parse coordinates - can be with or without parentheses
        if (match(TokenType::LPAREN)) {
            // Parse x coordinate
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }

            // Expect closing parenthesis
            if (!match(TokenType::RPAREN)) {
                error_at_current("Expected ')' after coordinates");
            }
        } else {
            // Parse x coordinate without parentheses
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }
        }

        // Parse optional color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->color = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_preset_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PRESET

        // Parse optional STEP
        bool step = match(TokenType::KW_STEP);

        auto stmt = std::make_unique<PresetStatement>(step, loc);

        // Parse coordinates - can be with or without parentheses
        if (match(TokenType::LPAREN)) {
            // Parse x coordinate
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }

            // Expect closing parenthesis
            if (!match(TokenType::RPAREN)) {
                error_at_current("Expected ')' after coordinates");
            }
        } else {
            // Parse x coordinate without parentheses
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }
        }

        // Parse optional color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->color = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_line_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume LINE

        // Parse optional STEP for first point
        bool step1 = match(TokenType::KW_STEP);

        auto stmt = std::make_unique<LineStatement>(step1, loc);

        // Parse first point (x1, y1)
        if (match(TokenType::LPAREN)) {
            // Parse x1
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x1 = parse_expression();
            }

            // Parse y1
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y1 = parse_expression();
                }
            }

            consume(TokenType::RPAREN, "Expected ')' after first point coordinates");
        } else {
            // Parse x1 without parentheses
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x1 = parse_expression();
            }

            // Parse y1
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y1 = parse_expression();
                }
            }
        }

        // Parse dash between points
        if (match(TokenType::OP_MINUS)) {
            // Parse optional STEP for second point
            stmt->step2 = match(TokenType::KW_STEP);

            // Parse second point (x2, y2)
            if (match(TokenType::LPAREN)) {
                // Parse x2
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->x2 = parse_expression();
                }

                // Parse y2
                if (match(TokenType::COMMA)) {
                    if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                        stmt->y2 = parse_expression();
                    }
                }

                consume(TokenType::RPAREN, "Expected ')' after second point coordinates");
            } else {
                // Parse x2 without parentheses
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->x2 = parse_expression();
                }

                // Parse y2
                if (match(TokenType::COMMA)) {
                    if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                        stmt->y2 = parse_expression();
                    }
                }
            }
        }

        // Parse optional color
        if (match(TokenType::COMMA)) {
            // Check for B/BF (box options)
            if (check(TokenType::IDENTIFIER)) {
                std::string ident = current_.value;
                std::transform(ident.begin(), ident.end(), ident.begin(), ::toupper);
                if (ident == "B") {
                    stmt->fill_mode = 1; // Box
                    advance();
                } else if (ident == "BF") {
                    stmt->fill_mode = 2; // Box filled
                    advance();
                } else {
                    // It's a color expression
                    stmt->color = parse_expression();
                }
            } else {
                // Parse color expression
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->color = parse_expression();
                }
            }

            // Parse optional B/BF after color
            if (match(TokenType::COMMA)) {
                if (check(TokenType::IDENTIFIER)) {
                    std::string ident = current_.value;
                    std::transform(ident.begin(), ident.end(), ident.begin(), ::toupper);
                    if (ident == "B") {
                        stmt->fill_mode = 1; // Box
                        advance();
                    } else if (ident == "BF") {
                        stmt->fill_mode = 2; // Box filled
                        advance();
                    }
                }
            }

            // Parse optional style
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->style = parse_expression();
                }
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_circle_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CIRCLE

        // Parse optional STEP
        bool step = match(TokenType::KW_STEP);

        auto stmt = std::make_unique<CircleStatement>(step, loc);

        // Parse center coordinates (x, y)
        if (match(TokenType::LPAREN)) {
            // Parse x coordinate
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }

            consume(TokenType::RPAREN, "Expected ')' after center coordinates");
        } else {
            // Parse x coordinate without parentheses
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }
        }

        // Parse radius (required)
        consume(TokenType::COMMA, "Expected ',' after center coordinates");
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            stmt->radius = parse_expression();
        }

        // Parse optional color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->color = parse_expression();
            }
        }

        // Parse optional start_angle
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->start_angle = parse_expression();
            }
        }

        // Parse optional end_angle
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->end_angle = parse_expression();
            }
        }

        // Parse optional aspect
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->aspect = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_paint_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PAINT

        // Parse optional STEP
        bool step = match(TokenType::KW_STEP);

        auto stmt = std::make_unique<PaintStatement>(step, loc);

        // Parse coordinates (x, y)
        if (match(TokenType::LPAREN)) {
            // Parse x coordinate
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }

            consume(TokenType::RPAREN, "Expected ')' after coordinates");
        } else {
            // Parse x coordinate without parentheses
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->x = parse_expression();
            }

            // Parse y coordinate
            if (match(TokenType::COMMA)) {
                if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                    stmt->y = parse_expression();
                }
            }
        }

        // Parse paint color (required)
        consume(TokenType::COMMA, "Expected ',' after coordinates");
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            stmt->paint_color = parse_expression();

            // Check if paint_color is a string literal
            if (dynamic_cast<StringLiteral *>(stmt->paint_color.get()) != nullptr) {
                stmt->is_string_pattern = true;
            }
        }

        // Parse optional border color
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->border_color = parse_expression();
            }
        }

        // Parse optional background (string)
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->background = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_screen_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SCREEN

        auto stmt = std::make_unique<ScreenStatement>(loc);

        // Parse mode (required)
        stmt->mode = parse_expression();

        // Parse optional colorswitch
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->colorswitch = parse_expression();
            }
        }

        // Parse optional apage
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->apage = parse_expression();
            }
        }

        // Parse optional vpage
        if (match(TokenType::COMMA)) {
            if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
                stmt->vpage = parse_expression();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_swap_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SWAP

        auto stmt = std::make_unique<SwapStatement>(loc);

        // Parse first variable (required)
        stmt->left = parse_expression();

        // Parse comma separator
        consume(TokenType::COMMA, "Expected ',' after first variable in SWAP statement");

        // Parse second variable (required)
        stmt->right = parse_expression();

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_open_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume OPEN

        auto stmt = std::make_unique<OpenStatement>(loc);

        // Check if this is legacy syntax (mode, #file_number, "filename")
        // or modern syntax ("filename" FOR mode AS #file_number)
        // Modern syntax: OPEN "filename" FOR mode AS #file_number
        // Legacy syntax: OPEN mode, #file_number, "filename"

        // Parse the first token (could be filename for modern, or mode for legacy)
        if (check(TokenType::STRING_LITERAL) || check(TokenType::IDENTIFIER)) {
            // Save the first expression
            auto first_expr = parse_expression();

            // Check if next token is FOR (modern syntax) or COMMA (legacy syntax)
            if (check(TokenType::KW_FOR)) {
                // Modern syntax: OPEN "filename" FOR mode AS #file_number
                stmt->filename = std::move(first_expr);

                // Parse FOR clause
                if (match(TokenType::KW_FOR)) {
                    if (check(TokenType::IDENTIFIER)) {
                        stmt->mode = parse_identifier();
                    } else {
                        error_at_current("Expected mode after FOR (INPUT, OUTPUT, APPEND, "
                                         "RANDOM, BINARY)");
                    }
                }

                // Parse AS clause
                if (match(TokenType::KW_AS)) {
                    // Parse #file_number
                    if (match(TokenType::HASH)) {
                        stmt->file_number = parse_expression();
                    } else {
                        error_at_current("Expected '#' after AS");
                    }
                }

                // Parse optional ACCESS clause
                if (match(TokenType::KW_ACCESS)) {
                    if (check(TokenType::IDENTIFIER)) {
                        stmt->access = parse_identifier();
                    } else {
                        error_at_current("Expected access mode after ACCESS (READ, WRITE, READ WRITE)");
                    }
                }

                // Parse optional LOCK clause
                if (match(TokenType::KW_LOCK)) {
                    if (check(TokenType::IDENTIFIER)) {
                        stmt->lock = parse_identifier();
                    } else if (check(TokenType::KW_SHARED)) {
                        advance();
                        stmt->lock = "SHARED";
                    } else {
                        error_at_current("Expected lock mode after LOCK (READ, WRITE, SHARED)");
                    }
                }

                // Parse optional LEN clause (for RANDOM mode)
                if (match(TokenType::KW_LEN)) {
                    if (match(TokenType::OP_ASSIGN)) {
                        stmt->reclen = parse_expression();
                    } else {
                        error_at_current("Expected '=' after LEN");
                    }
                }
            } else if (check(TokenType::COMMA)) {
                // Legacy syntax: OPEN mode, #file_number, "filename"
                // The first expression was the mode - extract it
                // Since we already consumed it as an expression, we need to extract the
                // value For simplicity, we'll re-parse the mode as a string Reset
                // position to re-parse (this is a bit hacky but works) Actually, let's
                // just use the value directly if it's a string literal
                if (first_expr->get_type() == BasicType::STRING) {
                    auto *str_lit = static_cast<StringLiteral *>(first_expr.get());
                    stmt->mode = str_lit->value;
                } else {
                    // It's a variable or identifier - use the name
                    if (auto *var = dynamic_cast<Variable *>(first_expr.get())) {
                        stmt->mode = var->name;
                    } else {
                        error_at_current("Expected mode in OPEN statement");
                    }
                }

                consume(TokenType::COMMA, "Expected ',' after mode");

                // Parse #file_number
                if (match(TokenType::HASH)) {
                    stmt->file_number = parse_expression();
                } else {
                    error_at_current("Expected '#' after comma");
                }

                consume(TokenType::COMMA, "Expected ',' after file number");

                // Parse filename
                stmt->filename = parse_expression();
            } else {
                // Invalid syntax - neither modern nor legacy
                error_at_current("Expected FOR or ',' after first argument in OPEN statement");
            }
        } else {
            error_at_current("Expected filename or mode in OPEN statement");
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_close_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CLOSE

        auto stmt = std::make_unique<CloseStatement>(loc);

        // Parse file number(s)
        // CLOSE can close multiple files: CLOSE #1, #2, #3
        // Or close all files: CLOSE (no arguments)
        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            do {
                // Parse #file_number
                if (match(TokenType::HASH)) {
                    stmt->file_numbers.push_back(parse_expression());
                } else {
                    // File number without # (less common but valid)
                    stmt->file_numbers.push_back(parse_expression());
                }

                // Check for more file numbers
                if (!match(TokenType::COMMA)) {
                    break;
                }
            } while (!is_end_of_statement() && !check(TokenType::END_OF_FILE));
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_seek_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SEEK

        // Parse #file_number
        std::unique_ptr<Expression> file_number;
        if (match(TokenType::HASH)) {
            file_number = parse_expression();
        } else {
            file_number = parse_expression();
        }

        // Parse comma
        consume(TokenType::COMMA, "Expected ',' after file number in SEEK statement");

        // Parse position
        auto position = parse_expression();

        return std::make_unique<SeekStatement>(std::move(file_number), std::move(position), loc);
    }

    std::unique_ptr<Statement> Parser::parse_input_statement() {
        SourceLocation loc = current_.location;
        bool line_input = match(TokenType::KW_LINE_INPUT);
        if (!line_input) {
            advance(); // Consume INPUT
        }

        std::string prompt;

        // Parse prompt string
        if (check(TokenType::STRING_LITERAL)) {
            prompt = current_.value;
            advance();
            if (match(TokenType::SEMICOLON)) {
                // Prompt followed by semicolon - add "? "
            } else if (match(TokenType::COMMA)) {
                // Prompt followed by comma - suppress "? "
            }
        }

        // LINE INPUT: single variable, not a list
        if (line_input) {
            std::string var_name = parse_identifier();
            return std::make_unique<LineInputStatement>(prompt, var_name, loc);
        }

        // Regular INPUT: variable list
        auto stmt = std::make_unique<InputStatement>(prompt, loc);

        // Parse variable list
        int iteration = 0;
        do {
            iteration++;
            if (iteration > 1000) {
                error("INPUT variable list parsing exceeded maximum iterations", current_.location);
                break;
            }

            std::string var_name = parse_identifier();
            stmt->variables.push_back(var_name);
        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_if_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume IF

        auto condition = parse_expression();

        consume(TokenType::KW_THEN, "Expected THEN after IF condition");

        auto stmt = std::make_unique<IfStatement>(std::move(condition), loc);

        // Check if this is a single-line IF (THEN followed by statement on same line)
        // A single-line IF has no newline immediately after THEN
        if (check(TokenType::NEWLINE)) {
            // Multi-line IF block
            advance(); // Consume the newline

            // Parse THEN block using statement sequence
            std::vector<TokenType> stop_tokens = {TokenType::KW_ELSE, TokenType::KW_ELSEIF, TokenType::KW_END_IF};
            auto then_statements = parse_statement_sequence(stop_tokens, true);
            for (auto &s : then_statements) {
                stmt->then_block.push_back(std::move(s));
            }

            // Parse ELSEIF blocks
            while (match(TokenType::KW_ELSEIF)) {
                IfStatement::ElseIfClause elseif;
                elseif.condition = parse_expression();
                consume(TokenType::KW_THEN, "Expected THEN after ELSEIF condition");

                // Parse ELSEIF block using statement sequence
                auto elseif_statements = parse_statement_sequence(stop_tokens, true);
                for (auto &s : elseif_statements) {
                    elseif.statements.push_back(std::move(s));
                }

                stmt->elseif_blocks.push_back(std::move(elseif));
            }

            // Parse ELSE block
            if (match(TokenType::KW_ELSE)) {
                std::vector<TokenType> else_stop_tokens = {TokenType::KW_END_IF};
                auto else_statements = parse_statement_sequence(else_stop_tokens, true);
                for (auto &s : else_statements) {
                    stmt->else_block.push_back(std::move(s));
                }
            }

            consume(TokenType::KW_END_IF, "Expected END IF");
        } else {
            // Single-line IF: rest of line is the statement
            auto then_stmt = parse_statement();
            if (then_stmt) {
                stmt->then_block.push_back(std::move(then_stmt));
            }

            // Check for ELSE on same line
            if (match(TokenType::KW_ELSE)) {
                auto else_stmt = parse_statement();
                if (else_stmt) {
                    stmt->else_block.push_back(std::move(else_stmt));
                }
            }

            // Consume the newline at end of single-line IF
            if (check(TokenType::NEWLINE)) {
                advance();
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_for_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume FOR

        std::string loop_var = parse_identifier();
        auto stmt = std::make_unique<ForStatement>(loop_var, loc);

        consume(TokenType::OP_ASSIGN, "Expected '=' after FOR variable");
        stmt->start = parse_expression();

        consume(TokenType::KW_TO, "Expected TO in FOR statement");
        stmt->end = parse_expression();

        // Optional STEP
        if (match(TokenType::KW_STEP)) {
            stmt->step = parse_expression();
        } else {
            // Default step is 1
            stmt->step = std::make_unique<IntegerLiteral>(1, loc);
        }

        // Parse loop body using statement sequence
        std::vector<TokenType> stop_tokens = {TokenType::KW_NEXT};
        auto body_statements = parse_statement_sequence(stop_tokens, true);
        for (auto &s : body_statements) {
            stmt->body.push_back(std::move(s));
        }

        consume(TokenType::KW_NEXT, "Expected NEXT");

        // Optional variable name after NEXT
        if (check(TokenType::IDENTIFIER)) {
            std::string next_var = parse_identifier();
            if (next_var != loop_var) {
                error("NEXT variable mismatch", current_.location);
            }
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_do_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume DO

        auto stmt = std::make_unique<DoStatement>(DoStatement::Type::LOOP_FOREVER, loc);

        // Check for DO WHILE or DO UNTIL
        if (match(TokenType::KW_WHILE)) {
            stmt->type = DoStatement::Type::DO_WHILE;
            stmt->condition = parse_expression();
        } else if (match(TokenType::KW_UNTIL)) {
            stmt->type = DoStatement::Type::DO_UNTIL;
            stmt->condition = parse_expression();
        }

        // Parse loop body using statement sequence
        std::vector<TokenType> stop_tokens = {TokenType::KW_LOOP};
        auto body_statements = parse_statement_sequence(stop_tokens, true);
        for (auto &s : body_statements) {
            stmt->body.push_back(std::move(s));
        }

        consume(TokenType::KW_LOOP, "Expected LOOP");

        // Check for LOOP WHILE or LOOP UNTIL
        if (match(TokenType::KW_WHILE)) {
            if (stmt->type != DoStatement::Type::LOOP_FOREVER) {
                error("Cannot have both DO and LOOP conditions", loc);
            }
            stmt->type = DoStatement::Type::LOOP_WHILE;
            stmt->condition = parse_expression();
        } else if (match(TokenType::KW_UNTIL)) {
            if (stmt->type != DoStatement::Type::LOOP_FOREVER) {
                error("Cannot have both DO and LOOP conditions", loc);
            }
            stmt->type = DoStatement::Type::LOOP_UNTIL;
            stmt->condition = parse_expression();
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_while_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume WHILE

        auto condition = parse_expression();
        auto stmt = std::make_unique<WhileStatement>(std::move(condition), loc);

        // Parse loop body using statement sequence
        std::vector<TokenType> stop_tokens = {TokenType::KW_WEND};
        auto body_statements = parse_statement_sequence(stop_tokens, true);
        for (auto &s : body_statements) {
            stmt->body.push_back(std::move(s));
        }

        consume(TokenType::KW_WEND, "Expected WEND");

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_select_case_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SELECT

        consume(TokenType::KW_CASE, "Expected CASE after SELECT");

        auto test_expr = parse_expression();
        auto stmt = std::make_unique<SelectCaseStatement>(std::move(test_expr), loc);

        // Consume newline after SELECT CASE expression
        if (check(TokenType::NEWLINE)) {
            advance();
        }

        // Stop tokens for CASE body parsing
        std::vector<TokenType> case_stop_tokens = {TokenType::KW_CASE, TokenType::KW_END_SELECT, TokenType::END_OF_FILE};

        // Parse CASE clauses
        // Legacy qbc approach: consume all NEWLINEs before checking for CASE
        while (!check(TokenType::KW_END_SELECT) && !check(TokenType::END_OF_FILE)) {
            // Consume all NEWLINE tokens before checking for CASE
            while (check(TokenType::NEWLINE)) {
                advance();
            }

            if (!check(TokenType::KW_CASE)) {
                // Unexpected token inside SELECT CASE
                error("Expected CASE or END SELECT inside SELECT CASE block", current_.location);
                break;
            }
            advance(); // Consume CASE

            SelectCaseStatement::CaseClause clause;

            // Check for CASE ELSE
            if (check(TokenType::KW_ELSE)) {
                advance();
                // Parse CASE ELSE block
                auto else_statements = parse_statement_sequence(case_stop_tokens, true);
                stmt->case_else = std::move(else_statements);
                break;
            }

            // Parse condition(s)
            do {
                clause.conditions.push_back(parse_expression());
            } while (match(TokenType::COMMA));

            // Parse statements for this case
            // Stop tokens: KW_CASE (next clause), KW_END_SELECT
            // Note: We don't consume newline here - the outer loop handles it
            std::vector<TokenType> stop_tokens = {TokenType::KW_CASE, TokenType::KW_END_SELECT, TokenType::END_OF_FILE};
            auto case_stmts = parse_statement_sequence(stop_tokens, true);
            clause.statements = std::move(case_stmts);

            stmt->cases.push_back(std::move(clause));
        }

        consume(TokenType::KW_END_SELECT, "Expected END SELECT");

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_goto_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume GOTO

        if (check(TokenType::INTEGER_LITERAL) || check(TokenType::LINE_NUMBER)) {
            int line_num = std::stoi(current_.value);
            advance();
            return std::make_unique<GotoStatement>(line_num, loc);
        } else if (check(TokenType::IDENTIFIER)) {
            std::string label = parse_identifier();
            return std::make_unique<GotoStatement>(label, loc);
        } else {
            error_at_current("Expected line number or label after GOTO");
            return nullptr;
        }
    }

    std::unique_ptr<Statement> Parser::parse_gosub_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume GOSUB

        if (check(TokenType::INTEGER_LITERAL) || check(TokenType::LINE_NUMBER)) {
            int line_num = std::stoi(current_.value);
            advance();
            return std::make_unique<GosubStatement>(line_num, loc);
        } else if (check(TokenType::IDENTIFIER)) {
            std::string label = parse_identifier();
            return std::make_unique<GosubStatement>(label, loc);
        } else {
            error_at_current("Expected line number or label after GOSUB");
            return nullptr;
        }
    }

    std::unique_ptr<Statement> Parser::parse_on_goto_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume ON

        // Parse expression (index into line number list)
        auto expr = parse_expression();
        if (!expr) {
            return nullptr;
        }

        // Check for GOTO or GOSUB
        bool is_gosub = false;
        if (check(TokenType::KW_GOSUB)) {
            is_gosub = true;
            advance(); // Consume GOSUB
        } else {
            consume(TokenType::KW_GOTO, "Expected GOTO or GOSUB after ON expression");
        }

        // Parse line numbers or labels
        std::vector<int> line_numbers;
        std::vector<std::string> labels;
        do {
            if (check(TokenType::INTEGER_LITERAL) || check(TokenType::LINE_NUMBER)) {
                int line_num = std::stoi(current_.value);
                line_numbers.push_back(line_num);
                labels.push_back("");  // Empty string for line numbers
                advance();
            } else if (check(TokenType::IDENTIFIER)) {
                std::string label = parse_identifier();
                labels.push_back(label);
                line_numbers.push_back(0);  // 0 for labels
            } else {
                error_at_current("Expected line number or label in ON GOTO list");
                return nullptr;
            }

            if (check(TokenType::COMMA)) {
                advance();
            }
        } while (!is_end_of_statement() && !check(TokenType::END_OF_FILE));

        if (line_numbers.empty() && labels.empty()) {
            error_at_current("ON GOTO/GOSUB requires at least one target");
            return nullptr;
        }

        return std::make_unique<OnGotoStatement>(std::move(expr), line_numbers, labels, is_gosub, loc);
    }

    std::unique_ptr<Statement> Parser::parse_return_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RETURN

        // Check for optional line number or label
        int target_line = 0;
        std::string target_label;
        bool has_target = false;
        
        if (check(TokenType::INTEGER_LITERAL) || check(TokenType::LINE_NUMBER)) {
            target_line = std::stoi(current_.value);
            advance();
            has_target = true;
        } else if (check(TokenType::IDENTIFIER)) {
            target_label = parse_identifier();
            has_target = true;
        }

        return std::make_unique<ReturnStatement>(target_line, target_label, has_target, loc);
    }

    std::unique_ptr<Statement> Parser::parse_resume_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RESUME

        // Check for RESUME NEXT
        if (match(TokenType::KW_NEXT)) {
            return std::make_unique<ResumeStatement>(ResumeStatement::RESUME_NEXT, loc);
        }
        
        // Check for RESUME 0 or just RESUME
        if (check(TokenType::INTEGER_LITERAL) || check(TokenType::LINE_NUMBER)) {
            int line_num = std::stoi(current_.value);
            advance();
            if (line_num == 0) {
                return std::make_unique<ResumeStatement>(ResumeStatement::RESUME_0, loc);
            } else {
                return std::make_unique<ResumeStatement>(line_num, loc);
            }
        } else if (check(TokenType::IDENTIFIER)) {
            std::string label = parse_identifier();
            return std::make_unique<ResumeStatement>(label, loc);
        }
        
        // Just RESUME without argument is RESUME 0
        return std::make_unique<ResumeStatement>(ResumeStatement::RESUME_0, loc);
    }

    std::unique_ptr<Statement> Parser::parse_chain_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CHAIN

        // Parse program name (string expression)
        auto program_name = parse_expression();
        if (!program_name) {
            return nullptr;
        }

        return std::make_unique<ChainStatement>(std::move(program_name), loc);
    }

    std::unique_ptr<Statement> Parser::parse_run_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RUN

        // Parse program name (string expression)
        auto program_name = parse_expression();
        if (!program_name) {
            return nullptr;
        }

        return std::make_unique<RunStatement>(std::move(program_name), loc);
    }

    std::unique_ptr<Statement> Parser::parse_exit_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume EXIT

        ExitStatement::ExitType exit_type;

        if (match(TokenType::KW_FOR)) {
            exit_type = ExitStatement::ExitType::FOR;
        } else if (match(TokenType::KW_DO)) {
            exit_type = ExitStatement::ExitType::DO;
        } else if (match(TokenType::KW_WHILE)) {
            exit_type = ExitStatement::ExitType::WHILE;
        } else if (match(TokenType::KW_FUNCTION)) {
            exit_type = ExitStatement::ExitType::FUNCTION;
        } else if (match(TokenType::KW_SUB)) {
            exit_type = ExitStatement::ExitType::SUB;
        } else {
            error_at_current("Expected FOR, DO, WHILE, FUNCTION, or SUB after EXIT");
            return nullptr;
        }

        return std::make_unique<ExitStatement>(exit_type, loc);
    }

    std::unique_ptr<Statement> Parser::parse_end_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume END
        return std::make_unique<EndStatement>(loc);
    }

    std::unique_ptr<Statement> Parser::parse_stop_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume STOP
        return std::make_unique<StopStatement>(loc);
    }

    std::unique_ptr<Statement> Parser::parse_system_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SYSTEM

        // Parse optional exit code (defaults to 0 if not specified)
        std::unique_ptr<Expression> exit_code = nullptr;

        if (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            exit_code = parse_expression();
        }

        return std::make_unique<SystemStatement>(std::move(exit_code), loc);
    }

    std::unique_ptr<Statement> Parser::parse_shell_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume SHELL

        // Parse shell command (string expression)
        auto command = parse_expression();

        return std::make_unique<ShellStatement>(std::move(command), loc);
    }

    std::unique_ptr<Statement> Parser::parse_pcopy_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume PCOPY

        // Parse source page
        auto source_page = parse_expression();

        // Expect comma
        consume(TokenType::COMMA, "Expected comma after source page in PCOPY");

        // Parse destination page
        auto dest_page = parse_expression();

        return std::make_unique<PCopyStatement>(std::move(source_page), std::move(dest_page), loc);
    }

    std::unique_ptr<Statement> Parser::parse_error_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume ERROR

        // Parse error code (numeric expression)
        auto error_code = parse_expression();

        return std::make_unique<ErrorStatement>(std::move(error_code), loc);
    }

    std::unique_ptr<Statement> Parser::parse_expression_statement() {
        SourceLocation loc = current_.location;
        auto expr = parse_expression();
        if (!expr) {
            return nullptr;
        }
        return std::make_unique<ExpressionStatement>(std::move(expr), loc);
    }

    std::unique_ptr<Statement> Parser::parse_call_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume CALL

        std::string sub_name = parse_identifier();
        auto stmt = std::make_unique<CallStatement>(sub_name, loc);

        // Parse arguments
        if (match(TokenType::LPAREN)) {
            stmt->arguments = parse_argument_list();
            consume(TokenType::RPAREN, "Expected ')' after argument list");
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_label() {
        // This is handled in parse_statement for line numbers and named labels
        return nullptr;
    }

    std::unique_ptr<Statement> Parser::parse_label_statement() {
        SourceLocation loc = current_.location;
        std::string label_name = current_.value;
        advance(); // Consume LABEL token (includes colon)

        // Strip the colon from the label name
        if (!label_name.empty() && label_name.back() == ':') {
            label_name.pop_back();
        }

        // Register the label in the symbol table
        symbol_table_.add_label(label_name, 0, loc);

        // Create a Label statement
        return std::make_unique<Label>(label_name, loc);
    }

    std::unique_ptr<Statement> Parser::parse_data_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume DATA

        auto stmt = std::make_unique<DataStatement>(loc);

        do {
            if (check(TokenType::STRING_LITERAL)) {
                stmt->values.push_back(current_.value);
                advance();
            } else if (check(TokenType::INTEGER_LITERAL) || check(TokenType::FLOAT_LITERAL)) {
                stmt->values.push_back(current_.value);
                advance();
            } else {
                error_at_current("Expected constant in DATA statement");
                break;
            }
        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_read_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume READ

        auto stmt = std::make_unique<ReadStatement>(loc);

        do {
            std::string var_name = parse_identifier();
            stmt->variables.push_back(var_name);
        } while (match(TokenType::COMMA));

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_restore_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume RESTORE

        auto stmt = std::make_unique<RestoreStatement>(loc);

        // Optionally parse an identifier or line number as a label
        if (check(TokenType::IDENTIFIER)) {
            stmt->label = parse_identifier();
        } else if (check(TokenType::LINE_NUMBER)) {
            stmt->label = current_.value;
            advance();
        }

        return stmt;
    }

    std::unique_ptr<Statement> Parser::parse_deftype_statement(BasicType type) {
        SourceLocation loc = current_.location;
        advance(); // Consume DEFINT/DEFSNG/DEFDBL/DEFSTR

        // Parse letter range (e.g., A-C or X)
        std::string letter_range;
        if (check(TokenType::IDENTIFIER)) {
            letter_range = current_.value;
            advance();

            // Check for range (e.g., A-C)
            if (match(TokenType::OP_MINUS)) {
                letter_range += "-";
                if (check(TokenType::IDENTIFIER)) {
                    letter_range += current_.value;
                    advance();
                }
            }
        }

        // Populate deftype_map_
        if (!letter_range.empty()) {
            size_t dash_pos = letter_range.find('-');
            if (dash_pos != std::string::npos && dash_pos < letter_range.length() - 1) {
                char start = toupper(letter_range[0]);
                char end = toupper(letter_range[dash_pos + 1]);
                if (start >= 'A' && start <= 'Z' && end >= 'A' && end <= 'Z' && start <= end) {
                    for (char c = start; c <= end; c++) {
                        deftype_map_[c] = type;
                    }
                }
            } else if (letter_range.length() == 1) {
                char letter = toupper(letter_range[0]);
                if (letter >= 'A' && letter <= 'Z') {
                    deftype_map_[letter] = type;
                }
            }
        }

        return std::make_unique<DefTypeStatement>(type, letter_range, loc);
    }

    std::unique_ptr<Statement> Parser::parse_option_base_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume OPTION

        // Expect BASE as identifier
        if (!check(TokenType::IDENTIFIER) || current_.value != "BASE") {
            error("Expected BASE after OPTION", loc);
            return nullptr;
        }
        advance(); // Consume BASE

        // Parse base value (0 or 1)
        int base = 0; // Default to 0
        if (check(TokenType::INTEGER_LITERAL)) {
            base = std::stoi(current_.value);
            advance();

            // Validate base value
            if (base != 0 && base != 1) {
                error("OPTION BASE must be 0 or 1", loc);
                return nullptr;
            }
        } else {
            error("Expected 0 or 1 after OPTION BASE", loc);
            return nullptr;
        }

        return std::make_unique<OptionBaseStatement>(base, loc);
    }

    std::unique_ptr<Statement> Parser::parse_environ_statement() {
        SourceLocation loc = current_.location;
        advance(); // Consume ENVIRON

        // Parse environment string expression
        auto env_expr = parse_expression();
        if (!env_expr) {
            error("Expected string expression after ENVIRON", loc);
            return nullptr;
        }

        // For now, we'll evaluate the string expression at compile time if it's a string literal
        // Full implementation would handle any string expression
        std::string env_string;
        if (auto *str_lit = dynamic_cast<StringLiteral*>(env_expr.get())) {
            env_string = str_lit->value;
        } else {
            error("ENVIRON requires a string literal", loc);
            return nullptr;
        }

        return std::make_unique<EnvironStatement>(env_string, loc);
    }

    // ============================================================================
    // Expression Parsing (Recursive Descent with Precedence)
    // ============================================================================

    std::unique_ptr<Expression> Parser::parse_expression() {
        return parse_logical_or();
    }

    std::unique_ptr<Expression> Parser::parse_logical_or() {
        auto left = parse_logical_and();

        int iteration = 0;
        while (true) {
            iteration++;
            if (iteration > 100) {
                error("Logical OR parsing exceeded maximum iterations", current_.location);
                break;
            }

            BinaryOp::Op op;
            SourceLocation loc;

            if (check(TokenType::KW_OR)) {
                op = BinaryOp::Op::OR;
                loc = current_.location;
                advance();
            } else if (check(TokenType::KW_XOR)) {
                op = BinaryOp::Op::XOR;
                loc = current_.location;
                advance();
            } else {
                break;
            }

            auto right = parse_logical_and();

            BasicType result_type = check_binary_op_types(op, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), op, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_logical_and() {
        auto left = parse_equality();

        int iteration = 0;
        while (check(TokenType::KW_AND)) {
            iteration++;
            if (iteration > 100) {
                error("Logical AND parsing exceeded maximum iterations", current_.location);
                break;
            }

            SourceLocation loc = current_.location;
            advance();
            auto right = parse_equality();

            BasicType result_type = check_binary_op_types(BinaryOp::Op::AND, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), BinaryOp::Op::AND, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_equality() {
        auto left = parse_comparison();

        int iteration = 0;
        while (true) {
            iteration++;
            if (iteration > 100) {
                error("Equality parsing exceeded maximum iterations", current_.location);
                break;
            }

            BinaryOp::Op op;
            SourceLocation loc;

            if (check(TokenType::OP_EQUAL)) {
                op = BinaryOp::Op::EQ;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_NOT_EQUAL)) {
                op = BinaryOp::Op::NE;
                loc = current_.location;
                advance();
            } else {
                break;
            }

            auto right = parse_comparison();

            BasicType result_type = check_binary_op_types(op, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), op, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_comparison() {
        auto left = parse_additive();

        int iteration = 0;
        while (true) {
            iteration++;
            if (iteration > 100) {
                error("Comparison parsing exceeded maximum iterations", current_.location);
                break;
            }

            BinaryOp::Op op;
            SourceLocation loc;

            if (check(TokenType::OP_LESS)) {
                op = BinaryOp::Op::LT;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_GREATER)) {
                op = BinaryOp::Op::GT;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_LESS_EQUAL)) {
                op = BinaryOp::Op::LE;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_GREATER_EQUAL)) {
                op = BinaryOp::Op::GE;
                loc = current_.location;
                advance();
            } else {
                break;
            }

            auto right = parse_additive();

            BasicType result_type = check_binary_op_types(op, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), op, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_additive() {
        auto left = parse_multiplicative();

        int iteration = 0;
        while (true) {
            iteration++;
            if (iteration > 100) {
                error("Additive parsing exceeded maximum iterations", current_.location);
                break;
            }

            BinaryOp::Op op;
            SourceLocation loc;

            if (check(TokenType::OP_PLUS)) {
                op = BinaryOp::Op::ADD;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_MINUS)) {
                op = BinaryOp::Op::SUB;
                loc = current_.location;
                advance();
            } else {
                break;
            }

            auto right = parse_multiplicative();

            BasicType result_type = check_binary_op_types(op, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), op, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_multiplicative() {
        auto left = parse_power();

        int iteration = 0;
        while (true) {
            iteration++;
            if (iteration > 100) {
                error("Multiplicative parsing exceeded maximum iterations", current_.location);
                break;
            }

            BinaryOp::Op op;
            SourceLocation loc;

            if (check(TokenType::OP_MULTIPLY)) {
                op = BinaryOp::Op::MUL;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_DIVIDE)) {
                op = BinaryOp::Op::DIV;
                loc = current_.location;
                advance();
            } else if (check(TokenType::OP_INT_DIVIDE)) {
                op = BinaryOp::Op::INT_DIV;
                loc = current_.location;
                advance();
            } else if (check(TokenType::KW_MOD)) {
                op = BinaryOp::Op::MOD;
                loc = current_.location;
                advance();
            } else {
                break;
            }

            auto right = parse_power();

            BasicType result_type = check_binary_op_types(op, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), op, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_power() {
        auto left = parse_unary();

        if (match(TokenType::OP_POWER)) {
            SourceLocation loc = current_.location;
            auto right = parse_power(); // Power is right-associative

            BasicType result_type = check_binary_op_types(BinaryOp::Op::POWER, left->get_type(), right->get_type());
            left = std::make_unique<BinaryOp>(std::move(left), BinaryOp::Op::POWER, std::move(right), result_type, loc);
        }

        return left;
    }

    std::unique_ptr<Expression> Parser::parse_unary() {
        if (check(TokenType::KW_NOT)) {
            SourceLocation loc = current_.location;
            advance();
            auto operand = parse_unary();

            BasicType result_type = check_unary_op_types(UnaryOp::Op::NOT, operand->get_type());
            return std::make_unique<UnaryOp>(std::move(operand), UnaryOp::Op::NOT, result_type, loc);
        }

        if (check(TokenType::OP_MINUS)) {
            SourceLocation loc = current_.location;
            advance();
            auto operand = parse_unary();

            BasicType result_type = check_unary_op_types(UnaryOp::Op::NEG, operand->get_type());
            return std::make_unique<UnaryOp>(std::move(operand), UnaryOp::Op::NEG, result_type, loc);
        }

        if (check(TokenType::OP_PLUS)) {
            SourceLocation loc = current_.location;
            advance();
            auto operand = parse_unary();

            BasicType result_type = check_unary_op_types(UnaryOp::Op::PLUS, operand->get_type());
            return std::make_unique<UnaryOp>(std::move(operand), UnaryOp::Op::PLUS, result_type, loc);
        }

        return parse_primary();
    }

    std::unique_ptr<Expression> Parser::parse_primary() {
        SourceLocation loc = current_.location;

        // Literals
        if (check(TokenType::INTEGER_LITERAL)) {
            std::string value = current_.value;
            advance();
            int64_t int_value = std::stoll(value);
            return std::make_unique<IntegerLiteral>(int_value, loc);
        }

        if (check(TokenType::FLOAT_LITERAL)) {
            std::string value = current_.value;
            advance();
            double float_value = std::stod(value);
            return std::make_unique<FloatLiteral>(float_value, loc);
        }

        if (check(TokenType::STRING_LITERAL)) {
            std::string value = current_.value;
            advance();
            return std::make_unique<StringLiteral>(value, loc);
        }

        // Parenthesized expression
        if (match(TokenType::LPAREN)) {
            auto expr = parse_expression();
            consume(TokenType::RPAREN, "Expected ')' after expression");
            return expr;
        }

        // Intrinsic functions (keywords that can be used as function calls in
        // expressions) These are tokenized as keywords but should be treated as
        // function names when followed by (
        if (current_.is_keyword()) {
            std::string name = current_.value;
            SourceLocation loc = current_.location;
            advance(); // Consume the keyword

            // Check if next token is LPAREN
            if (check(TokenType::LPAREN)) {
                // It's a function call
                return parse_function_call(name, loc);
            }

            // Some keywords can be used as parameterless function calls (e.g., TIMER,
            // RND, DATE$, TIME$) Treat them as function calls with no arguments
            std::string upper_name = name;
            std::transform(upper_name.begin(), upper_name.end(), upper_name.begin(), ::toupper);
            if (upper_name == "TIMER" || upper_name == "RND" || upper_name == "DATE" || upper_name == "TIME" || upper_name == "INKEY" ||
                upper_name == "CSRLIN" || upper_name == "POS" || upper_name == "FREEFILE" || upper_name == "COMMAND" ||
                upper_name == "ERR" || upper_name == "ERL") {
                // Treat as parameterless function call
                return parse_function_call(name, loc);
            }

            // If not LPAREN and not a parameterless function, we've already consumed
            // the keyword - this is an error but we'll let it fall through to the error
            // handler
        }

        // Identifier (variable, array access, function call, or member access)
        if (check(TokenType::IDENTIFIER)) {
            std::string name = current_.value;
            advance();
            BasicType type = infer_type_from_name(name);
            auto var_expr = std::make_unique<Variable>(name, type, loc);

            // Check for member access (dot notation)
            if (match(TokenType::DOT)) {
                std::string field_name = parse_identifier();
                return std::make_unique<MemberAccess>(std::move(var_expr), field_name, loc);
            }

            // Check for array access (brackets)
            if (check(TokenType::LBRACKET)) {
                return parse_array_access(name, loc);
            }

            // Check for parentheses - could be function call or array access
            if (check(TokenType::LPAREN)) {
                // In BASIC, we need to distinguish between function calls and array
                // access Check symbol table to see if it's a known function
                auto sym = symbol_table_.lookup(name);
                if (sym && sym->kind == Symbol::Kind::FUNCTION) {
                    return parse_function_call(name, loc);
                }
                // Otherwise, treat as array access
                return parse_array_access(name, loc);
            }

            // Simple variable
            return var_expr;
        }

        error_at_current("Expected expression");
        return nullptr;
    }

    std::unique_ptr<Expression> Parser::parse_function_call(const std::string &name, const SourceLocation &loc) {
        // Check if this is a parameterless function call (no LPAREN)
        std::string upper_name = name;
        std::transform(upper_name.begin(), upper_name.end(), upper_name.begin(), ::toupper);
        bool is_parameterless = (upper_name == "TIMER" || upper_name == "RND" || upper_name == "DATE" || upper_name == "TIME" || upper_name == "INKEY" ||
                                 upper_name == "CSRLIN" || upper_name == "POS" || upper_name == "FREEFILE" || upper_name == "COMMAND" || upper_name == "PLAY" ||
                                 upper_name == "ERR" || upper_name == "ERL");

        if (!is_parameterless) {
            consume(TokenType::LPAREN, "Expected '(' after function name");
        }

        BasicType return_type = BasicType::DOUBLE; // Default

        // Check for type conversion functions
        std::string function_name = name;
        if (!upper_name.empty() && upper_name.back() == '$') {
            upper_name.pop_back();
            if (upper_name == "LEFT" || upper_name == "RIGHT" || upper_name == "BIN" || upper_name == "STR" || upper_name == "CHR" || upper_name == "INKEY" ||
                upper_name == "MID" || upper_name == "INPUT" || upper_name == "ENVIRON") {
                function_name.pop_back();
            }
        }

        auto symbol = symbol_table_.lookup(name);

        if (upper_name == "CINT") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "CLNG") {
            return_type = BasicType::LONG;
        } else if (upper_name == "CSNG") {
            return_type = BasicType::SINGLE;
        } else if (upper_name == "CDBL") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "HEX") {
            return_type = BasicType::STRING;
        } else if (upper_name == "OCT") {
            return_type = BasicType::STRING;
        } else if (upper_name == "BIN") {
            return_type = BasicType::STRING;
        } else if (upper_name == "LTRIM") {
            return_type = BasicType::STRING;
        } else if (upper_name == "RTRIM") {
            return_type = BasicType::STRING;
        } else if (upper_name == "LEFT") {
            return_type = BasicType::STRING;
        } else if (upper_name == "RIGHT") {
            return_type = BasicType::STRING;
        } else if (upper_name == "PLAY") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "MID") {
            return_type = BasicType::STRING;
        } else if (upper_name == "INSTR") {
            return_type = BasicType::LONG;
        } else if (upper_name == "LEN") {
            return_type = BasicType::LONG;
        } else if (upper_name == "INKEY") {
            return_type = BasicType::STRING;
        } else if (upper_name == "INPUT") {
            return_type = BasicType::STRING;
        } else if (upper_name == "ASC") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "CHR") {
            return_type = BasicType::STRING;
        } else if (upper_name == "ATN") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "LOG") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "EXP") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "SGN") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "FIX") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "ABS") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "COS") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "TAN") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "SQR") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "CSRLIN") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "POS") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "SCREEN") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "VAL") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "TIMER") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "RND") {
            return_type = BasicType::DOUBLE;
        } else if (upper_name == "DATE") {
            return_type = BasicType::STRING;
        } else if (upper_name == "TIME") {
            return_type = BasicType::STRING;
        } else if (upper_name == "ENVIRON") {
            return_type = BasicType::STRING;
        } else if (upper_name == "SPACE") {
            return_type = BasicType::STRING;
        } else if (upper_name == "UCASE") {
            return_type = BasicType::STRING;
        } else if (upper_name == "LCASE") {
            return_type = BasicType::STRING;
        } else if (upper_name == "STR") {
            return_type = BasicType::STRING;
        } else if (upper_name == "STRING") {
            return_type = BasicType::STRING;
        } else if (upper_name == "COMMAND") {
            return_type = BasicType::STRING;
        } else if (upper_name == "LBOUND") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "UBOUND") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "POINT") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "FREEFILE") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "LOF") {
            return_type = BasicType::LONG;
        } else if (upper_name == "LOC") {
            return_type = BasicType::LONG;
        } else if (upper_name == "SEEK") {
            return_type = BasicType::LONG;
        } else if (upper_name == "EOF") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "FRE") {
            return_type = BasicType::LONG;
        } else if (upper_name == "ERR") {
            return_type = BasicType::INTEGER;
        } else if (upper_name == "ERL") {
            return_type = BasicType::LONG;
        } else {
            // Check symbol table for user-defined functions
            if (symbol && symbol->kind == Symbol::Kind::FUNCTION) {
                return_type = symbol->type;
            }
        }

        auto call = std::make_unique<FunctionCall>(function_name, return_type, loc);
        if (!is_parameterless) {
            call->arguments = parse_argument_list();
            consume(TokenType::RPAREN, "Expected ')' after function arguments");
        }
        return call;
    }

    std::unique_ptr<Expression> Parser::parse_array_access(const std::string &name, const SourceLocation &loc) {
        BasicType type = infer_type_from_name(name);
        auto access = std::make_unique<ArrayAccess>(name, type, loc);

        if (match(TokenType::LBRACKET)) {
            int iteration = 0;
            do {
                iteration++;
                if (iteration > 50) {
                    error("Array index parsing exceeded maximum iterations", current_.location);
                    break;
                }

                // Parse simple index (literal or variable) to avoid recursion
                if (check(TokenType::INTEGER_LITERAL)) {
                    std::string value = current_.value;
                    SourceLocation idx_loc = current_.location;
                    advance();
                    int64_t int_value = std::stoll(value);
                    access->indices.push_back(std::make_unique<IntegerLiteral>(int_value, idx_loc));
                } else if (check(TokenType::IDENTIFIER)) {
                    std::string var_name = current_.value;
                    SourceLocation idx_loc = current_.location;
                    advance();
                    BasicType var_type = infer_type_from_name(var_name);
                    access->indices.push_back(std::make_unique<Variable>(var_name, var_type, idx_loc));
                } else {
                    error("Expected integer literal or variable for array index", current_.location);
                    break;
                }
            } while (match(TokenType::COMMA));
            consume(TokenType::RBRACKET, "Expected ']' after array indices");
        } else if (match(TokenType::LPAREN)) {
            int iteration = 0;
            do {
                iteration++;
                if (iteration > 50) {
                    error("Array index parsing exceeded maximum iterations", current_.location);
                    break;
                }

                // Parse simple index (literal or variable) to avoid recursion
                if (check(TokenType::INTEGER_LITERAL)) {
                    std::string value = current_.value;
                    SourceLocation idx_loc = current_.location;
                    advance();
                    int64_t int_value = std::stoll(value);
                    access->indices.push_back(std::make_unique<IntegerLiteral>(int_value, idx_loc));
                } else if (check(TokenType::IDENTIFIER)) {
                    std::string var_name = current_.value;
                    SourceLocation idx_loc = current_.location;
                    advance();
                    BasicType var_type = infer_type_from_name(var_name);
                    access->indices.push_back(std::make_unique<Variable>(var_name, var_type, idx_loc));
                } else {
                    error("Expected integer literal or variable for array index", current_.location);
                    break;
                }
            } while (match(TokenType::COMMA));
            consume(TokenType::RPAREN, "Expected ')' after array indices");
        }

        return access;
    }

    // ============================================================================
    // Type Parsing
    // ============================================================================

    BasicType Parser::parse_type() {
        if (match(TokenType::KW_INTEGER) || match(TokenType::KW_INT)) {
            return BasicType::INTEGER;
        }
        if (match(TokenType::KW_LONG)) {
            return BasicType::LONG;
        }
        if (match(TokenType::KW_SINGLE)) {
            return BasicType::SINGLE;
        }
        if (match(TokenType::KW_DOUBLE)) {
            return BasicType::DOUBLE;
        }
        if (match(TokenType::KW_STRING) || match(TokenType::KW_STR)) {
            return BasicType::STRING;
        }

        error_at_current("Expected type name");
        return BasicType::UNKNOWN;
    }

    Parser::TypeResult Parser::parse_type_with_name() {
        TypeResult result;
        result.type = BasicType::UNKNOWN;
        result.user_type_name = "";
        
        if (match(TokenType::KW_INTEGER) || match(TokenType::KW_INT)) {
            result.type = BasicType::INTEGER;
        } else if (match(TokenType::KW_LONG)) {
            result.type = BasicType::LONG;
        } else if (match(TokenType::KW_SINGLE)) {
            result.type = BasicType::SINGLE;
        } else if (match(TokenType::KW_DOUBLE)) {
            result.type = BasicType::DOUBLE;
        } else if (match(TokenType::KW_STRING) || match(TokenType::KW_STR)) {
            result.type = BasicType::STRING;
        } else if (check(TokenType::IDENTIFIER)) {
            std::string type_name = parse_identifier();
            Symbol *sym = symbol_table_.lookup(type_name);
            if (sym && sym->kind == Symbol::Kind::TYPE) {
                result.type = BasicType::USER_DEFINED;
                result.user_type_name = type_name;
            } else {
                error("Unknown type: " + type_name, current_.location);
            }
        } else {
            error_at_current("Expected type name");
        }
        
        return result;
    }

    BasicType Parser::infer_type_from_name(const std::string &name) {
        if (name.empty())
            return BasicType::UNKNOWN;

        char suffix = name.back();
        switch (suffix) {
        case '%':
            return BasicType::INTEGER;
        case '&':
            return BasicType::LONG;
        case '!':
            return BasicType::SINGLE;
        case '#':
            return BasicType::DOUBLE;
        case '$':
            return BasicType::STRING;
        default: {
            // No suffix - check DEF type rules
            char first_letter = toupper(name[0]);
            auto it = deftype_map_.find(first_letter);
            if (it != deftype_map_.end()) {
                return it->second;
            }
            return BasicType::SINGLE; // Default in QB
        }
        }
    }

    // ============================================================================
    // Statement Sequence Parsing (separator_statements_and_separator equivalent)
    // ============================================================================

    std::vector<std::unique_ptr<Statement>> Parser::parse_statement_sequence(const std::vector<TokenType> &stop_tokens,
                                                                             bool /* allow_multi_line */ // Reserved for future use
    ) {
        std::vector<std::unique_ptr<Statement>> statements;

        enum { none, colon, newline } separator = none;

        // Consume initial separator if present
        if (check(TokenType::COLON)) {
            advance();
            separator = colon;
        } else if (check(TokenType::NEWLINE)) {
            advance();
            separator = newline;
        }

        while (!check(TokenType::END_OF_FILE)) {
            // Check for stop tokens BEFORE consuming separators
            bool hit_stop = false;
            for (TokenType stop : stop_tokens) {
                if (check(stop)) {
                    hit_stop = true;
                    break;
                }
            }
            if (hit_stop)
                break;

            // Consume consecutive separators
            if (check(TokenType::COLON)) {
                advance();
                separator = colon;
                continue;
            }
            if (check(TokenType::NEWLINE)) {
                advance();
                separator = newline;
                continue;
            }

            // Check if we need a separator before parsing next statement
            if (separator == none && !statements.empty()) {
                break;
            }

            // Track token position to detect if parse_statement advances
            TokenType prev_type = current_.type;

            // Parse statement
            auto stmt = parse_statement();
            if (!stmt) {
                // parse_statement returned nullptr without advancing - stop to prevent
                // infinite loop
                break;
            }

            // If parse_statement didn't advance the token, stop to prevent infinite
            // loop
            if (current_.type == prev_type) {
                break;
            }

            statements.push_back(std::move(stmt));
            separator = none; // Reset separator state
        }

        return statements;
    }

    // ============================================================================
    // Parameter and Argument Parsing
    // ============================================================================

    std::vector<std::pair<std::string, BasicType>> Parser::parse_parameter_list() {
        std::vector<std::pair<std::string, BasicType>> params;

        int iteration = 0;
        while (!check(TokenType::RPAREN) && !check(TokenType::END_OF_FILE)) {
            iteration++;
            if (iteration > 1000) {
                error("Parameter list parsing exceeded maximum iterations", current_.location);
                break;
            }

            std::string name = parse_identifier();
            BasicType type = infer_type_from_name(name);

            if (match(TokenType::KW_AS)) {
                type = parse_type();
            }

            params.push_back({name, type});

            if (!match(TokenType::COMMA))
                break;
        }

        return params;
    }

    std::vector<std::unique_ptr<Expression>> Parser::parse_argument_list() {
        std::vector<std::unique_ptr<Expression>> args;

        while (!check(TokenType::RPAREN) && !check(TokenType::END_OF_FILE)) {
            args.push_back(parse_expression());
            if (!match(TokenType::COMMA))
                break;
        }

        return args;
    }

    // ============================================================================
    // Helper Methods
    // ============================================================================

    bool Parser::is_end_of_statement() {
        // Check for EOF, colon, or newline
        return check(TokenType::END_OF_FILE) || check(TokenType::COLON) || check(TokenType::NEWLINE);
    }

    void Parser::skip_to_end_of_statement() {
        while (!is_end_of_statement() && !check(TokenType::END_OF_FILE)) {
            advance();
        }
    }

    std::string Parser::parse_identifier() {
        if (!check(TokenType::IDENTIFIER)) {
            error_at_current("Expected identifier");
            return "";
        }
        std::string name = current_.value;
        advance();
        return name;
    }

    int64_t Parser::parse_integer() {
        if (!check(TokenType::INTEGER_LITERAL)) {
            error_at_current("Expected integer literal");
            return 0;
        }
        int64_t value = std::stoll(current_.value);
        advance();
        return value;
    }

    double Parser::parse_float() {
        if (!check(TokenType::FLOAT_LITERAL) && !check(TokenType::INTEGER_LITERAL)) {
            error_at_current("Expected numeric literal");
            return 0.0;
        }
        double value = std::stod(current_.value);
        advance();
        return value;
    }

    std::string Parser::parse_string() {
        if (!check(TokenType::STRING_LITERAL)) {
            error_at_current("Expected string literal");
            return "";
        }
        std::string value = current_.value;
        advance();
        return value;
    }

    // ============================================================================
    // Type Checking Helpers
    // ============================================================================

    BasicType Parser::check_binary_op_types(BinaryOp::Op op, BasicType left, BasicType right) {
        // For now, return DOUBLE as default for numeric operations
        // A full implementation would check type compatibility
        if (left == BasicType::STRING || right == BasicType::STRING) {
            // String operations (concatenation with +)
            if (op == BinaryOp::Op::ADD)
                return BasicType::STRING;
            return BasicType::UNKNOWN;
        }

        // Numeric operations
        switch (op) {
        case BinaryOp::Op::EQ:
        case BinaryOp::Op::NE:
        case BinaryOp::Op::LT:
        case BinaryOp::Op::GT:
        case BinaryOp::Op::LE:
        case BinaryOp::Op::GE:
        case BinaryOp::Op::AND:
        case BinaryOp::Op::OR:
        case BinaryOp::Op::XOR:
            return BasicType::INTEGER; // Boolean result
        default:
            return BasicType::DOUBLE; // Numeric result
        }
    }

    BasicType Parser::check_unary_op_types(UnaryOp::Op op, BasicType operand) {
        switch (op) {
        case UnaryOp::Op::NOT:
            return BasicType::INTEGER;
        case UnaryOp::Op::NEG:
        case UnaryOp::Op::PLUS:
            return operand;
        default:
            return BasicType::UNKNOWN;
        }
    }

} // namespace compiler
