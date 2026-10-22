#ifndef QBCOMPILER_PARSER_H
#define QBCOMPILER_PARSER_H

#include "ast.h"
#include "lexer.h"
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace compiler {

    // Parser error with location information
    struct ParseError {
        std::string message;
        SourceLocation location;

        ParseError(const std::string &msg, const SourceLocation &loc) : message(msg), location(loc) {}
    };

    // Symbol entry for symbol table
    struct Symbol {
        enum class Kind { VARIABLE, ARRAY, FUNCTION, SUB, CONSTANT, TYPE, LABEL };

        std::string name;
        Kind kind;
        BasicType type;
        std::vector<BasicType> param_types; // For functions/subs
        SourceLocation location;
        bool is_defined; // For forward declarations

        Symbol() : kind(Kind::VARIABLE), type(BasicType::UNKNOWN), is_defined(false) {}

        Symbol(const std::string &n, Kind k, BasicType t, const SourceLocation &loc) : name(n), kind(k), type(t), location(loc), is_defined(false) {}
    };

    // Symbol table for scope management
    class SymbolTable {
      public:
        SymbolTable();
        ~SymbolTable() = default;

        // Enter a new scope
        void enter_scope(const std::string &scope_name = "");

        // Exit current scope
        void exit_scope();

        // Add a symbol to current scope
        bool add_symbol(const Symbol &symbol);

        // Look up a symbol (searches all scopes from innermost outward)
        Symbol *lookup(const std::string &name);

        // Look up in current scope only
        Symbol *lookup_in_current_scope(const std::string &name);

        // Add a label to current scope
        bool add_label(const std::string &label_name, int line_number, const SourceLocation &loc);

        // Get current scope depth
        int scope_depth() const {
            return scopes_.size();
        }

        // Check if we're in a function/sub
        bool in_procedure() const {
            return in_procedure_;
        }

        // Set procedure context
        void set_procedure_context(bool in_proc) {
            in_procedure_ = in_proc;
        }

      private:
        struct Scope {
            std::string name;
            std::unordered_map<std::string, Symbol> symbols;
        };

        std::vector<Scope> scopes_;
        bool in_procedure_;
    };

    // Recursive descent parser for BASIC
    class Parser {
      public:
        Parser(const std::string &source);
        ~Parser() = default;

        // Parse the entire program
        std::unique_ptr<Program> parse_program();

        // Check if parsing was successful
        bool has_errors() const {
            return !errors_.empty();
        }

        // Get all parse errors
        const std::vector<ParseError> &errors() const {
            return errors_;
        }

        // Get symbol table
        SymbolTable &symbol_table() {
            return symbol_table_;
        }

        const SymbolTable &symbol_table() const {
            return symbol_table_;
        }

      private:
        // RAII scope guard for automatic scope exit
        class ScopeGuard {
          public:
            explicit ScopeGuard(Parser &parser) : parser_(parser), active_(true) {}

            ~ScopeGuard() {
                if (active_) {
                    parser_.symbol_table_.exit_scope();
                    parser_.symbol_table_.set_procedure_context(false);
                }
            }

            // Prevent copying
            ScopeGuard(const ScopeGuard &) = delete;
            ScopeGuard &operator=(const ScopeGuard &) = delete;

            // Allow move
            ScopeGuard(ScopeGuard &&other) noexcept : parser_(other.parser_), active_(other.active_) {
                other.active_ = false;
            }

            ScopeGuard &operator=(ScopeGuard &&other) noexcept {
                if (this != &other) {
                    if (active_) {
                        parser_.symbol_table_.exit_scope();
                        parser_.symbol_table_.set_procedure_context(false);
                    }
                    parser_ = other.parser_;
                    active_ = other.active_;
                    other.active_ = false;
                }
                return *this;
            }

            void dismiss() {
                active_ = false;
            }

          private:
            Parser &parser_;
            bool active_;
        };

        Lexer lexer_;
        Token current_;
        std::vector<ParseError> errors_;
        SymbolTable symbol_table_;

        // DEF type mappings: maps first letter to default type
        std::map<char, BasicType> deftype_map_;

        // Token management
        void advance();
        void consume(TokenType type, const std::string &error_msg);
        bool match(TokenType type);
        bool check(TokenType type);

        // Error reporting
        void error(const std::string &message, const SourceLocation &loc);
        void error_at_current(const std::string &message);

        // Synchronization after error
        void synchronize();

        // Program parsing
        void parse_program_body(Program &program);

        // Statement parsing
        std::unique_ptr<Statement> parse_statement();
        std::unique_ptr<Statement> parse_statement_without_label();
        std::unique_ptr<Statement> parse_declaration();
        std::unique_ptr<Statement> parse_dim_statement();
        std::unique_ptr<Statement> parse_redim_statement();
        std::unique_ptr<Statement> parse_const_statement();
        std::unique_ptr<Statement> parse_type_definition();
        std::unique_ptr<Statement> parse_declare_statement();
        std::unique_ptr<Statement> parse_sub_definition();
        std::unique_ptr<Statement> parse_function_definition();
        std::unique_ptr<Statement> parse_assignment();
        std::unique_ptr<Statement> parse_print_statement();
        std::unique_ptr<Statement> parse_print_using_statement();
        std::unique_ptr<Statement> parse_cls_statement();
        std::unique_ptr<Statement> parse_clear_statement();
        std::unique_ptr<Statement> parse_erase_statement();
        std::unique_ptr<Statement> parse_beep_statement();
        std::unique_ptr<Statement> parse_key_statement();
        std::unique_ptr<Statement> parse_play_statement();
        std::unique_ptr<Statement> parse_sound_statement();
        std::unique_ptr<Statement> parse_noise_statement();
        std::unique_ptr<Statement> parse_sleep_statement();
        std::unique_ptr<Statement> parse_option_base_statement();
        std::unique_ptr<Statement> parse_environ_statement();
        std::unique_ptr<Statement> parse_randomize_statement();
        std::unique_ptr<Statement> parse_kill_statement();
        std::unique_ptr<Statement> parse_lset_statement();
        std::unique_ptr<Statement> parse_mid_statement();
        std::unique_ptr<Statement> parse_rset_statement();
        std::unique_ptr<Statement> parse_mkdir_statement();
        std::unique_ptr<Statement> parse_rmdir_statement();
        std::unique_ptr<Statement> parse_files_statement();
        std::unique_ptr<Statement> parse_chdir_statement();
        std::unique_ptr<Statement> parse_name_statement();
        std::unique_ptr<Statement> parse_locate_statement();
        std::unique_ptr<Statement> parse_color_statement();
        std::unique_ptr<Statement> parse_pset_statement();
        std::unique_ptr<Statement> parse_preset_statement();
        std::unique_ptr<Statement> parse_line_statement();
        std::unique_ptr<Statement> parse_circle_statement();
        std::unique_ptr<Statement> parse_paint_statement();
        std::unique_ptr<Statement> parse_screen_statement();
        std::unique_ptr<Statement> parse_get_statement();
        std::unique_ptr<Statement> parse_put_statement();
        std::unique_ptr<Statement> parse_palette_statement();
        std::unique_ptr<Statement> parse_width_statement();
        std::unique_ptr<Statement> parse_view_statement();
        std::unique_ptr<Statement> parse_view_print_statement();
        std::unique_ptr<Statement> parse_swap_statement();
        std::unique_ptr<Statement> parse_on_error_statement();
        std::unique_ptr<Statement> parse_open_statement();
        std::unique_ptr<Statement> parse_close_statement();
        std::unique_ptr<Statement> parse_seek_statement();
        std::unique_ptr<Statement> parse_input_statement();
        std::unique_ptr<Statement> parse_write_statement();
        std::unique_ptr<Statement> parse_if_statement();
        std::unique_ptr<Statement> parse_for_statement();
        std::unique_ptr<Statement> parse_do_statement();
        std::unique_ptr<Statement> parse_while_statement();
        std::unique_ptr<Statement> parse_select_case_statement();
        std::unique_ptr<Statement> parse_goto_statement();
        std::unique_ptr<Statement> parse_gosub_statement();
        std::unique_ptr<Statement> parse_return_statement();
        std::unique_ptr<Statement> parse_resume_statement();
        std::unique_ptr<Statement> parse_chain_statement();
        std::unique_ptr<Statement> parse_run_statement();
        std::unique_ptr<Statement> parse_exit_statement();
        std::unique_ptr<Statement> parse_on_goto_statement();
        std::unique_ptr<Statement> parse_end_statement();
        std::unique_ptr<Statement> parse_stop_statement();
        std::unique_ptr<Statement> parse_system_statement();
        std::unique_ptr<Statement> parse_shell_statement();
        std::unique_ptr<Statement> parse_pcopy_statement();
        std::unique_ptr<Statement> parse_error_statement();
        std::unique_ptr<Statement> parse_expression_statement();
        std::unique_ptr<Statement> parse_call_statement();
        std::unique_ptr<Statement> parse_label();
        std::unique_ptr<Statement> parse_label_statement();
        std::unique_ptr<Statement> parse_data_statement();
        std::unique_ptr<Statement> parse_read_statement();
        std::unique_ptr<Statement> parse_restore_statement();
        std::unique_ptr<Statement> parse_deftype_statement(BasicType type);

        // Expression parsing (recursive descent with precedence)
        std::unique_ptr<Expression> parse_expression();
        std::unique_ptr<Expression> parse_assignment_expression();
        std::unique_ptr<Expression> parse_logical_or();
        std::unique_ptr<Expression> parse_logical_and();
        std::unique_ptr<Expression> parse_equality();
        std::unique_ptr<Expression> parse_comparison();
        std::unique_ptr<Expression> parse_additive();
        std::unique_ptr<Expression> parse_multiplicative();
        std::unique_ptr<Expression> parse_power();
        std::unique_ptr<Expression> parse_unary();
        std::unique_ptr<Expression> parse_primary();
        std::unique_ptr<Expression> parse_function_call(const std::string &name, const SourceLocation &loc);
        std::unique_ptr<Expression> parse_array_access(const std::string &name, const SourceLocation &loc);

        // Type parsing
        BasicType parse_type();
        BasicType infer_type_from_name(const std::string &name);
        
        // Type parsing result for user-defined types
        struct TypeResult {
            BasicType type;
            std::string user_type_name;
        };
        TypeResult parse_type_with_name();

        // Parameter parsing
        std::vector<std::pair<std::string, BasicType>> parse_parameter_list();
        std::vector<std::unique_ptr<Expression>> parse_argument_list();

        // Statement sequence parsing (separator_statements_and_separator equivalent)
        std::vector<std::unique_ptr<Statement>> parse_statement_sequence(const std::vector<TokenType> &stop_tokens, bool allow_multi_line = true);

        // Helper methods
        bool is_end_of_statement();
        void skip_to_end_of_statement();
        std::string parse_identifier();
        int64_t parse_integer();
        double parse_float();
        std::string parse_string();

        // Type checking helpers
        BasicType check_binary_op_types(BinaryOp::Op op, BasicType left, BasicType right);
        BasicType check_unary_op_types(UnaryOp::Op op, BasicType operand);
    };

} // namespace compiler

#endif // QBCOMPILER_PARSER_H
