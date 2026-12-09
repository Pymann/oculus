// The Clang side of Oculus, shared by both ways of reaching it: the JSON worker
// `oculus-clang` (oculus_clang.cpp) and the in-process shim liboculus_clang.so
// (oculus_shim.cpp, doc/inprocess_frontend.md).
//
// parse_unit() parses one translation unit with LibTooling and returns its
// RuleInformation as plain records (files, types with their sugar chain,
// declarations with position, origin and the written type specifiers).  The AST
// is gone when it returns: nothing of Clang leaves this header, ids are Oculus'
// own dense numbers.

#pragma once

#include <cctype>
#include <cstring>
#include <deque>
#include <functional>
#include <sstream>
#include <optional>
#include <unordered_map>

#include "clang/AST/ASTContext.h"
#include "clang/AST/Mangle.h"
#include "clang/AST/ParentMapContext.h"
#include "clang/AST/RecordLayout.h"
#include "clang/AST/Decl.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/AST/Type.h"
#include "clang/AST/TypeLoc.h"
#include "clang/Analysis/Analyses/ExprMutationAnalyzer.h"
#include "clang/Analysis/CFG.h"
#include "clang/Analysis/Analyses/LiveVariables.h"
#include "clang/Analysis/AnalysisDeclContext.h"
#include "clang/Basic/Builtins.h"
#include "clang/Basic/DiagnosticLex.h"
#include "clang/Basic/DiagnosticSema.h"
#include "clang/Basic/LangStandard.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Basic/Version.h"
#include "clang/Frontend/ASTUnit.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Lex/HeaderSearch.h"
#include "clang/Lex/Lexer.h"
#include "clang/Lex/MacroArgs.h"
#include "clang/Lex/MacroInfo.h"
#include "clang/Lex/PPCallbacks.h"
#include "clang/Lex/Preprocessor.h"
#include "clang/Tooling/ArgumentsAdjusters.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/Regex.h"
#include "llvm/Support/StringSaver.h"
#include "llvm/Support/raw_ostream.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>
#include <memory>
#include <string>
#include <vector>

#ifndef OCULUS_RESOURCE_DIR
#define OCULUS_RESOURCE_DIR ""
#endif

using namespace clang;

namespace oculus {


struct Pos {
    int file = -1;
    unsigned line = 0;
    unsigned column = 0;
};

struct SrcPos {
    Pos spelling;
    Pos expansion;
    bool from_macro = false;
    // the user macro whose body spells it ("" when written in the source or a
    // macro argument, or spelled in a system macro)
    std::string macro;
};

struct Origin {
    bool in_system_header = false;
    bool from_macro = false;
    bool from_macro_arg = false;
    bool implicit = false;
    bool instantiated = false;
};

struct FileRec {
    int uid = 0;
    std::string path;
    std::string kind;   // source | header | system_header
    bool is_main = false;
    // headers: protected against a second inclusion (#ifndef guard or #pragma
    // once, as Clang's multiple-include optimisation sees it), and where the
    // first token after the leading comments is
    bool include_guarded = true;
    unsigned first_line = 0;
    unsigned first_column = 0;
    // headers: the #include sits inside a declaration (an enum, an initializer, a
    // namespace): a data or X-macro file, meant to be included more than once
    bool included_in_declaration = false;
    // source files and headers: one character per physical line, as Oculus' own
    // line counting sees it: b blank, c comment only, x code only, m code and comment
    std::string line_classes;
    // source files and headers: lexical marks, "code:line:col;" each (comment_open,
    // comment_splice, trigraph, open_escape, odd_escape, digraph)
    std::string lexical_marks;
    // marks of the AST found in the body of a user macro, at their expansion:
    // "line:col:MACRO:file:line:col;" each, the last three the place in the body
    std::string macro_marks;
    // automatic fixes (src/fix) of marked findings: "code:line:col:begin_line:
    // begin_col:end_line:end_col:text;" each, keyed by the mark's place; the range
    // (end exclusive) is replaced by text, in which %, ; and line ends are written
    // as %25, %3B, %0A and %0D
    std::string fix_marks;
};

// One #define, #undef or #pragma (or _Pragma) outside system headers, in source
// order.  Recorded while the preprocessor runs; only directives of active code.
struct MacroRec {
    int uid = 0;
    std::string kind;           // define | undef | pragma | include | expansion | condition
    std::string name;           // the macro; for a pragma ""
    std::string body;           // define: replacement tokens, spaced; pragma: its text
    Pos pos;                    // the # of the directive (pragma: # or _Pragma)
    Pos name_pos;
    bool function_like = false;
    bool variadic = false;
    int param_count = 0;
    int stringize_count = 0;    // # operators (function-like macros only)
    int paste_count = 0;        // ## operators
    Pos first_operator;         // ## : its left operand; # : the # itself
    Pos second_operator;        // the second # or ## operator
    Pos stringize_paste;        // a ## right after `#param`
    bool uses_call_site = false;  // __FILE__, __LINE__, __func__ ... or a macro that does
    int line_count = 1;         // lines of the definition (backslash continuations)
    Pos splice_pos;             // define: the first backslash that continues the line
    int defined_file_uid = -1;  // undef: file of the definition it removes; -2 none in a file;
                                // include: the file included; expansion: file of the definition
    std::string scope;          // define, undef: function | class | namespace | "" (global)
    Pos argument_pos;           // expansion of a one-argument macro: where its argument is spelled (body: the tokens)
    SourceLocation loc;         // the name, while the AST is alive (not written out)
};

struct TypeRec {
    int uid = 0;
    std::string kind;
    std::string name;
    int canonical_uid = -1;
    int sugar_uid = -1;
    int decl_uid = -1;
    bool is_typedef = false;
    bool is_builtin = false;
    bool is_bool = false;
    bool is_integer = false;
    bool int_signed = false;
    int int_width = 0;
    bool plain_char = false;
    bool is_enum = false;
    bool is_record = false;
    bool is_dependent = false;
    int enum_underlying_uid = -1;
    std::string array_kind;     // "" | constant | incomplete | variable | dependent
    int array_size = -1;        // element count of a constant array
    int element_uid = -1;       // element type of an array, pointee of a pointer
    bool is_pointer = false;
};

struct DeclRec {
    int uid = 0;
    std::string kind;
    std::string name;
    SrcPos pos;
    Pos name_pos;
    Origin origin;
    Pos instantiation_pos;   // where the enclosing template was instantiated
    int type_uid = -1;
    int parent_uid = -1;
    bool is_definition = false;
    bool is_bit_field = false;
    int bit_width = -1;
    bool written_builtin = false;
    std::string sign_written;   // "" | signed | unsigned
    std::string tag;            // struct | union | class | enum, for tag declarations
    std::string storage;        // written storage class: "" | static | extern | register | auto
    bool is_inline = false;     // `inline` written
    bool is_local = false;      // declared inside a function body
    bool is_param = false;
    int param_count = -1;       // functions
    int virtual_bases = 0;      // records: base specifiers written with `virtual`
    bool is_scoped = false;     // enum class / enum struct
    bool is_fixed = false;      // enum with a written underlying type
    bool has_init = false;      // variable, enumerator or field with an initializer
    bool constant_init = false; // const variable whose initializer is a constant
    int overrides = 0;          // methods: number of overridden methods
    bool override_written = false;  // `override` or `final` written
    bool is_noreturn = false;
    bool returns_void = false;
    bool explicit_specialization = false;
    bool has_restrict = false;  // restrict anywhere in the declared type
    bool in_extern_c = false;
    bool is_main = false;
    bool is_first_decl = true;      // the first declaration of the entity in the TU
    bool virtual_written = false;   // methods: `virtual` written on this declaration
    bool template_specialization = false;  // an explicit specialisation of a function template
    bool external_linkage = false;  // functions and variables
    bool internal_linkage = false;  // functions and variables
    bool first_decl_static = false; // the first declaration of the entity says static
    bool odr_definition = false;    // a definition with external linkage that each includer repeats
    bool paren_declarator = false;  // a local `T (name);`: the name alone in parentheses, no initializer
    bool is_explicit = false;       // constructors and conversion functions: explicit (also explicit(true))
    bool is_deleted = false;        // functions: = delete
    bool is_defaulted = false;      // functions: = default (written or implied)
    int min_args = -1;              // functions: arguments a call needs (default arguments not counted)
    Pos type_pos;                   // where the written type starts (functions: the return type)
    Pos restrict_pos;               // the first restrict keyword of the declarator
    Pos declarator_pos;             // where the declarator starts: `*p` at the *, else the name
    // function definitions (not lambdas): the first token of the definition (its
    // template head, if any) and the closing brace of the body, both at the
    // expansion (a function made by a macro lies on the macro call), and the
    // preprocessing tokens of the body as written, braces included (-1 if unknown)
    Pos def_begin;
    Pos body_end;
    int body_tokens = -1;
    // parameters: written with array syntax (`int items[16]`), and the `static`
    // inside its brackets (`int items[static 16]`; invalid when there is none)
    bool array_param = false;
    Pos static_array_pos;
    bool copy_or_move = false;      // constructors: a copy or move constructor
    Pos pointer_pos;                // the * of a declarator whose written type is a pointer
    std::string ref_qualifier;      // member functions: "", "&" or "&&"
    std::string returns_kind;       // functions: "reference" or "pointer" when the return type is one
    bool is_referenced = false;     // variables and parameters: named somewhere (Clang's isReferenced)
    bool maybe_unused = false;      // [[maybe_unused]] or __attribute__((unused))
    // parameters of a definition: the name is written in the body as a token
    // (also in a macro argument, in code that #if skipped, in an inactive assert)
    bool named_in_body = false;
    // local variables: how often the name is written in the function body (the
    // declaration included), and whether it is a handler or range-for variable, a
    // structured binding or of class type (RAII objects)
    int name_count = -1;
    bool special_local = false;
    // class definitions: abstract with a public, not deleted copy assignment; a
    // one-argument constructor template and no user-declared copy constructor; a
    // one-parameter operator= template and no user-declared copy assignment
    bool abstract_public_copy = false;
    bool template_ctor_no_copy = false;
    bool template_assign_no_copy = false;
    // functions that must not throw (move members, swap, std::hash call operator)
    // and are not noexcept; destructors declared noexcept(false)
    bool may_throw = false;
    bool pure_overrides_impl = false;   // pure virtual, overriding a function that is not pure
    Pos default_arg_pos;                // overriders: a default argument the overridden function differs in
    std::string enum_value;             // enumerators: the value, decimal ("" if dependent)
    bool designated_array = false;      // variables: written `[]` size, initialised with array designators
    bool missing_base_init = false;     // user-provided constructors: a non-empty base not in the init list
    // phase 2 (doc/ir.md section 8): functions and variables with external linkage
    std::string link_name;      // the name the linker sees (C: the name or asm label, C++: mangled)
    std::string type_key;       // the canonical type, written out
    bool is_weak = false;       // weak, weakref, weak_import or alias
    bool outside_use = false;   // used, constructor, destructor, section, dllexport, retain
    bool tentative = false;     // a C tentative definition (`int x;` at file scope)
    // float_loop_counter (a floating variable declared in a for header and used as
    // its counter), exposed_data (a public or protected field of a non-trivial
    // class), vexing_function (a block-scope function declaration written `T f();`),
    // pasted_name (functions and variables whose name a macro made with ##)
    std::string shape;
    // alignment specifiers written on this declaration (alignas, _Alignas; not
    // inherited from an earlier one): how many, where the second one is, and
    // where an alignment that evaluates to zero is written
    int align_count = 0;
    Pos second_align_pos;
    Pos zero_align_pos;
    int group_uid = -1;         // a variable or field: uid of the first declarator of its declaration
    int field_index = -1;       // position in its list: field in the record,
                                // enumerator in the enum, parameter in the function
    int field_count = -1;       // records: number of fields
    std::string target;         // using directive: the nominated namespace
    bool in_instantiation = false;  // inside a template instantiation (any enclosing context)
    bool array_size_literal = false;  // declared array bound is a plain integer literal
    bool is_mutated = false;    // static local: modified, or its address escapes, in its function
    // templates (phase 2, OC-0295): "unused" or "used" for function and class
    // templates and for the member functions of class templates, by whether this
    // unit instantiates them; "" for everything else
    std::string template_state;
    // function definitions (phase 2, OC-0313, OC-0385, OC-0408, OC-0413): the flow
    // facts of worker/flow_facts.h, "" for everything else
    std::string flow;
};

// One statement or expression of a function body or initializer, outside system
// headers and outside template instantiations (the template itself is recorded).
// `kind` is Clang's class name without the namespace (GotoStmt, BinaryOperator,
// CXXReinterpretCastExpr ...), `detail` the operator, cast or label spelling.
struct NodeRec {
    int uid = 0;
    std::string kind;
    std::string detail;
    SrcPos pos;
    bool in_system_header = false;  // spelled in a system header (a system macro)
    bool from_macro = false;
    int parent_uid = -1;
    int function_uid = -1;          // the function whose body holds it
    int ref_uid = -1;               // the declaration it names (DeclRefExpr, label ...)
    int child_count = 0;
    int type_uid = -1;              // expressions: their type
    bool is_dependent = false;      // expressions: type- or value-dependent (in a template)
    int label_count = -1;           // switch: case and default labels
    int clause_count = -1;          // switch: label groups that start a clause
    // switch, if and function bodies: the preprocessor skipped code inside it
    // (#if 0, an #ifdef that is not taken).  Another configuration may compile more.
    bool has_skipped_code = false;
    std::string spelling;           // literals: the characters as written (spelling file)
    std::string role;               // then | else | body: the sub-statement of its parent
    std::string before;             // NullStmt: the character before it on its line, "" if none
    // the end of an unbraced body (role then, else, body; not a compound
    // statement) for automatic fixes: the position after its last token and its
    // `;`; 0 when begin and end are not both written in one file outside macros
    int end_line = 0;
    int end_column = 0;
    // its key token (the keyword, a binary operator, the ? of ?:) is written in a
    // macro body, not in the source or a macro argument
    bool macro_body = false;
    // sizeof and alignof of an expression: the operand has a side effect (calls
    // not counted) and is not evaluated, because its type is not variably modified
    bool side_effect = false;
    // =, compound assignment, ++ and -- of errno with a value other than 0 or one
    // saved from errno
    bool errno_write = false;
    // initializers: partial (InitListExpr of an array with fewer elements and no
    // designators, not {0}), override (a DesignatedInitExpr that initialises an
    // element again), undesignated (a positional element of a list with chained
    // designators); the argument of std::move: move_const, move_rvalue; C++:
    // null_pointer (0 or NULL used as a null pointer), null_integer (NULL used as
    // an integer), polymorphic_downcast (a cast from a polymorphic base to a
    // derived class), virtual_base_cast (the operand of a reinterpret or C-style
    // cast from a virtual base to a derived class), virtual_member_compare (== or
    // != of the address of a virtual member function with anything but a null
    // pointer constant)
    std::string shape;
    // C calls of a function with linkage (phase 2, OC-0425): "P" (a prototype is
    // visible) or "N", the line and column of the first argument, the callee's
    // type as declared here, the argument types after the default promotions;
    // separated by ';', the argument types by '|'
    std::string call_args;
};

// Diagnostics that rules report (batch 38): the consumer keeps the ones listed
// in kept_diagnostic, the tables turn them into marks at the end of the unit.
struct DiagSeen {
    unsigned id = 0;
    SourceLocation loc;
    bool atomic_void = false;   // err_atomic_specifier_bad_type on void
    bool try_scope = false;     // a jump whose notes name a try block or handler
    bool odd_name = false;      // err_pp_file_not_found of a name with ' \\ " /* or //
    bool macro_name = false;    // err_undeclared_var_use of a library name that is a macro (OC-0453)
    bool error = false;         // reported as an error (not a warning)
    SourceLocation use;         // warn_sometimes_uninit_var: the read its note names
};
inline thread_local std::vector<DiagSeen> *diag_sink = nullptr;

// The kept errors that a rule reports as a finding (batch 38).  They do not
// make the unit unclean: Clang recovers from them, and the finding says what
// is wrong.  An unterminated #if counts only when an #endif or #else without
// #if was seen too (the conditional spans files, OC-0154).
inline int rule_errors(const std::vector<DiagSeen> &seen) {
    bool orphan = false;
    for (const DiagSeen &one : seen) {
        if (one.id == diag::err_pp_endif_without_if || one.id == diag::pp_err_else_without_if || one.id == diag::pp_err_elif_without_if) orphan = true;
    }
    int count = 0;
    for (const DiagSeen &one : seen) {
        if (!one.error) continue;
        bool reported = true;
        if (one.id == diag::err_atomic_specifier_bad_type) reported = one.atomic_void;
        if (one.id == diag::err_goto_into_protected_scope || one.id == diag::err_switch_into_protected_scope) reported = one.try_scope;
        if (one.id == diag::err_pp_file_not_found) reported = one.odd_name;
        if (one.id == diag::err_undeclared_var_use) reported = one.macro_name;
        if (one.id == diag::err_pp_unterminated_conditional) reported = orphan;
        if (reported) ++count;
    }
    return count;
}

inline bool format_diagnostic(unsigned id);

// The warnings that rules read stay on whatever the project's flags say
// (batch 44): -w and -Werror are dropped, the rule warnings appended.
// Spelling correction is off so an undeclared name stays one error (OC-0453).
inline tooling::ArgumentsAdjuster rule_warning_adjuster() {
    return [](const tooling::CommandLineArguments &args, llvm::StringRef) {
        tooling::CommandLineArguments out;
        for (const std::string &arg : args) {
            llvm::StringRef flag(arg);
            if (flag == "-w" || flag == "-Werror" || flag.starts_with("-Werror=") || flag == "-pedantic-errors") continue;
            out.push_back(arg);
        }
        for (const char *flag : {"-Wformat", "-Wshift-count-overflow", "-Wshift-count-negative", "-Wdivision-by-zero", "-Wvarargs", "-Wuninitialized", "-Wunsequenced", "-Wmismatched-new-delete", "-Wnull-dereference", "-fno-spell-checking"}) out.push_back(flag);
        return out;
    };
}

// OC-0001: a constraint violation the compiler accepts with a warning: a
// built-in extension diagnostic that is on by default (ExtWarn), outside the
// GNU, Microsoft and language-version extension groups (OC-0002).
inline bool constraint_diagnostic(unsigned id) {
    bool by_default = false;
#if CLANG_VERSION_MAJOR >= 20
    static DiagnosticIDs table;
    if (!table.isExtensionDiag(id, by_default) || !by_default) return false;
    llvm::StringRef group = table.getWarningOptionForDiag(id);
#else
    if (!DiagnosticIDs::isBuiltinExtensionDiag(id, by_default) || !by_default) return false;
    llvm::StringRef group = DiagnosticIDs::getWarningOptionForDiag(id);
#endif
    if (group.starts_with("gnu") || group.starts_with("microsoft") || group.contains("extension") ||
        group == "zero-length-array" || group == "language-extension-token" || group == "variadic-macros")
        return false;
    return true;
}

inline bool listed_diagnostic(unsigned id) {
    static const unsigned kept[] = {
        diag::ext_missing_type_specifier, diag::ext_implicit_function_decl_c99,
        diag::warn_implicit_function_decl, diag::ext_implicit_lib_function_decl,
        diag::ext_implicit_lib_function_decl_c99, diag::err_pp_expects_filename,
        diag::err_pp_endif_without_if, diag::pp_err_else_without_if, diag::pp_err_elif_without_if,
        diag::err_atomic_specifier_bad_type, diag::err_goto_into_protected_scope,
        diag::err_switch_into_protected_scope, diag::err_early_catch_all,
        diag::err_unsupported_string_concat, diag::err_static_non_static, diag::err_non_static_static,
        diag::err_pp_file_not_found, diag::err_pp_unterminated_conditional,
        diag::err_cast_pointer_to_non_pointer_int, diag::err_cast_pointer_from_non_pointer_int,
        diag::warn_atomic_member_access, diag::err_missing_exception_specification,
        diag::err_mismatched_exception_spec, diag::ext_missing_exception_specification,
        diag::ext_mismatched_exception_spec, diag::ext_register_storage_class, diag::warn_deprecated_register,
        diag::warn_cannot_pass_non_pod_arg_to_vararg, diag::warn_non_pod_vararg_with_format_string,
        diag::err_cannot_pass_to_vararg, diag::err_cannot_pass_to_vararg_format,
        diag::err_cannot_pass_non_trivial_c_struct_to_vararg, diag::warn_explicit_instantiation_after_specialization,
        diag::warn_shift_gt_typewidth, diag::warn_shift_negative, diag::warn_remainder_division_by_zero,
        diag::err_undeclared_var_use, diag::warn_uninit_var, diag::warn_sometimes_uninit_var,
        diag::warn_uninit_self_reference_in_init, diag::warn_unsequenced_mod_mod, diag::warn_unsequenced_mod_use,
        diag::warn_mismatched_delete_new, diag::warn_binding_null_to_reference};
    for (unsigned one : kept) {
        if (one == id) return true;
    }
    return format_diagnostic(id);
}

inline bool kept_diagnostic(unsigned id) {
    return listed_diagnostic(id) || constraint_diagnostic(id);
}

// The format string diagnostics that OC-0437 reports.
inline bool format_diagnostic(unsigned id) {
    static const unsigned kept[] = {
        diag::warn_format_conversion_argument_type_mismatch, diag::warn_printf_insufficient_data_args,
        diag::warn_printf_data_arg_not_used, diag::warn_format_invalid_conversion, diag::warn_printf_incomplete_specifier,
        diag::warn_format_nonsensical_length, diag::warn_printf_asterisk_missing_arg, diag::warn_printf_asterisk_wrong_type,
        diag::warn_printf_positional_arg_exceeds_data_args};
    for (unsigned one : kept) {
        if (one == id) return true;
    }
    return false;
}

// The tables of one TU, filled while the AST is alive.
#include "flow_facts.h"

class Tables {
public:
    explicit Tables(ASTContext &context) : context_(context), sm_(context.getSourceManager()) {}

    int file_of(SourceLocation loc) {
        // A token made by ## lives in the scratch buffer, not in a file.
        if (loc.isInvalid() || sm_.isWrittenInScratchSpace(loc)) {
            return -1;
        }
        FileID fid = sm_.getFileID(loc);
        auto known = file_ids_.find(fid);
        if (known != file_ids_.end()) {
            return known->second;
        }
        FileRec rec;
        rec.uid = static_cast<int>(files.size());
        // "./x.h" (a header found next to its includer) is named "x.h", and
        // "src/sys/../vendor/x.h" (an include with ..) "src/vendor/x.h" when
        // that names the same file: one header reached by two spellings was
        // two files to the project rules (OC-0050 reported a declaration as
        // declared again at its own place) and findings came twice.
        llvm::SmallString<256> path(sm_.getFilename(loc));
        llvm::sys::path::remove_dots(path, false);
        if (llvm::StringRef(path).contains("..")) {
            llvm::SmallString<256> folded(path);
            llvm::sys::path::remove_dots(folded, true);
            OptionalFileEntryRef written = sm_.getFileEntryRefForID(fid);
            auto same = sm_.getFileManager().getOptionalFileRef(folded);
            if (written && same && written->getUniqueID() == same->getUniqueID()) path = folded;
        }
        rec.path = std::string(path.str());
        rec.is_main = fid == sm_.getMainFileID();
        SrcMgr::CharacteristicKind kind = sm_.getFileCharacteristic(loc);
        if (rec.is_main) {
            rec.kind = "source";
        } else if (kind == SrcMgr::C_System || kind == SrcMgr::C_ExternCSystem) {
            rec.kind = "system_header";
        } else {
            rec.kind = "header";
        }
        files.push_back(rec);
        file_ids_[fid] = rec.uid;
        return rec.uid;
    }

    Pos pos_of(SourceLocation file_loc) {
        Pos pos;
        if (file_loc.isInvalid()) {
            return pos;
        }
        pos.file = file_of(file_loc);
        pos.line = sm_.getSpellingLineNumber(file_loc);
        pos.column = sm_.getSpellingColumnNumber(file_loc);
        return pos;
    }

    // A node or declaration that begins in a macro expansion and ends outside it
    // (`M(x) = 1`, `PRIVATE int v;`) is not code of the macro body.
    SrcPos src_range_pos(SourceLocation begin, SourceLocation end) {
        SrcPos pos = src_pos_of(begin);
        if (!pos.macro.empty() && (!end.isMacroID() || sm_.getExpansionLoc(end) != sm_.getExpansionLoc(begin))) {
            pos.macro.clear();
            pos.spelling = pos.expansion;  // written at the use, reported there
        }
        return pos;
    }

    SrcPos src_pos_of(SourceLocation loc) {
        SrcPos pos;
        pos.from_macro = loc.isMacroID();
        pos.spelling = pos_of(sm_.getSpellingLoc(loc));
        pos.expansion = pos_of(sm_.getExpansionLoc(loc));
        pos.macro = body_macro(loc);
        return pos;
    }

    // The user macro whose replacement list spells `loc`, through macro
    // argument expansions; "" for a location written in the source or in a
    // macro argument there, and for system macros.
    std::string body_macro(SourceLocation loc) const {
        while (loc.isMacroID() && sm_.isMacroArgExpansion(loc)) loc = sm_.getImmediateSpellingLoc(loc);
        if (!loc.isMacroID()) return "";
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (spelled.isInvalid() || sm_.isInSystemHeader(spelled) || sm_.isWrittenInScratchSpace(spelled)) return "";
        return Lexer::getImmediateMacroName(loc, sm_, context_.getLangOpts()).str();
    }

    Origin origin_of(const Decl *decl) {
        Origin origin;
        SourceLocation loc = decl->getBeginLoc();
        if (loc.isValid()) {
            origin.from_macro = loc.isMacroID();
            origin.from_macro_arg = loc.isMacroID() && sm_.isMacroArgExpansion(loc);
            origin.in_system_header = sm_.isInSystemHeader(sm_.getExpansionLoc(loc));
        }
        origin.implicit = decl->isImplicit();
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            origin.instantiated = fn->isTemplateInstantiation();
        } else if (const auto *record = dyn_cast<CXXRecordDecl>(decl)) {
            origin.instantiated = record->getTemplateSpecializationKind() == TSK_ImplicitInstantiation;
        }
        return origin;
    }

    int type_of(QualType type) {
        if (type.isNull()) {
            return -1;
        }
        const Type *ptr = type.getTypePtr();
        auto known = type_ids_.find(ptr);
        if (known != type_ids_.end()) {
            return known->second;
        }
        int uid = static_cast<int>(types.size());
        types.emplace_back();
        type_ids_[ptr] = uid;
        TypeRec rec;
        rec.uid = uid;
        rec.kind = ptr->getTypeClassName();
        rec.name = QualType(ptr, 0).getAsString(context_.getPrintingPolicy());
        QualType canonical = ptr->getCanonicalTypeInternal();
        QualType next = QualType(ptr, 0).getSingleStepDesugaredType(context_);
        if (next.getTypePtr() != ptr) {
            rec.sugar_uid = type_of(next);
        }
        rec.canonical_uid = canonical.getTypePtr() == ptr ? uid : type_of(canonical);
        rec.is_dependent = ptr->isDependentType();
        if (const auto *alias = dyn_cast<TypedefType>(ptr)) {
            rec.is_typedef = true;
            rec.decl_uid = decl_of(alias->getDecl());
        }
        if (const auto *builtin = dyn_cast<BuiltinType>(ptr)) {
            rec.is_builtin = true;
            rec.is_bool = builtin->getKind() == BuiltinType::Bool;
            rec.is_integer = builtin->isInteger() && !rec.is_bool;
            rec.plain_char = builtin->getKind() == BuiltinType::Char_S || builtin->getKind() == BuiltinType::Char_U;
            if (rec.is_integer) {
                rec.int_signed = builtin->isSignedInteger();
                rec.int_width = static_cast<int>(context_.getIntWidth(QualType(ptr, 0)));
            }
        }
        // getAsTagDecl() rather than EnumType/RecordType::getDecl(): it keeps working
        // across the type-sugar changes of newer Clang releases.
        if (isa<EnumType>(ptr)) {
            rec.is_enum = true;
            if (const auto *enum_decl = dyn_cast_or_null<EnumDecl>(ptr->getAsTagDecl())) {
                rec.decl_uid = decl_of(enum_decl);
                rec.enum_underlying_uid = type_of(enum_decl->getIntegerType());
            }
        }
        if (isa<RecordType>(ptr)) {
            rec.is_record = true;
            rec.decl_uid = decl_of(ptr->getAsTagDecl());
        }
        if (const auto *array = dyn_cast<ArrayType>(ptr)) {
            rec.element_uid = type_of(array->getElementType());
            if (const auto *sized = dyn_cast<ConstantArrayType>(array)) {
                rec.array_kind = "constant";
                rec.array_size = static_cast<int>(sized->getSize().getLimitedValue(INT32_MAX));
            } else if (isa<IncompleteArrayType>(array)) {
                rec.array_kind = "incomplete";
            } else if (isa<VariableArrayType>(array)) {
                rec.array_kind = "variable";
            } else {
                rec.array_kind = "dependent";
            }
        }
        if (const auto *pointer = dyn_cast<PointerType>(ptr)) {
            rec.is_pointer = true;
            rec.element_uid = type_of(pointer->getPointeeType());
        }
        types[uid] = rec;
        return uid;
    }

    // Interns a declaration.  Declarations of system headers are only added when a
    // type refers to them (a typedef or enum of a system header).
    int decl_of(const NamedDecl *decl) {
        if (decl == nullptr) {
            return -1;
        }
        auto known = decl_ids_.find(decl);
        if (known != decl_ids_.end()) {
            return known->second;
        }
        int uid = static_cast<int>(decls.size());
        decls.emplace_back();
        decl_ids_[decl] = uid;
        DeclRec rec;
        rec.uid = uid;
        rec.kind = decl->getDeclKindName();
        rec.name = decl->getNameAsString();
        rec.pos = src_range_pos(decl->getBeginLoc(), decl->getEndLoc());
        rec.name_pos = pos_of(sm_.getExpansionLoc(decl->getLocation()));
        rec.origin = origin_of(decl);
        if (const auto *spec = dyn_cast<ClassTemplateSpecializationDecl>(decl->getDeclContext())) {
            if (spec->getTemplateSpecializationKind() == TSK_ImplicitInstantiation ||
                spec->getTemplateSpecializationKind() == TSK_ExplicitInstantiationDefinition) {
                rec.origin.instantiated = true;
                rec.instantiation_pos = pos_of(sm_.getExpansionLoc(spec->getPointOfInstantiation()));
            }
        }
        if (const auto *parent = dyn_cast_or_null<NamedDecl>(decl->getDeclContext() ? Decl::castFromDeclContext(decl->getDeclContext()) : nullptr)) {
            if (!isa<TranslationUnitDecl>(parent)) {
                rec.parent_uid = decl_of(parent);
            }
        }
        TypeSourceInfo *written = nullptr;
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            written = declarator->getTypeSourceInfo();
            rec.type_uid = type_of(declarator->getType());
        } else if (const auto *alias = dyn_cast<TypedefNameDecl>(decl)) {
            written = alias->getTypeSourceInfo();
            rec.type_uid = type_of(alias->getUnderlyingType());
        }
        if (written != nullptr) {
            note_written(written->getTypeLoc(), rec);
            if (isa<ParmVarDecl>(decl)) note_array_param(written->getTypeLoc(), rec);
            note_pointer(written->getTypeLoc(), rec);
        }
        note_kind_details(decl, rec);
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            rec.is_bit_field = field->isBitField();
            if (rec.is_bit_field && !field->getBitWidth()->isValueDependent()) {
#if CLANG_VERSION_MAJOR >= 20
                rec.bit_width = static_cast<int>(field->getBitWidthValue());
#else
                rec.bit_width = static_cast<int>(field->getBitWidthValue(context_));
#endif
            }
        }
        if (const auto *tag = dyn_cast<TagDecl>(decl)) {
            rec.is_definition = tag->isThisDeclarationADefinition();
        } else if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            rec.is_definition = fn->isThisDeclarationADefinition();
        } else if (const auto *var = dyn_cast<VarDecl>(decl)) {
            rec.is_definition = var->isThisDeclarationADefinition() != VarDecl::DeclarationOnly;
        }
        decls[uid] = rec;
        return uid;
    }

    std::vector<FileRec> files;
    std::vector<TypeRec> types;
    std::vector<DeclRec> decls;

    // Records, by declaration kind, what the rules on declarations read.
    void note_kind_details(const NamedDecl *decl, DeclRec &rec) {
        rec.in_instantiation = inside_instantiation(decl);
        const DeclContext *lexical = decl->getLexicalDeclContext();
        rec.is_local = lexical != nullptr && lexical->isFunctionOrMethod();
        // a tag first named inside an extern "C" block (`typedef struct x x;`) belongs
        // to the enclosing namespace semantically, but is written in the block
        rec.in_extern_c = (decl->getDeclContext() != nullptr && decl->getDeclContext()->isExternCContext()) ||
                          (decl->getLexicalDeclContext() != nullptr && decl->getLexicalDeclContext()->isExternCContext());
        // a function or variable that an earlier extern "C" declaration gave C
        // linkage (the header says extern "C", the definition does not repeat it)
        if (const auto *fn = dyn_cast<FunctionDecl>(decl); fn != nullptr && fn->isExternC()) rec.in_extern_c = true;
        if (const auto *var = dyn_cast<VarDecl>(decl); var != nullptr && var->isExternC()) rec.in_extern_c = true;
        if (const auto *tag = dyn_cast<TagDecl>(decl)) {
            rec.tag = tag->getKindName().str();
        }
        if (const auto *directive = dyn_cast<UsingDirectiveDecl>(decl)) {
            if (const NamespaceDecl *nominated = directive->getNominatedNamespace()) {
                rec.target = nominated->getQualifiedNameAsString();
            }
        }
        if (const auto *record = dyn_cast<RecordDecl>(decl)) {
            int count = 0;
            for (auto it = record->field_begin(); it != record->field_end(); ++it) ++count;
            rec.field_count = count;
        }
        if (const auto *klass = dyn_cast<CXXRecordDecl>(decl)) {
            if (klass->hasDefinition() && klass->isThisDeclarationADefinition()) {
                for (const CXXBaseSpecifier &base : klass->bases()) {
                    if (base.isVirtual()) ++rec.virtual_bases;
                }
            }
        }
        if (const auto *enum_decl = dyn_cast<EnumDecl>(decl)) {
            rec.is_scoped = enum_decl->isScoped();
            rec.is_fixed = enum_decl->getIntegerTypeSourceInfo() != nullptr;   // written, not implied
        }
        if (const auto *constant = dyn_cast<EnumConstantDecl>(decl)) {
            rec.has_init = constant->getInitExpr() != nullptr;
        }
        rec.is_first_decl = decl->isFirstDecl();
        if (const auto *value = dyn_cast<ValueDecl>(decl)) {
            bool linked = isa<FunctionDecl>(value) || isa<VarDecl>(value);
            rec.external_linkage = linked && value->hasExternalFormalLinkage();
            rec.internal_linkage = linked && value->getFormalLinkage() == Linkage::Internal;
            // static at namespace scope; a static class member is something else
            if (const auto *fn = dyn_cast<FunctionDecl>(value)) {
                const FunctionDecl *first = fn->getFirstDecl();
                rec.first_decl_static = first->getStorageClass() == SC_Static && !first->isCXXClassMember() &&
                                        first->getDeclContext()->isFileContext();
            } else if (const auto *var = dyn_cast<VarDecl>(value)) {
                const VarDecl *first = var->getFirstDecl();
                rec.first_decl_static = first->getStorageClass() == SC_Static && !first->isStaticDataMember() &&
                                        first->getDeclContext()->isFileContext();
            }
        }
        if (const auto *constant = dyn_cast<EnumConstantDecl>(decl)) {
            const auto *owner = dyn_cast<EnumDecl>(constant->getDeclContext());
            if (owner != nullptr) {
                int index = 0;
                for (const EnumConstantDecl *item : owner->enumerators()) {
                    if (item == constant) {
                        rec.field_index = index;
                        break;
                    }
                    ++index;
                }
            }
        }
        if (const auto *param = dyn_cast<ParmVarDecl>(decl)) {
            // parameters of a function type inside a declarator (a callback) are
            // not the function's own
            if (param->getFunctionScopeDepth() == 0) {
                rec.field_index = static_cast<int>(param->getFunctionScopeIndex());
            }
        }
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            rec.field_index = static_cast<int>(field->getFieldIndex());
            rec.has_init = field->hasInClassInitializer();
        }
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            rec.has_restrict = has_restrict(declarator->getType());
            // `int *restrict p` as a parameter: the function type drops the
            // top-level qualifier of a parameter, its declaration keeps it
            if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
                for (const ParmVarDecl *param : fn->parameters()) {
                    if (param != nullptr && has_restrict(param->getType())) rec.has_restrict = true;
                }
            }
        } else if (const auto *alias = dyn_cast<TypedefNameDecl>(decl)) {
            rec.has_restrict = has_restrict(alias->getUnderlyingType());
        }
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            rec.array_size_literal = literal_array_bound(declarator);
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            if (var->isStaticLocal() && !rec.in_instantiation) {
                rec.is_mutated = mutated_in_function(var);
            }
            rec.storage = storage_name(var->getStorageClass());
            rec.is_param = isa<ParmVarDecl>(var);
            rec.has_init = var->hasInit();
            if (var->isConstexpr()) {
                rec.constant_init = true;
            } else if (var->getType().isConstQualified() && var->hasInit() && !var->getType()->isDependentType()) {
                const Expr *init = var->getInit();
                rec.constant_init = var->isConstexpr() ||
                    (!init->isValueDependent() && init->isConstantInitializer(context_, false));
            }
        }
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            rec.storage = storage_name(fn->getStorageClass());
            rec.is_inline = fn->isInlineSpecified();
            rec.param_count = static_cast<int>(fn->getNumParams());
            rec.is_noreturn = fn->hasAttr<C11NoReturnAttr>() || fn->hasAttr<CXX11NoReturnAttr>() ||
                              fn->hasAttr<NoReturnAttr>();
            rec.returns_void = fn->getReturnType()->isVoidType();
            rec.explicit_specialization = fn->getTemplateSpecializationKind() == TSK_ExplicitSpecialization;
            rec.template_specialization = rec.explicit_specialization && fn->getPrimaryTemplate() != nullptr;
            rec.is_main = fn->isMain();
            SourceRange returned = fn->getReturnTypeSourceRange();
            if (returned.isValid()) rec.type_pos = pos_of(sm_.getExpansionLoc(returned.getBegin()));
        }
        if (const auto *method = dyn_cast<CXXMethodDecl>(decl)) {
            rec.overrides = static_cast<int>(method->size_overridden_methods());
            rec.override_written = method->hasAttr<OverrideAttr>() || method->hasAttr<FinalAttr>();
            rec.virtual_written = method->isVirtualAsWritten();
        }
        if (rec.has_restrict) {
            rec.restrict_pos = restrict_token(decl);
        }
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            rec.declarator_pos = pos_of(sm_.getExpansionLoc(declarator_start(declarator)));
            // The declarators of one declaration share its begin location; every
            // macro expansion has its own locations, so separate expansions differ.
            auto key = std::make_pair(static_cast<const void *>(decl->getDeclContext()), decl->getBeginLoc().getRawEncoding());
            auto known = groups_.emplace(key, rec.uid).first;
            rec.group_uid = known->second;
        }
        rec.odr_definition = odr_definition(decl);
        if (rec.external_linkage || rec.internal_linkage) fill_link_facts(decl, rec);
        rec.template_state = template_state(decl);
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) rec.flow = flow_.function_flow(fn);
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            rec.is_deleted = fn->isDeleted();
            rec.is_defaulted = fn->isDefaulted();
            rec.min_args = static_cast<int>(fn->getMinRequiredArguments());
            QualType result = fn->getReturnType();
            rec.returns_kind = result.isNull() ? "" : result->isReferenceType() ? "reference" : result->isPointerType() ? "pointer" : "";
            if (const auto *method = dyn_cast<CXXMethodDecl>(fn)) {
                rec.ref_qualifier = method->getRefQualifier() == RQ_LValue ? "&"
                                  : method->getRefQualifier() == RQ_RValue ? "&&" : "";
            }
            if (const auto *ctor = dyn_cast<CXXConstructorDecl>(fn)) {
                rec.is_explicit = ctor->isExplicit();
                rec.copy_or_move = ctor->isCopyOrMoveConstructor();
            }
            if (const auto *conv = dyn_cast<CXXConversionDecl>(fn)) rec.is_explicit = conv->isExplicit();
            if (fn->doesThisDeclarationHaveABody() && fn->getBody() != nullptr && !(isa<CXXMethodDecl>(fn) && cast<CXXMethodDecl>(fn)->getParent()->isLambda())) {
                measure_body(fn, rec);
            }
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            rec.paren_declarator = paren_declarator(var);
        }
        note_alignment(decl, rec);
        rec.maybe_unused = decl->hasAttr<UnusedAttr>();
        if (isa<VarDecl>(decl)) rec.is_referenced = decl->isReferenced();
        if (const auto *param = dyn_cast<ParmVarDecl>(decl)) {
            const auto *owner = dyn_cast_or_null<FunctionDecl>(param->getDeclContext());
            if (owner != nullptr && owner->doesThisDeclarationHaveABody() && owner->getBody() != nullptr &&
                !param->getName().empty()) {
                rec.named_in_body = body_names(owner).count(param->getName().str()) > 0;
            }
        } else if (const auto *local = dyn_cast<VarDecl>(decl)) {
            const auto *owner = dyn_cast_or_null<FunctionDecl>(local->getDeclContext());
            if (local->isLocalVarDecl() && owner != nullptr && owner->doesThisDeclarationHaveABody() &&
                owner->getBody() != nullptr && local->getIdentifier() != nullptr) {
                const auto &names = body_names(owner);
                auto found = names.find(local->getName().str());
                rec.name_count = found != names.end() ? found->second : 0;
            }
            rec.special_local = local->isExceptionVariable() || local->isCXXForRangeDecl() ||
                                isa<DecompositionDecl>(local);
            QualType held = context_.getBaseElementType(local->getType());
            rec.special_local = rec.special_local || held->isRecordType() || held->isDependentType();
        }
        if (const auto *constant = dyn_cast<EnumConstantDecl>(decl)) {
            if (!constant->getDeclContext()->isDependentContext())
                rec.enum_value = toString(constant->getInitVal(), 10);
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) rec.designated_array = designated_array(var);
        if (const auto *ctor = dyn_cast<CXXConstructorDecl>(decl)) rec.missing_base_init = missing_base_init(ctor);
        bool pasted = pasted_name(decl);
        if (pasted && (isa<FunctionDecl>(decl) || isa<VarDecl>(decl))) rec.shape = "pasted_name";
        if (redeclares_system(decl)) rec.shape = rec.shape.empty() ? "redeclares_system" : rec.shape + ",redeclares_system";
        SourceLocation named = decl->getLocation();
        if (!pasted && named.isMacroID() && !sm_.isMacroArgExpansion(named)) {
            rec.shape = rec.shape.empty() ? "macro_body_name" : rec.shape + ",macro_body_name";
        }
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            if (!pasted && exposed_data(field)) rec.shape = "exposed_data";
        }
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (vexing_function(fn)) rec.shape = "vexing_function";
        }
        if (flexible_object(decl)) add_shape(rec, "flexible_object");
        if (shadows_outer(decl)) add_shape(rec, "shadowing");
        if (long_name_clash(decl)) add_shape(rec, "long_name_clash");
        if (type_name_clash(decl)) add_shape(rec, "type_clash");
        if (hides_base_function(decl)) add_shape(rec, "hides_base");
        if (odd_special_signature(decl)) add_shape(rec, "odd_special_signature");
        if (global_variable(decl)) add_shape(rec, "global_variable");
        if (partial_special_members(decl)) add_shape(rec, "partial_special_members");
        if (mixed_virtual_base(decl)) add_shape(rec, "mixed_virtual_base");
        if (repeated_overrider(decl)) add_shape(rec, "repeated_overrider");
        if (open_function_template(decl)) add_shape(rec, "open_template");
        if (pointless_volatile(decl)) add_shape(rec, "pointless_volatile");
        if (ambiguous_inherited(decl)) add_shape(rec, "ambiguous_inherited");
        if (unguarded_main(decl)) add_shape(rec, "unguarded_main");
        if (straddled_by_using(decl)) add_shape(rec, "straddled_using");
        note_late_calls(decl);
        note_throwing_bodies(decl);
        note_noreturn_returns(decl);
        note_batch87_function(dyn_cast<FunctionDecl>(decl));
        note_batch88_function(dyn_cast<FunctionDecl>(decl));
        note_batch89_function(dyn_cast<FunctionDecl>(decl));
        note_batch92_function(dyn_cast<FunctionDecl>(decl));
        note_batch98_function(dyn_cast<FunctionDecl>(decl));
        note_batch100_function(dyn_cast<FunctionDecl>(decl));
        note_batch104_function(dyn_cast<FunctionDecl>(decl));
        note_batch105_function(dyn_cast<FunctionDecl>(decl));
        note_batch106_function(dyn_cast<FunctionDecl>(decl));
        note_batch108_function(dyn_cast<FunctionDecl>(decl));
        note_batch111_function(dyn_cast<FunctionDecl>(decl));
        note_batch112_function(dyn_cast<FunctionDecl>(decl));
        note_batch113_function(dyn_cast<FunctionDecl>(decl));
        note_batch114_function(dyn_cast<FunctionDecl>(decl));
        note_batch116_function(dyn_cast<FunctionDecl>(decl));
        note_batch117_function(dyn_cast<FunctionDecl>(decl));
        note_batch118_function(dyn_cast<FunctionDecl>(decl));
        note_claimed_purity(decl);
        note_certain_ub(decl);
        note_function_paths(decl);
        note_obsolescent(decl);
        note_batch42_decl(decl);
        note_batch45_decl(decl);
        note_batch47_decl(decl);
        note_batch49_decl(decl);
        note_batch50_decl(decl);
        note_batch52_decl(decl);
        note_batch54_decl(decl);
        note_batch56_decl(decl);
        note_batch58_decl(decl);
        note_batch60_decl(decl);
        note_batch61_decl(decl);
        note_batch63_decl(decl);
        note_batch64_decl(decl);
        note_batch65_decl(decl);
        note_batch67_decl(decl);
        note_batch68_decl(decl);
        note_batch69_decl(decl);
        note_batch70_decl(decl);
        note_batch71_decl(decl);
        note_batch84_decl(decl);
        note_batch86_decl(decl);
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (fn->doesThisDeclarationHaveABody() && user_location(sm_, fn->getLocation())) defined_functions_.push_back(fn);
        }
        if (decl->getLocation().isValid()) decl_begins_[decl->getLocation().getRawEncoding()] = decl->getBeginLoc();
        note_graph_function(decl);
        if (unused_static(decl)) add_shape(rec, "unused_static");
        if (throwing_static(decl)) add_shape(rec, "throwing_static");
        if (unjoined_thread(decl)) add_shape(rec, "unjoined_thread");
        if (qualified_function(decl)) add_shape(rec, "qualified_function");
        note_class_shape(decl, rec);
        note_must_not_throw(decl, rec);
        note_override_defaults(decl, rec);
    }

    // A variable written with `[]` whose initializer list uses array designators.
    static bool designated_array(const VarDecl *var) {
        const TypeSourceInfo *written = var->getTypeSourceInfo();
        if (written == nullptr || !var->hasInit()) return false;
        TypeLoc loc = written->getTypeLoc().getUnqualifiedLoc();
        if (!loc.getAs<IncompleteArrayTypeLoc>()) return false;
        const auto *list = dyn_cast<InitListExpr>(var->getInit()->IgnoreImplicit());
        if (list == nullptr) return false;
        if (list->isSemanticForm() && list->getSyntacticForm() != nullptr) list = list->getSyntacticForm();
        for (const Expr *item : list->inits()) {
            const auto *designated = dyn_cast_or_null<DesignatedInitExpr>(item);
            if (designated == nullptr || designated->size() == 0) continue;
            const DesignatedInitExpr::Designator *first = designated->getDesignator(0);
            if (first->isArrayDesignator() || first->isArrayRangeDesignator()) return true;
        }
        return false;
    }

    // A function or variable that an earlier declaration in a system header
    // declares already (a library function declared again by the user).
    bool redeclares_system(const Decl *decl) const {
        if (!isa<FunctionDecl>(decl) && !isa<VarDecl>(decl)) return false;
        for (const Decl *earlier = decl->getPreviousDecl(); earlier != nullptr; earlier = earlier->getPreviousDecl()) {
            SourceLocation spelled = sm_.getSpellingLoc(earlier->getLocation());
            if (spelled.isValid() && sm_.isInSystemHeader(spelled)) return true;
        }
        return false;
    }

    // The name is made by a macro with ## (gmock's mockers, Zephyr's K_*_DEFINE
    // buffers): the user did not write it.
    bool pasted_name(const Decl *decl) const {
        SourceLocation loc = decl->getLocation();
        return loc.isMacroID() && sm_.isWrittenInScratchSpace(sm_.getSpellingLoc(loc));
    }

    // A named public or protected field of a C++ class that is not an aggregate,
    // has a user-provided constructor or destructor, a virtual function, a base or a
    // private field, and does not keep all its data public.
    static bool exposed_data(const FieldDecl *field) {
        if (field->isImplicit() || field->getIdentifier() == nullptr) return false;
        if (field->getAccess() != AS_public && field->getAccess() != AS_protected) return false;
        const auto *record = dyn_cast<CXXRecordDecl>(field->getParent());
        if (record == nullptr || record->isUnion() || record->isLambda() || !record->hasDefinition()) return false;
        record = record->getDefinition();
        if (record->isAggregate()) return false;
        bool invariant = record->isPolymorphic() || record->getNumBases() > 0 || record->getNumVBases() > 0;
        if (const CXXDestructorDecl *dtor = record->getDestructor()) invariant = invariant || dtor->isUserProvided();
        for (const CXXConstructorDecl *ctor : record->ctors()) invariant = invariant || ctor->isUserProvided();
        for (const Decl *member : record->decls()) {
            if (const auto *tmpl = dyn_cast<FunctionTemplateDecl>(member)) {
                invariant = invariant || isa<CXXConstructorDecl>(tmpl->getTemplatedDecl());
            }
        }
        bool hidden = false;
        for (const FieldDecl *other : record->fields()) {
            if (other->getAccess() != AS_public) hidden = true;
            invariant = invariant || other->getAccess() == AS_private;
        }
        // a struct whose data is all public is plain data, even with a constructor
        return invariant && hidden;
    }

    // A block-scope function declaration with nothing between its parentheses
    // (`Widget widget();`, which reads like an object with no arguments).
    bool vexing_function(const FunctionDecl *fn) const {
        if (!context_.getLangOpts().CPlusPlus || !fn->isLocalExternDecl() || fn->getTypeSourceInfo() == nullptr) return false;
        if (fn->getNumParams() != 0) return false;
        auto proto = fn->getTypeSourceInfo()->getTypeLoc().IgnoreParens().getAs<FunctionProtoTypeLoc>();
        if (!proto) return false;
        SourceLocation open = proto.getLParenLoc();
        SourceLocation close = proto.getRParenLoc();
        if (open.isInvalid() || close.isInvalid() || open.isMacroID() || close.isMacroID()) return false;
        bool bad = false;
        StringRef text = Lexer::getSourceText(CharSourceRange::getCharRange(open.getLocWithOffset(1), close),
                                              sm_, context_.getLangOpts(), &bad);
        return !bad && text.trim().empty();
    }

    // Does the class or one of its bases have a non-static data member (a vtable
    // pointer does not count: interfaces have no data)?
    static bool has_data(const CXXRecordDecl *record) {
        if (record == nullptr || !record->hasDefinition()) return false;
        record = record->getDefinition();
        if (!record->field_empty()) return true;
        for (const CXXBaseSpecifier &base : record->bases()) {
            if (has_data(base.getType()->getAsCXXRecordDecl())) return true;
        }
        return false;
    }

    // A user-provided, non-delegating constructor definition that leaves a direct or
    // virtual base with data out of its member initialiser list.
    static bool missing_base_init(const CXXConstructorDecl *ctor) {
        if (!ctor->isThisDeclarationADefinition() || !ctor->isUserProvided() || ctor->isDelegatingConstructor() ||
            ctor->isImplicit() || ctor->getParent()->isDependentContext() || ctor->isDependentContext()) {
            return false;
        }
        const CXXRecordDecl *owner = ctor->getParent();
        std::vector<const CXXRecordDecl *> bases;
        auto want = [&bases](const CXXBaseSpecifier &base) {
            const CXXRecordDecl *record = base.getType()->getAsCXXRecordDecl();
            if (record == nullptr || !record->hasDefinition()) return false;
            record = record->getDefinition();
            if (has_data(record)) bases.push_back(record);
            return true;
        };
        for (const CXXBaseSpecifier &base : owner->bases()) {
            if (base.getType()->isDependentType() || !want(base)) return false;
        }
        for (const CXXBaseSpecifier &base : owner->vbases()) {
            if (!want(base)) return false;
        }
        for (const CXXRecordDecl *base : bases) {
            bool named = false;
            for (const CXXCtorInitializer *init : ctor->inits()) {
                if (!init->isWritten() || !init->isBaseInitializer()) continue;
                const CXXRecordDecl *record = init->getBaseClass()->getAsCXXRecordDecl();
                named = named || (record != nullptr && record->getCanonicalDecl() == base->getCanonicalDecl());
            }
            if (!named) return true;
        }
        return false;
    }

    static const Expr *without_implicit_casts(const Expr *expr) {
        while (const auto *cast = dyn_cast_or_null<ImplicitCastExpr>(expr)) expr = cast->getSubExpr();
        return expr;
    }

    // {0}, {{0}}, {} and the like: the zero initializer.
    bool zero_init(const Expr *expr) const {
        expr = without_implicit_casts(expr);
        if (const auto *list = dyn_cast<InitListExpr>(expr)) {
            if (list->getNumInits() == 0) return true;
            return list->getNumInits() == 1 && zero_init(list->getInit(0));
        }
        if (expr->isValueDependent()) return false;
        if (expr->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull) return true;
        Expr::EvalResult result;
        if (!expr->EvaluateAsRValue(result, context_)) return false;
        if (result.Val.isInt()) return result.Val.getInt() == 0;
        if (result.Val.isFloat()) return result.Val.getFloat().isZero();
        return false;
    }

    // The shapes of a written initializer list (NodeRec.shape): partial array lists,
    // elements initialised twice, positional elements next to chained designators.
    // The traversal records the semantic form and walks the written elements.
    void note_init_list(const InitListExpr *semantic, NodeRec &rec) {
        const InitListExpr *list = semantic;
        if (list->isSemanticForm() && list->getSyntacticForm() != nullptr) list = list->getSyntacticForm();
        if (semantic->getType().isNull() || semantic->getType()->isDependentType()) return;
        bool designated = false, chained = false, ranged = false;
        for (const Expr *item : list->inits()) {
            const auto *one = dyn_cast_or_null<DesignatedInitExpr>(item);
            if (one == nullptr) continue;
            designated = true;
            chained = chained || one->size() > 1;
            for (const DesignatedInitExpr::Designator &part : one->designators()) ranged = ranged || part.isArrayRangeDesignator();
        }
        if (const auto *array = context_.getAsConstantArrayType(semantic->getType())) {
            uint64_t size = array->getSize().getZExtValue();
            unsigned count = list->getNumInits();
            bool text = count == 1 && isa<StringLiteral>(without_implicit_casts(list->getInit(0)));
            if (!designated && count > 0 && count < size && !text && !zero_init(list)) rec.shape = "partial";
        }
        note_brace_elision(semantic, list);
        if (chained) {
            for (const Expr *item : list->inits()) {
                if (item != nullptr && !isa<DesignatedInitExpr>(item)) pending_shape_[without_implicit_casts(item)] = "undesignated";
            }
        }
        if (!designated || ranged) return;
        std::vector<std::string> keys;
        for (const Expr *item : list->inits()) {
            const auto *one = dyn_cast_or_null<DesignatedInitExpr>(item);
            if (one == nullptr) return;
            std::string key;
            for (unsigned at = 0; at < one->size(); ++at) {
                const DesignatedInitExpr::Designator *part = one->getDesignator(at);
                if (part->isFieldDesignator()) {
                    const IdentifierInfo *name = part->getFieldName();
                    if (name == nullptr) return;
                    key += "." + name->getName().str();
                } else {
                    const Expr *index = one->getArrayIndex(*part);
                    Expr::EvalResult value;
                    if (index == nullptr || index->isValueDependent() || !index->EvaluateAsInt(value, context_)) return;
                    key += "[" + toString(value.Val.getInt(), 10) + "]";
                }
            }
            keys.push_back(key);
        }
        auto covers = [](const std::string &outer, const std::string &inner) {
            return inner.compare(0, outer.size(), outer) == 0 &&
                   (inner.size() == outer.size() || inner[outer.size()] == '.' || inner[outer.size()] == '[');
        };
        for (size_t later = 1; later < keys.size(); ++later) {
            for (size_t former = 0; former < later; ++former) {
                if (covers(keys[former], keys[later]) || covers(keys[later], keys[former])) {
                    pending_shape_[list->getInit(static_cast<unsigned>(later))] = "override";
                    break;
                }
            }
        }
    }

    // A written list or designator below this syntactic list.
    static bool has_designator(const InitListExpr *list) {
        for (const Expr *item : list->inits()) {
            if (item == nullptr) continue;
            if (isa<DesignatedInitExpr>(item)) return true;
            if (const auto *inner = dyn_cast<InitListExpr>(item->IgnoreImplicit())) {
                if (has_designator(inner)) return true;
            }
        }
        return false;
    }

    // The source character at a location (spelled), or 0.
    char char_at(SourceLocation loc) const {
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (spelled.isInvalid() || sm_.isWrittenInScratchSpace(spelled)) return 0;
        bool invalid = false;
        const char *data = sm_.getCharacterData(spelled, &invalid);
        return invalid || data == nullptr ? 0 : *data;
    }

    static bool system_record(const SourceManager &sm, QualType type) {
        const auto *record = type.isNull() ? nullptr : type->getAsRecordDecl();
        if (record == nullptr) return false;
        SourceLocation spelled = sm.getSpellingLoc(record->getLocation());
        return spelled.isValid() && sm.isInSystemHeader(spelled);
    }

    // Brace elision (shape brace_elision on the first element of the first
    // implicit sub-list of each written list): a sub-aggregate of the semantic form whose list starts at no
    // written brace.  Only the outermost written list is judged; lists with
    // designators, the zero initializer and members of system-header classes
    // (std::array) are left out.
    void note_brace_elision(const InitListExpr *visited, const InitListExpr *written) {
        const InitListExpr *semantic = visited;
        if (semantic->isSyntacticForm() && semantic->getSemanticForm() != nullptr) semantic = semantic->getSemanticForm();
        auto parents = context_.getParents(*visited);
        if (parents.size() != 1 || parents[0].get<InitListExpr>() != nullptr || parents[0].get<DesignatedInitExpr>() != nullptr) return;
        if (zero_init(written) || has_designator(written)) return;
        elided_lists(semantic);
    }

    void elided_lists(const InitListExpr *semantic) {
        if (semantic->getType().isNull() || semantic->getType()->isDependentType()) return;
        bool system_parent = system_record(sm_, semantic->getType());
        bool reported = false;
        for (const Expr *item : semantic->inits()) {
            const auto *inner = dyn_cast_or_null<InitListExpr>(item == nullptr ? nullptr : item->IgnoreImplicit());
            if (inner == nullptr || inner->getNumInits() == 0) continue;
            QualType held = inner->getType();
            if (held.isNull() || !(held->isArrayType() || held->isRecordType())) continue;
            const RecordDecl *member = held->getAsRecordDecl();
            if (member != nullptr && member->isAnonymousStructOrUnion()) continue;
            if (char_at(inner->getLBraceLoc()) == '{' || system_parent) {
                elided_lists(inner);
                continue;
            }
            const Expr *first = inner->getInit(0);
            while (const auto *nested = dyn_cast_or_null<InitListExpr>(first == nullptr ? nullptr : first->IgnoreImplicit())) {
                if (nested->getNumInits() == 0) break;
                first = nested->getInit(0);
            }
            if (first == nullptr || isa<ImplicitValueInitExpr>(first) || first->getBeginLoc().isInvalid()) continue;
            if (reported) continue;
            add_pending(without_implicit_casts(first), "brace_elision");
            reported = true;
        }
    }

    // Arrays passed as arguments of a call to a function of the user's (not a
    // builtin, not declared in a system header): the decayed operand is marked.
    // String literals, __func__ (also chosen by ?:) and va_list do not count.
    void note_array_decay(const CallExpr *call) {
        if (isa<CXXOperatorCallExpr>(call) || isa<UserDefinedLiteral>(call)) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getBuiltinID() != 0) return;
        for (const FunctionDecl *seen : callee->redecls()) {
            SourceLocation spelled = sm_.getSpellingLoc(seen->getLocation());
            if (spelled.isInvalid() || sm_.isInSystemHeader(spelled)) return;
        }
        for (const Expr *arg : call->arguments()) {
            if (arg == nullptr || isa<CXXDefaultArgExpr>(arg)) continue;
            const Expr *walk = arg;
            const ImplicitCastExpr *decay = nullptr;
            while (const auto *cast = dyn_cast<ImplicitCastExpr>(walk)) {
                if (cast->getCastKind() == CK_ArrayToPointerDecay) decay = cast;
                walk = cast->getSubExpr();
            }
            if (decay == nullptr) continue;
            if (text_literal(decay->getSubExpr())) continue;
            QualType held = decay->getSubExpr()->getType();
            if (context_.hasSameUnqualifiedType(held, context_.getBuiltinVaListType())) continue;
            pending_shape_[without_implicit_casts(decay->getSubExpr())] = "array_decay";
        }
    }

    // A string literal, __func__, or a choice between such (`ok ? "yes" : "no"`).
    static bool text_literal(const Expr *expr) {
        expr = expr->IgnoreParenImpCasts();
        if (isa<StringLiteral>(expr) || isa<PredefinedExpr>(expr)) return true;
        if (const auto *choice = dyn_cast<ConditionalOperator>(expr)) {
            return text_literal(choice->getTrueExpr()) && text_literal(choice->getFalseExpr());
        }
        return false;
    }

    // The variable compared directly by a comparison that is the whole loop
    // condition, if it has a real floating type.
    static const DeclRefExpr *compared_float(const Expr *condition) {
        if (condition == nullptr) return nullptr;
        const auto *compare = dyn_cast<BinaryOperator>(condition->IgnoreParenImpCasts());
        if (compare == nullptr || !compare->isComparisonOp()) return nullptr;
        for (const Expr *side : {compare->getLHS(), compare->getRHS()}) {
            const auto *ref = dyn_cast<DeclRefExpr>(side->IgnoreParenImpCasts());
            const auto *var = ref == nullptr ? nullptr : dyn_cast<VarDecl>(ref->getDecl());
            if (var != nullptr && !var->getType().isNull() && var->getType()->isRealFloatingType()) return ref;
        }
        return nullptr;
    }

    static bool names_var(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr) return false;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) return ref->getDecl() == var;
        for (const Stmt *child : stmt->children()) {
            if (names_var(child, var)) return true;
        }
        return false;
    }

    static bool is_var(const Expr *expr, const VarDecl *var) {
        const auto *ref = dyn_cast<DeclRefExpr>(expr->IgnoreParenImpCasts());
        return ref != nullptr && ref->getDecl() == var;
    }

    // Is the variable stepped: ++, --, a compound assignment, or `v = ...v...`?
    // Lambdas inside do not count.
    static bool stepped(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr || isa<LambdaExpr>(stmt)) return false;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp() && is_var(unary->getSubExpr(), var)) return true;
        }
        if (const auto *compound = dyn_cast<CompoundAssignOperator>(stmt)) {
            if (is_var(compound->getLHS(), var)) return true;
        } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() == BO_Assign && is_var(binary->getLHS(), var) && names_var(binary->getRHS(), var)) return true;
        }
        for (const Stmt *child : stmt->children()) {
            if (stepped(child, var)) return true;
        }
        return false;
    }

    // A loop whose condition compares a floating variable that the increment or
    // the body steps.  Declared in the for header: the declaration is marked,
    // otherwise the reference in the condition.
    void note_float_counter(const Stmt *stmt) {
        const Expr *condition = nullptr;
        const Stmt *step = nullptr;
        const Stmt *body = nullptr;
        const Stmt *init = nullptr;
        if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            condition = loop->getCond();
            step = loop->getInc();
            body = loop->getBody();
            init = loop->getInit();
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            condition = loop->getCond();
            body = loop->getBody();
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) {
            condition = loop->getCond();
            body = loop->getBody();
        } else {
            return;
        }
        const DeclRefExpr *ref = compared_float(condition);
        if (ref == nullptr) return;
        const auto *var = cast<VarDecl>(ref->getDecl());
        if (!stepped(step, var) && !stepped(body, var)) return;
        if (const auto *declared = dyn_cast_or_null<DeclStmt>(init)) {
            for (const Decl *item : declared->decls()) {
                if (item == var) {
                    decls[static_cast<size_t>(decl_of(var))].shape = "float_loop_counter";
                    return;
                }
            }
        }
        pending_shape_[ref] = "float_loop_counter";
    }

    // C library functions whose result may be ignored: the printf family that
    // writes to stdout or to memory (the catalogue reports fprintf) and the
    // functions that return their first argument.
    static bool ignorable_result(const FunctionDecl *callee, const SourceManager &sm) {
        if (callee->getIdentifier() == nullptr) return false;
        const DeclContext *owner = callee->getDeclContext()->getRedeclContext();
        if (!owner->isTranslationUnit() && !callee->isInStdNamespace()) return false;
        // the C library's own functions: declared in a system header, or with
        // C linkage in any header (a C library put on the include path with
        // -I, as a pinned package cache does)
        SourceLocation spelled = sm.getSpellingLoc(callee->getFirstDecl()->getLocation());
        if (spelled.isInvalid() || (!sm.isInSystemHeader(spelled) && !callee->isExternC())) return false;
        static const char *const names[] = {
            "printf", "vprintf", "wprintf", "vwprintf", "sprintf", "snprintf", "vsprintf", "vsnprintf",
            "swprintf", "vswprintf",
            "memcpy", "memmove", "memset", "strcpy", "strncpy", "strcat", "strncat", "wmemcpy",
            "wmemmove", "wmemset", "wcscpy", "wcsncpy", "wcscat", "wcsncat"};
        StringRef name = callee->getName();
        for (const char *known : names) {
            if (name == known) return true;
        }
        return false;
    }

    // fprintf and its relatives writing to the console (stdout, stderr, or file
    // descriptor 1 or 2) are printf: their result may be dropped.  Written to
    // any other file, the result reports a failed write and is used.
    static bool console_output(const CallExpr *call, const FunctionDecl *callee, const SourceManager &sm) {
        if (callee->getIdentifier() == nullptr || call->getNumArgs() == 0) return false;
        if (!callee->getDeclContext()->getRedeclContext()->isTranslationUnit() && !callee->isInStdNamespace()) return false;
        SourceLocation spelled = sm.getSpellingLoc(callee->getFirstDecl()->getLocation());
        if (spelled.isInvalid() || (!sm.isInSystemHeader(spelled) && !callee->isExternC())) return false;
        StringRef name = callee->getName();
        const Expr *target = call->getArg(0)->IgnoreParenImpCasts();
        if (name == "fprintf" || name == "vfprintf" || name == "fwprintf" || name == "vfwprintf") {
            const auto *ref = dyn_cast<DeclRefExpr>(target);
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            return var != nullptr && var->getIdentifier() != nullptr && (var->getName() == "stdout" || var->getName() == "stderr");
        }
        if (name == "dprintf" || name == "vdprintf") {
            const auto *literal = dyn_cast<IntegerLiteral>(target);
            return literal != nullptr && (literal->getValue() == 1 || literal->getValue() == 2);
        }
        return false;
    }

    // The declaration context lies in namespace std (also std::chrono, an
    // inline namespace or a class of std): the C++ standard library.  Other C++
    // libraries in system headers (LLVM, yaml-cpp) are judged like project code.
    static bool in_std_library(const DeclContext *context) {
        for (const DeclContext *at = context; at != nullptr; at = at->getParent()) {
            if (at->isStdNamespace()) return true;
            if (const auto *space = dyn_cast<NamespaceDecl>(at); space != nullptr && space->getIdentifier() != nullptr &&
                space->getName() == "__gnu_cxx") {
                return true;
            }
        }
        return false;
    }

    // A call whose non-void result is thrown away: the call is an expression
    // statement (also as the body of if, while, for, case, a label, and the
    // first clause of a for header; not the third clause, not the last
    // statement of a GNU statement expression).  Overloaded operators, the
    // ignorable C library functions and builtins that are no library functions
    // are left out.
    bool unused_result(const CallExpr *call) {
        if (isa<CXXOperatorCallExpr>(call) || isa<UserDefinedLiteral>(call) || call->isTypeDependent()) return false;
        if (call->getType().isNull() || call->getType()->isVoidType()) return false;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee != nullptr) {
            unsigned builtin = callee->getBuiltinID();
            if (builtin != 0 && !context_.BuiltinInfo.isLibFunction(builtin) && !context_.BuiltinInfo.isPredefinedLibFunction(builtin)) return false;
            if (ignorable_result(callee, sm_) || console_output(call, callee, sm_)) return false;
            // The C++ standard library: only what it marks [[nodiscard]] (empty(),
            // not erase()).
            SourceLocation declared = sm_.getSpellingLoc(callee->getFirstDecl()->getLocation());
            bool library = declared.isValid() && sm_.isInSystemHeader(declared);
            const DeclContext *owner = callee->getDeclContext();
            bool cxx_library = library && context_.getLangOpts().CPlusPlus && in_std_library(owner);
            if (cxx_library && !callee->hasAttr<WarnUnusedResultAttr>() &&
                (!isa<CXXMethodDecl>(callee) || !cast<CXXMethodDecl>(callee)->getParent()->hasAttr<WarnUnusedResultAttr>())) {
                return false;
            }
        }
        DynTypedNode node = DynTypedNode::create(*static_cast<const Stmt *>(call));
        for (int depth = 0; depth < 8; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return false;
            const Stmt *parent = parents[0].get<Stmt>();
            const Stmt *self = node.get<Stmt>();
            if (parent == nullptr || self == nullptr) return false;
            if (isa<ParenExpr>(parent) || isa<ExprWithCleanups>(parent) || isa<CXXBindTemporaryExpr>(parent) ||
                isa<MaterializeTemporaryExpr>(parent) || isa<ConstantExpr>(parent)) {
                node = parents[0];
                continue;
            }
            if (const auto *block = dyn_cast<CompoundStmt>(parent)) {
                auto above = context_.getParents(*block);
                bool value_of_block = above.size() == 1 && above[0].get<StmtExpr>() != nullptr &&
                                      !block->body_empty() && block->body_back() == self;
                return !value_of_block;
            }
            if (const auto *branch = dyn_cast<IfStmt>(parent)) return branch->getThen() == self || branch->getElse() == self;
            if (const auto *loop = dyn_cast<WhileStmt>(parent)) return loop->getBody() == self;
            if (const auto *loop = dyn_cast<DoStmt>(parent)) return loop->getBody() == self;
            if (const auto *loop = dyn_cast<ForStmt>(parent)) return loop->getBody() == self || loop->getInit() == self;
            if (const auto *loop = dyn_cast<CXXForRangeStmt>(parent)) return loop->getBody() == self;
            if (const auto *label = dyn_cast<CaseStmt>(parent)) return label->getSubStmt() == self;
            if (const auto *label = dyn_cast<DefaultStmt>(parent)) return label->getSubStmt() == self;
            if (const auto *label = dyn_cast<LabelStmt>(parent)) return label->getSubStmt() == self;
            if (const auto *attributed = dyn_cast<AttributedStmt>(parent)) return attributed->getSubStmt() == self;
            return false;
        }
        return false;
    }

    static bool bit_operator(BinaryOperatorKind op) {
        return op == BO_Shl || op == BO_Shr || op == BO_And || op == BO_Or || op == BO_Xor;
    }

    // OC-0090: an operand of a binary operator that is itself a binary operator
    // written without parentheses, where && meets ||, or a shift or bitwise
    // operator meets a different binary operator (assignments and the comma
    // operator do not count).  The operand is marked mixed_precedence.
    void note_precedence(const BinaryOperator *outer) {
        BinaryOperatorKind op = outer->getOpcode();
        if (outer->isAssignmentOp() || op == BO_Comma || outer->isTypeDependent()) return;
        for (const Expr *side : {outer->getLHS(), outer->getRHS()}) {
            const auto *inner = dyn_cast<BinaryOperator>(side->IgnoreImpCasts());
            if (inner == nullptr || inner->isAssignmentOp() || inner->getOpcode() == BO_Comma) continue;
            BinaryOperatorKind sub = inner->getOpcode();
            if (sub == op) continue;
            bool logic = (op == BO_LAnd && sub == BO_LOr) || (op == BO_LOr && sub == BO_LAnd);
            bool bits = bit_operator(op) || bit_operator(sub);
            if (!logic && !bits) continue;
            // a macro argument or body may hold the operand: only report what
            // one file spells in one piece
            if (inner->getBeginLoc().isMacroID() != outer->getBeginLoc().isMacroID()) continue;
            add_pending(inner, "mixed_precedence");
        }
    }

    void add_pending(const Stmt *stmt, const char *shape) {
        std::string &pending = pending_shape_[stmt];
        pending = pending.empty() ? shape : pending + "," + shape;
    }

    // Shapes of one node are a comma-separated list.
    template <typename Rec> static void add_shape(Rec &rec, const std::string &shape) {
        if (shape.empty()) return;
        std::string list = "," + rec.shape + ",";
        if (list.find("," + shape + ",") != std::string::npos) return;
        rec.shape = rec.shape.empty() ? shape : rec.shape + "," + shape;
    }

    bool null_constant(const Expr *expr) {
        return expr->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull;
    }

    // A call of an allocator: malloc, calloc, realloc, a function marked with
    // the malloc or alloc_size attribute, or one whose name says alloc (the
    // project's wrappers).
    static bool allocation(const Expr *expr) {
        const auto *call = dyn_cast<CallExpr>(expr->IgnoreParenImpCasts());
        const FunctionDecl *callee = call == nullptr ? nullptr : call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return false;
        StringRef name = callee->getName();
        if (callee->hasAttr<AllocSizeAttr>() || callee->hasAttr<RestrictAttr>()) return true;
        // allocator wrappers (sqlite3_malloc, sqlite3DbMallocZero, k_malloc ...)
        return name.contains_insensitive("alloc");
    }

    // Does `part` lie at offset 0 of `whole`: its first member (any member of a
    // union), also nested?
    // A socket address of the system's sockets API (struct sockaddr, sockaddr_in,
    // sockaddr_in6, sockaddr_un, sockaddr_storage ...).  POSIX defines these
    // structures to be passed to bind, connect, accept and getnameinfo through a
    // struct sockaddr pointer, so converting between them is the interface, not a
    // type pun.
    bool socket_address(QualType type) const {
        const RecordType *record = type->getAs<RecordType>();
        if (!record) return false;
        const RecordDecl *decl = record->getDecl();
        if (!decl->getIdentifier() || !decl->getName().starts_with("sockaddr")) return false;
        return sm_.isInSystemHeader(decl->getLocation());
    }

    static bool leading_member(QualType whole, QualType part, int depth) {
        if (depth > 8) return false;
        const RecordDecl *record = whole->getAsRecordDecl();
        if (record == nullptr || record->getDefinition() == nullptr) return false;
        record = record->getDefinition();
        for (const FieldDecl *field : record->fields()) {
            QualType held = field->getType().getCanonicalType().getUnqualifiedType();
            if (held == part || leading_member(held, part, depth + 1)) return true;
            if (!record->isUnion()) break;
        }
        return false;
    }

    // Is the type, as written, the typedef uintptr_t?
    static bool written_uintptr(QualType type) {
        while (const auto *alias = type->getAs<TypedefType>()) {
            if (alias->getDecl()->getName() == "uintptr_t") return true;
            type = alias->desugar();
        }
        return false;
    }

    // What one explicit cast does with pointers (several shapes can apply).
    void cast_shapes(const ExplicitCastExpr *cast, std::vector<std::string> &shapes) {
        if (cast->isTypeDependent() || cast->isValueDependent() || cast->getSubExpr()->isTypeDependent()) return;
        // a cast written by a macro of a system header (OpenSSL's
        // SSL_set_tlsext_host_name casts its argument to void *) is the
        // library's, not the project's
        SourceLocation written_at = cast->getBeginLoc();
        if (written_at.isMacroID() && sm_.isInSystemHeader(sm_.getSpellingLoc(written_at))) return;
        const Expr *operand = cast->getSubExprAsWritten();
        CastKind kind = cast->getCastKind();
        if (kind == CK_ToVoid || kind == CK_PointerToBoolean || null_constant(operand)) return;
        bool cxx = context_.getLangOpts().CPlusPlus;
        QualType from = operand->getType();
        QualType written = cast->getTypeAsWritten();
        if (from.isNull() || written.isNull() || from->isDependentType() || written->isDependentType()) return;
        if (from->isFunctionType() || from->isArrayType()) from = context_.getDecayedType(from);
        if (written->isReferenceType()) {
            QualType target = written->getPointeeType();
            if ((from.isConstQualified() && !target.isConstQualified()) ||
                (from.isVolatileQualified() && !target.isVolatileQualified())) {
                shapes.push_back("drop_qualifier");
            }
            return;
        }
        bool fn_from = from->isFunctionPointerType();
        bool fn_to = written->isFunctionPointerType();
        if (fn_from || fn_to) {
            if (context_.getCanonicalType(from).getUnqualifiedType() != context_.getCanonicalType(written).getUnqualifiedType()) {
                shapes.push_back("function_pointer_cast");
            }
            return;
        }
        if (from->isPointerType() && written->isPointerType()) {
            QualType source = from->getPointeeType();
            QualType target = written->getPointeeType();
            if ((source.isConstQualified() && !target.isConstQualified()) ||
                (source.isVolatileQualified() && !target.isVolatileQualified())) {
                shapes.push_back("drop_qualifier");
            }
            QualType plain_source = context_.getCanonicalType(source).getUnqualifiedType();
            QualType plain_target = context_.getCanonicalType(target).getUnqualifiedType();
            if (plain_source == plain_target) return;
            if (plain_source->isVoidType() || plain_target->isVoidType()) {
                if (!cxx && plain_source->isVoidType() && !allocation(operand)) shapes.push_back("void_to_object");
                return;
            }
            bool incomplete = (plain_source->isIncompleteType() && plain_source->isRecordType()) ||
                              (plain_target->isIncompleteType() && plain_target->isRecordType());
            if (incomplete) {
                if (!cxx) shapes.push_back("incomplete_cast");
                return;
            }
            if (kind != CK_BitCast) return;
            if (plain_target->isCharType() || plain_target->isStdByteType()) return;
            if (leading_member(plain_source, plain_target, 0) || leading_member(plain_target, plain_source, 0)) return;
            if (socket_address(plain_source) && socket_address(plain_target)) return;
            shapes.push_back("object_cast");
            return;
        }
        if (kind == CK_PointerToIntegral) {
            if (from->getPointeeType()->isVoidType()) {
                if (!cxx) shapes.push_back("void_arithmetic");
            } else if (!(cxx && written_uintptr(written))) {
                shapes.push_back("pointer_integer");
            }
        } else if (kind == CK_IntegralToPointer) {
            if (written->getPointeeType()->isVoidType()) {
                if (!cxx) shapes.push_back("void_arithmetic");
            } else if (!(cxx && written_uintptr(operand->IgnoreParens()->getType()))) {
                shapes.push_back("pointer_integer");
            }
        }
    }

    // A chain of explicit casts, `(int)(long)pointer`, is reported at its
    // outermost cast: the casts inside add their shapes there.
    void note_pointer_casts(const ExplicitCastExpr *cast, NodeRec &rec) {
        auto parents = context_.getParents(*cast);
        while (parents.size() == 1 && parents[0].get<ParenExpr>() != nullptr) parents = context_.getParents(parents[0]);
        if (parents.size() == 1 && parents[0].get<ExplicitCastExpr>() != nullptr) return;
        std::vector<std::string> shapes;
        for (const ExplicitCastExpr *link = cast; link != nullptr;
             link = dyn_cast<ExplicitCastExpr>(link->getSubExprAsWritten()->IgnoreParens())) {
            cast_shapes(link, shapes);
        }
        for (const std::string &shape : shapes) add_shape(rec, shape);
    }

    // C: a string literal stored through a pointer to non-const char: assigned,
    // initialised (also in a braced list), passed (not to a function declared in a
    // system header) or returned.  The literal is marked literal_to_mutable.
    void note_literal_to_mutable(const ImplicitCastExpr *cast) {
        if (context_.getLangOpts().CPlusPlus || cast->getCastKind() != CK_ArrayToPointerDecay) return;
        const auto *literal = dyn_cast<StringLiteral>(cast->getSubExpr()->IgnoreParens());
        if (literal == nullptr) return;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Stmt *>(cast));
        const Expr *top = cast;
        for (int depth = 0; depth < 8; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return;
            const auto *above = parents[0].get<ImplicitCastExpr>();
            if (above == nullptr) break;
            top = above;
            node = parents[0];
        }
        QualType held = top->getType();
        if (!held->isPointerType() || held->getPointeeType().isConstQualified()) return;
        auto parents = context_.getParents(node);
        if (parents.size() != 1) return;
        bool stored = false;
        if (const auto *binary = parents[0].get<BinaryOperator>()) {
            stored = binary->getOpcode() == BO_Assign && binary->getRHS() == top;
        } else if (parents[0].get<VarDecl>() != nullptr || parents[0].get<InitListExpr>() != nullptr ||
                   parents[0].get<ReturnStmt>() != nullptr) {
            stored = true;
        } else if (const auto *call = parents[0].get<CallExpr>()) {
            const FunctionDecl *callee = call->getDirectCallee();
            stored = callee != nullptr && call->getCallee() != top;
            if (stored) {
                SourceLocation declared = sm_.getSpellingLoc(callee->getFirstDecl()->getLocation());
                if (declared.isInvalid() || sm_.isInSystemHeader(declared)) stored = false;
            }
            // a variadic argument keeps char *: the callee's format decides
            if (stored) {
                unsigned index = 0;
                for (; index < call->getNumArgs() && call->getArg(index) != top; ++index) {}
                if (index >= callee->getNumParams()) stored = false;
            }
        }
        if (stored) add_pending(literal, "literal_to_mutable");
    }

    // C: an implicit conversion of a void pointer to an object pointer (not of a
    // null pointer constant, not of malloc, calloc or realloc); the operand is marked.
    void note_implicit_cast(const ImplicitCastExpr *cast) {
        note_literal_to_mutable(cast);
        note_literal_null(cast);
        if (!context_.getLangOpts().CPlusPlus && cast->getCastKind() == CK_ArrayToPointerDecay &&
            isa<MemberExpr>(cast->getSubExpr()->IgnoreParens()) && temporary_base(cast->getSubExpr())) {
            add_pending(cast->getSubExpr()->IgnoreParens(), "temporary_decay");
        }
        if (context_.getLangOpts().CPlusPlus || cast->getCastKind() != CK_BitCast || cast->isTypeDependent()) return;
        QualType from = cast->getSubExpr()->getType();
        QualType to = cast->getType();
        if (!from->isPointerType() || !to->isPointerType() || to->isFunctionPointerType()) return;
        if (!from->getPointeeType()->isVoidType() || to->getPointeeType()->isVoidType()) return;
        if (null_constant(cast->getSubExpr()) || allocation(cast->getSubExpr())) return;
        const Expr *operand = without_implicit_casts(cast);
        std::string &pending = pending_shape_[operand];
        pending = pending.empty() ? "void_to_object" : pending + ",void_to_object";
    }

    // std::move (one argument) of a const object or of a temporary.
    void note_move(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || call->getNumArgs() != 1 || callee->getIdentifier() == nullptr ||
            callee->getName() != "move" || !callee->isInStdNamespace()) {
            return;
        }
        const Expr *arg = call->getArg(0);
        if (arg->isTypeDependent()) return;
        const Expr *inner = without_implicit_casts(arg);
        if (isa<MaterializeTemporaryExpr>(inner)) {
            pending_shape_[inner] = "move_rvalue";
        } else if (arg->getType().isConstQualified()) {
            pending_shape_[inner] = "move_const";
        }
    }

    // A #if or #elif whose condition uses a macro that expands to `defined`
    // (MacroRec kind condition).
    bool expands_to_defined(Preprocessor &pp, const IdentifierInfo *name, int depth,
                            std::set<const IdentifierInfo *> &seen) const {
        if (name == nullptr || depth > 16 || !seen.insert(name).second) return false;
        const MacroInfo *info = pp.getMacroInfo(name);
        if (info == nullptr) return false;
        for (const Token &tok : info->tokens()) {
            const IdentifierInfo *word = tok.getIdentifierInfo();
            if (word == nullptr) continue;
            if (word->getName() == "defined") return true;
            if (expands_to_defined(pp, word, depth + 1, seen)) return true;
        }
        return false;
    }

    void note_condition(Preprocessor &pp, SourceLocation loc, SourceRange condition) {
        if (!user_file_loc(loc) || condition.isInvalid()) return;
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(sm_.getExpansionLoc(condition.getBegin()));
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(at.first, &invalid);
        if (invalid || at.second > buffer.size()) return;
        size_t end = at.second;
        while (end < buffer.size() && (buffer[end] != '\n' || (end > 0 && buffer[end - 1] == '\\'))) ++end;
        // The raw lexer needs a NUL after its end: lex a copy, placed at the condition.
        std::string text = buffer.substr(at.second, end - at.second).str();
        Lexer raw(sm_.getExpansionLoc(condition.getBegin()), pp.getLangOpts(), text.c_str(), text.c_str(),
                  text.c_str() + text.size());
        raw.SetCommentRetentionState(false);
        std::vector<Token> tokens;
        Token tok;
        while (true) {
            raw.LexFromRawLexer(tok);
            if (tok.is(tok::eof)) break;
            tokens.push_back(tok);
        }
        note_defined_macro(pp, tokens);
        note_undefined_identifier(pp, tokens);
        note_number_condition(pp, tokens);
    }

    // A macro used in the condition that expands to `defined` (kind condition).
    void note_defined_macro(Preprocessor &pp, const std::vector<Token> &tokens) {
        int after_defined = 0;
        for (const Token &tok : tokens) {
            if (tok.is(tok::raw_identifier)) {
                llvm::StringRef word = tok.getRawIdentifier();
                if (word == "defined") { after_defined = 2; continue; }
                if (after_defined == 0) {
                    std::set<const IdentifierInfo *> seen;
                    const IdentifierInfo *name = pp.getIdentifierInfo(word);
                    if (expands_to_defined(pp, name, 0, seen)) {
                        MacroRec rec = directive_rec("condition", pp, tok);
                        rec.name = word.str();
                        rec.loc = SourceLocation();
                        macros.push_back(rec);
                        return;
                    }
                }
                after_defined = 0;
                continue;
            }
            after_defined = tok.is(tok::l_paren) && after_defined == 2 ? 1 : 0;
        }
    }

    static bool operator_word(llvm::StringRef word, const LangOptions &lang) {
        if (lang.CPlusPlus || lang.C23) {
            if (word == "true" || word == "false") return true;
        }
        if (!lang.CPlusPlus) return false;
        static const char *const words[] = {"and", "and_eq", "bitand", "bitor", "compl", "not",
                                            "not_eq", "or", "or_eq", "xor", "xor_eq"};
        for (const char *known : words) {
            if (word == known) return true;
        }
        return false;
    }

    // An identifier of the condition that is no macro and not the operand of
    // `defined` (kind undefined_condition, the first one).  Conditions with &&, ||
    // or ?: are left alone: their short circuit may never evaluate it.  The
    // arguments of anything called (__has_include, __has_attribute, a
    // function-like macro) are skipped.
    void note_undefined_identifier(Preprocessor &pp, const std::vector<Token> &tokens) {
        const LangOptions &lang = pp.getLangOpts();
        for (const Token &tok : tokens) {
            if (tok.isOneOf(tok::ampamp, tok::pipepipe, tok::question)) return;
            if (tok.is(tok::raw_identifier)) {
                llvm::StringRef word = tok.getRawIdentifier();
                if (lang.CPlusPlus && (word == "and" || word == "or")) return;
            }
        }
        for (size_t idx = 0; idx < tokens.size(); ++idx) {
            const Token &tok = tokens[idx];
            if (!tok.is(tok::raw_identifier)) continue;
            llvm::StringRef word = tok.getRawIdentifier();
            if (word == "defined") {
                ++idx;
                if (idx < tokens.size() && tokens[idx].is(tok::l_paren)) ++idx;
                continue;
            }
            if (idx + 1 < tokens.size() && tokens[idx + 1].is(tok::l_paren)) {
                int depth = 0;
                for (++idx; idx < tokens.size(); ++idx) {
                    if (tokens[idx].is(tok::l_paren)) ++depth;
                    if (tokens[idx].is(tok::r_paren) && --depth == 0) break;
                }
                continue;
            }
            if (operator_word(word, lang) || pp.isMacroDefined(word)) continue;
            MacroRec rec = directive_rec("undefined_condition", pp, tok);
            rec.name = word.str();
            rec.loc = SourceLocation();
            macros.push_back(rec);
            return;
        }
    }

    // The value of an integer literal token, -1 if it is not one.
    static long long literal_value(llvm::StringRef text) {
        while (!text.empty() && std::strchr("uUlL", text.back()) != nullptr) text = text.drop_back();
        unsigned long long value = 0;
        if (text.empty() || text.getAsInteger(0, value) || value > (1ULL << 62)) return -1;
        return static_cast<long long>(value);
    }

    // A condition that is one integer literal, or one object-like macro whose
    // replacement is (through other such macros) one integer literal, with a
    // value other than 0 or 1 (kind number_condition, name the literal).
    void note_number_condition(Preprocessor &pp, const std::vector<Token> &tokens) {
        size_t first = 0;
        size_t last = tokens.size();
        while (last >= first + 3 && tokens[first].is(tok::l_paren) && tokens[last - 1].is(tok::r_paren)) {
            ++first;
            --last;
        }
        if (last != first + 1) return;
        const Token &only = tokens[first];
        std::string spelled;
        if (only.is(tok::numeric_constant)) {
            spelled = std::string(only.getLiteralData(), only.getLength());
        } else if (only.is(tok::raw_identifier)) {
            const IdentifierInfo *name = pp.getIdentifierInfo(only.getRawIdentifier());
            for (int depth = 0; depth < 8 && spelled.empty(); ++depth) {
                const MacroInfo *info = name == nullptr ? nullptr : pp.getMacroInfo(name);
                if (info == nullptr || info->isFunctionLike() || info->getNumTokens() != 1) return;
                const Token &body = info->getReplacementToken(0);
                if (body.is(tok::numeric_constant)) {
                    spelled = pp.getSpelling(body);
                } else if (body.is(tok::identifier)) {
                    name = body.getIdentifierInfo();
                } else {
                    return;
                }
            }
        } else {
            return;
        }
        long long value = literal_value(spelled);
        if (value < 0 || value == 0 || value == 1) return;
        MacroRec rec = directive_rec("number_condition", pp, only);
        rec.name = spelled;
        rec.loc = SourceLocation();
        macros.push_back(rec);
    }

    // Is `loc` (or a macro it comes from) the expansion of the macro errno?
    bool from_errno(SourceLocation loc) const { return from_macro_named(loc, "errno"); }

    bool from_macro_named(SourceLocation loc, llvm::StringRef name) const {
        while (loc.isMacroID()) {
            if (Lexer::getImmediateMacroName(loc, sm_, context_.getLangOpts()) == name) return true;
            loc = sm_.getImmediateMacroCallerLoc(loc);
        }
        return false;
    }

    // 0 or NULL in C++: the first implicit conversion above it (parentheses
    // skipped) tells a null pointer from an integer use (an integral conversion).
    const char *null_shape(const Expr *expr) {
        if (!context_.getLangOpts().CPlusPlus) return nullptr;
        bool null_macro = isa<GNUNullExpr>(expr) || from_macro_named(expr->getBeginLoc(), "NULL");
        const auto *literal = dyn_cast<IntegerLiteral>(expr);
        if (!null_macro && (literal == nullptr || literal->getValue() != 0)) return nullptr;
        // Only a 0 or NULL the user wrote: a constant from the body of another
        // macro (SIG_DFL, RTLD_DEFAULT, a library call wrapped in a macro) is not.
        if (expr->getBeginLoc().isMacroID()) {
            SourceLocation written = sm_.getFileLoc(expr->getBeginLoc());
            llvm::SmallString<16> buffer;
            llvm::StringRef token = Lexer::getSpelling(written, buffer, sm_, context_.getLangOpts());
            bool number = !token.empty() && token[0] >= '0' && token[0] <= '9';
            if (token != "NULL" && !number) return nullptr;
        }
        DynTypedNode node = DynTypedNode::create(*expr);
        for (int depth = 0; depth < 8; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return nullptr;
            node = parents[0];
            if (node.get<ParenExpr>() != nullptr) continue;
            if (const auto *cast = node.get<ImplicitCastExpr>()) {
                if (cast->getCastKind() == CK_NullToPointer || cast->getCastKind() == CK_NullToMemberPointer) {
                    return "null_pointer";
                }
                CastKind kind = cast->getCastKind();
                bool integral = kind == CK_IntegralCast || kind == CK_IntegralToBoolean ||
                                kind == CK_IntegralToFloating;
                return null_macro && integral ? "null_integer" : nullptr;
            }
            break;
        }
        // No conversion: an integer of NULL's own type, or a dependent use in a
        // template whose type is not known; neither is reported.
        return nullptr;
    }

    // The class a pointer or reference type refers to.
    static const CXXRecordDecl *pointed_class(QualType type) {
        if (type.isNull() || type->isDependentType()) return nullptr;
        if (type->isPointerType()) type = type->getPointeeType();
        else type = type.getNonReferenceType();
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        return record != nullptr && record->hasDefinition() ? record->getDefinition() : nullptr;
    }

    // Downcasts (0253) and casts from a virtual base (0252).
    void note_cast(const ExplicitCastExpr *cast, NodeRec &rec) {
        if (cast->isTypeDependent() || cast->getSubExpr()->isTypeDependent()) return;
        const Expr *operand = cast->getSubExprAsWritten();
        QualType from = operand->getType();
        QualType to = cast->getTypeAsWritten();
        if (to->isPointerType() != from->isPointerType() && !to->isReferenceType()) return;
        const CXXRecordDecl *base = pointed_class(from);
        const CXXRecordDecl *derived = pointed_class(to);
        if (base == nullptr || derived == nullptr || base == derived || !derived->isDerivedFrom(base)) return;
        bool reinterpret = isa<CXXReinterpretCastExpr>(cast);
        if (reinterpret || isa<CStyleCastExpr>(cast)) {
            if (derived->isVirtuallyDerivedFrom(base)) {
                pending_shape_[without_implicit_casts(operand)] = "virtual_base_cast";
                return;
            }
        }
        if (!reinterpret && base->isPolymorphic() &&
            (isa<CXXStaticCastExpr>(cast) || isa<CXXDynamicCastExpr>(cast) || isa<CStyleCastExpr>(cast))) {
            rec.shape = "polymorphic_downcast";
        }
    }

    // == or != with the address of a virtual member function on one side.
    void note_member_compare(const BinaryOperator *binary, NodeRec &rec) {
        if (!binary->isEqualityOp() || binary->isTypeDependent()) return;
        auto virtual_address = [](const Expr *side) {
            const auto *address = dyn_cast<UnaryOperator>(side->IgnoreParenImpCasts());
            if (address == nullptr || address->getOpcode() != UO_AddrOf) return false;
            const auto *ref = dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParens());
            const auto *method = ref != nullptr ? dyn_cast<CXXMethodDecl>(ref->getDecl()) : nullptr;
            return method != nullptr && method->isVirtual();
        };
        auto null_constant = [this](const Expr *side) {
            return !side->isValueDependent() &&
                   side->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull;
        };
        const Expr *left = binary->getLHS();
        const Expr *right = binary->getRHS();
        if ((virtual_address(left) && !null_constant(right)) || (virtual_address(right) && !null_constant(left))) {
            rec.shape = "virtual_member_compare";
        }
    }

    bool is_errno(const Expr *expr) const {
        return expr != nullptr && from_errno(expr->IgnoreParenImpCasts()->getBeginLoc()) &&
               from_errno(expr->getBeginLoc());
    }

    // The writes of errno (NodeRec.errno_write); variables saved from errno are kept
    // so that restoring them is no finding.
    bool errno_write(const Stmt *stmt) {
        if (const auto *declared = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : declared->decls()) {
                const auto *var = dyn_cast<VarDecl>(one);
                if (var != nullptr && var->getInit() != nullptr && is_errno(var->getInit())) errno_saved_.insert(var);
            }
            return false;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            return unary->isIncrementDecrementOp() && is_errno(unary->getSubExpr());
        }
        const auto *binary = dyn_cast<BinaryOperator>(stmt);
        if (binary == nullptr || !binary->isAssignmentOp()) return false;
        const Expr *value = binary->getRHS()->IgnoreParenImpCasts();
        if (!is_errno(binary->getLHS())) {
            const auto *target = dyn_cast<DeclRefExpr>(binary->getLHS()->IgnoreParenImpCasts());
            if (binary->getOpcode() == BO_Assign && target != nullptr && is_errno(binary->getRHS())) {
                if (const auto *var = dyn_cast<VarDecl>(target->getDecl())) errno_saved_.insert(var);
            }
            return false;
        }
        if (binary->isCompoundAssignmentOp()) return true;
        if (value->isValueDependent() || is_errno(binary->getRHS())) return false;
        Expr::EvalResult result;
        if (value->EvaluateAsInt(result, context_) && result.Val.getInt() == 0) return false;
        const auto *source = dyn_cast<DeclRefExpr>(value);
        if (source != nullptr) {
            const auto *var = dyn_cast<VarDecl>(source->getDecl());
            if (var != nullptr && errno_saved_.count(var) > 0) return false;
        }
        return true;
    }

    // The class type a handler catches, or the class a caught pointer points to.
    static const CXXRecordDecl *caught_class(QualType type, bool &pointer) {
        if (type.isNull() || type->isDependentType()) return nullptr;
        type = type.getNonReferenceType();
        pointer = type->isPointerType();
        if (pointer) type = type->getPointeeType();
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        return record != nullptr && record->hasDefinition() ? record->getDefinition() : nullptr;
    }

    // The handlers of a try block that a former handler of a public, unambiguous
    // base class makes unreachable.
    void note_shadowed_handlers(const CXXTryStmt *attempt) {
        for (unsigned later = 1; later < attempt->getNumHandlers(); ++later) {
            bool later_pointer = false;
            const CXXRecordDecl *derived = caught_class(attempt->getHandler(later)->getCaughtType(), later_pointer);
            if (derived == nullptr) continue;
            for (unsigned former = 0; former < later; ++former) {
                bool former_pointer = false;
                const CXXRecordDecl *base = caught_class(attempt->getHandler(former)->getCaughtType(), former_pointer);
                if (base == nullptr || former_pointer != later_pointer || base == derived) continue;
                CXXBasePaths paths(/*FindAmbiguities=*/true, /*RecordPaths=*/true, /*DetectVirtual=*/false);
                if (!derived->isDerivedFrom(base, paths)) continue;
#if CLANG_VERSION_MAJOR >= 22
                CanQualType base_type = context_.getCanonicalTagType(base);
#else
                CanQualType base_type = context_.getCanonicalType(context_.getRecordType(base));
#endif
                if (paths.isAmbiguous(base_type)) continue;
                bool open = false;
                for (const CXXBasePath &path : paths) open = open || path.Access == AS_public;
                if (!open) continue;
                shadowed_handlers_.insert(attempt->getHandler(later));
                break;
            }
        }
    }

    // Where the class name of a caught type is written.
    SourceLocation caught_name_loc(const VarDecl *caught) const {
        const TypeSourceInfo *written = caught->getTypeSourceInfo();
        if (written == nullptr) return SourceLocation();
        TypeLoc loc = written->getTypeLoc();
        while (true) {
            if (auto qualified = loc.getAs<QualifiedTypeLoc>()) { loc = qualified.getUnqualifiedLoc(); continue; }
            if (auto reference = loc.getAs<ReferenceTypeLoc>()) { loc = reference.getPointeeLoc(); continue; }
            if (auto pointer = loc.getAs<PointerTypeLoc>()) { loc = pointer.getPointeeLoc(); continue; }
#if CLANG_VERSION_MAJOR < 22
            if (auto elaborated = loc.getAs<ElaboratedTypeLoc>()) { loc = elaborated.getNamedTypeLoc(); continue; }
#endif
            break;
        }
        if (auto tag = loc.getAs<TagTypeLoc>()) return tag.getNameLoc();
        if (auto special = loc.getAs<TemplateSpecializationTypeLoc>()) return special.getTemplateNameLoc();
        return loc.getBeginLoc();
    }

    // The scope a #define or #undef sits in: the innermost function body, class or
    // namespace whose braces enclose it (expansion positions, one file).
    void note_scope(const Decl *decl) {
        SourceRange range;
        const char *kind = nullptr;
        if (decl->isImplicit()) return;
        if (const auto *space = dyn_cast<NamespaceDecl>(decl)) {
            range = SourceRange(space->getBeginLoc(), space->getRBraceLoc());
            kind = "namespace";
        } else if (const auto *record = dyn_cast<RecordDecl>(decl)) {
            if (!record->isThisDeclarationADefinition()) return;
            range = record->getBraceRange();
            kind = "class";
        } else if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (!fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr) return;
            range = fn->getBody()->getSourceRange();
            kind = "function";
        } else {
            return;
        }
        SourceLocation first = sm_.getExpansionLoc(range.getBegin());
        SourceLocation last = sm_.getExpansionLoc(range.getEnd());
        if (first.isInvalid() || last.isInvalid()) return;
        std::pair<FileID, unsigned> from = sm_.getDecomposedLoc(first);
        std::pair<FileID, unsigned> upto = sm_.getDecomposedLoc(last);
        if (from.first != upto.first || upto.second <= from.second) return;
        scopes_.push_back({from.first, from.second, upto.second, kind});
    }

    void finish_scopes() {
        for (MacroRec &rec : macros) {
            if ((rec.kind != "define" && rec.kind != "undef") || rec.loc.isInvalid()) continue;
            std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(sm_.getExpansionLoc(rec.loc));
            unsigned best = ~0u;
            for (const ScopeRange &scope : scopes_) {
                if (scope.fid != at.first || at.second <= scope.begin || at.second >= scope.end) continue;
                if (scope.end - scope.begin < best) {
                    best = scope.end - scope.begin;
                    rec.scope = scope.kind;
                }
            }
        }
    }

    // The alignas specifiers written on the declaration, in source order.
    void note_alignment(const NamedDecl *decl, DeclRec &rec) {
        std::vector<const AlignedAttr *> written;
        for (const auto *attr : decl->specific_attrs<AlignedAttr>()) {
            if (attr->isInherited() || attr->isImplicit() || !attr->isAlignas()) continue;
            written.push_back(attr);
        }
        std::sort(written.begin(), written.end(), [this](const AlignedAttr *left, const AlignedAttr *right) {
            return sm_.isBeforeInTranslationUnit(left->getLocation(), right->getLocation());
        });
        rec.align_count = static_cast<int>(written.size());
        if (written.size() > 1) rec.second_align_pos = pos_of(sm_.getExpansionLoc(written[1]->getLocation()));
        for (const AlignedAttr *attr : written) {
            if (!attr->isAlignmentExpr() || attr->getAlignmentExpr() == nullptr) continue;
            const Expr *value = attr->getAlignmentExpr();
            if (value->isValueDependent()) continue;
            std::optional<llvm::APSInt> known = value->getIntegerConstantExpr(context_);
            if (known && known->isZero()) {
                rec.zero_align_pos = pos_of(sm_.getExpansionLoc(value->getBeginLoc()));
                break;
            }
        }
    }

    // Where a function definition starts and ends, and the tokens of its body as
    // written (the source text between the braces, macros not expanded).
    void measure_body(const FunctionDecl *fn, DeclRec &rec) {
        SourceLocation begin = fn->getOuterLocStart();
        if (const FunctionTemplateDecl *pattern = fn->getDescribedFunctionTemplate()) {
            if (pattern->getBeginLoc().isValid()) begin = pattern->getBeginLoc();
        }
        const Stmt *body = fn->getBody();
        SourceLocation open = sm_.getExpansionLoc(body->getBeginLoc());
        SourceLocation close = sm_.getExpansionRange(body->getEndLoc()).getEnd();
        rec.def_begin = pos_of(sm_.getExpansionLoc(begin));
        rec.body_end = pos_of(close);
        if (open.isInvalid() || close.isInvalid()) return;
        std::pair<FileID, unsigned> first = sm_.getDecomposedLoc(open);
        std::pair<FileID, unsigned> last = sm_.getDecomposedLoc(close);
        if (first.first != last.first || first.second > last.second) return;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(first.first, &invalid);
        if (invalid) return;
        Lexer lexer(sm_.getLocForStartOfFile(first.first), context_.getLangOpts(), buffer.begin(),
                    buffer.begin() + first.second, buffer.end());
        int count = 0;
        Token tok;
        while (true) {
            lexer.LexFromRawLexer(tok);
            if (tok.is(tok::eof)) break;
            if (sm_.getFileOffset(tok.getLocation()) > last.second) break;
            ++count;
        }
        rec.body_tokens = count;
    }

    // OC-0295: whether this unit instantiates the template ("" for no template).
    // Any specialisation counts for function and class templates; a member
    // function of a class template counts when one of its instantiations has a
    // definition.
    static std::string template_state(const NamedDecl *decl) {
        if (const auto *function = dyn_cast<FunctionTemplateDecl>(decl)) {
            if (!function->isThisDeclarationADefinition()) return "";
            const auto *call = dyn_cast<CXXMethodDecl>(function->getTemplatedDecl());
            if (call != nullptr && call->getParent()->isLambda()) return "";
            if (!function->specializations().empty()) return "used";
            // a member template of a class template: its specialisations hang off
            // the member templates of the class's instantiations
            const ClassTemplateDecl *outer = call != nullptr ? call->getParent()->getDescribedClassTemplate() : nullptr;
            if (outer == nullptr) return "unused";
            for (const ClassTemplateSpecializationDecl *special : outer->specializations()) {
                for (const Decl *member : special->decls()) {
                    const auto *made = dyn_cast<FunctionTemplateDecl>(member);
                    if (made == nullptr || made->specializations().empty()) continue;
                    const FunctionTemplateDecl *origin = made->getInstantiatedFromMemberTemplate();
                    if (origin != nullptr && origin->getCanonicalDecl() == function->getCanonicalDecl()) return "used";
                }
            }
            return "unused";
        }
        if (const auto *klass = dyn_cast<ClassTemplateDecl>(decl)) {
            if (!klass->isThisDeclarationADefinition()) return "";
            return klass->specializations().empty() ? "unused" : "used";
        }
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr || method->getDescribedFunctionTemplate() != nullptr || !method->doesThisDeclarationHaveABody()) return "";
        const auto *owner = dyn_cast<CXXRecordDecl>(method->getParent());
        if (owner == nullptr) return "";
        const ClassTemplateDecl *described = owner->getDescribedClassTemplate();
        if (described == nullptr) return "";
        for (const ClassTemplateSpecializationDecl *special : described->specializations()) {
            for (const Decl *member : special->decls()) {
                const auto *made = dyn_cast<CXXMethodDecl>(member);
                if (made == nullptr) continue;
                const FunctionDecl *origin = made->getInstantiatedFromMemberFunction();
                if (origin != nullptr && origin->getCanonicalDecl() == method->getCanonicalDecl() && made->isDefined()) return "used";
            }
        }
        return "unused";
    }

    // Phase 2 facts of a function or variable with external linkage (doc/ir.md
    // section 8): the link name, the canonical type and the attributes that let
    // code outside the scanned C and C++ source define or use it.
    void fill_link_facts(const NamedDecl *decl, DeclRec &rec) {
        const auto *value = dyn_cast<ValueDecl>(decl);
        if (value == nullptr) return;
        if (const auto *label = decl->getAttr<AsmLabelAttr>()) {
            rec.link_name = label->getLabel().str();
        } else if (!context_.getLangOpts().CPlusPlus) {
            rec.link_name = decl->getNameAsString();
        } else if (decl->isTemplated() || isa<CXXConstructorDecl>(decl) || isa<CXXDestructorDecl>(decl) ||
                   !decl->getDeclContext()->getRedeclContext()->isFileContext() && !isa<CXXMethodDecl>(decl) &&
                   !(isa<VarDecl>(decl) && cast<VarDecl>(decl)->isStaticDataMember())) {
            rec.link_name = decl->getQualifiedNameAsString();
        } else {
            if (!mangler_) mangler_.reset(context_.createMangleContext());
            if (mangler_->shouldMangleDeclName(decl)) {
                std::string text;
                llvm::raw_string_ostream stream(text);
                mangler_->mangleName(GlobalDecl(decl), stream);
                rec.link_name = stream.str();
            } else {
                rec.link_name = decl->getNameAsString();
            }
        }
        QualType type = value->getType();
        if (!type.isNull()) {
            PrintingPolicy policy(context_.getLangOpts());
            policy.SuppressTagKeyword = false;
            rec.type_key = type.getCanonicalType().getAsString(policy);
        }
        rec.is_weak = decl->hasAttr<WeakAttr>() || decl->hasAttr<WeakRefAttr>() || decl->hasAttr<WeakImportAttr>() ||
                      decl->hasAttr<AliasAttr>();
        rec.outside_use = decl->hasAttr<UsedAttr>() || decl->hasAttr<RetainAttr>() || decl->hasAttr<ConstructorAttr>() ||
                          decl->hasAttr<DestructorAttr>() || decl->hasAttr<SectionAttr>() || decl->hasAttr<DLLExportAttr>();
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            rec.tentative = !context_.getLangOpts().CPlusPlus &&
                            var->isThisDeclarationADefinition() == VarDecl::TentativeDefinition;
        }
    }

    // A definition that every translation unit including it would repeat: external
    // linkage, not inline, not a template or inside one, not deleted or defaulted,
    // not weak, not a C tentative definition, not a template specialization.
    static bool odr_definition(const NamedDecl *decl) {
        if (decl->isTemplated() || decl->hasAttr<WeakAttr>() || decl->hasAttr<SelectAnyAttr>()) return false;
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (!fn->isThisDeclarationADefinition() || fn->isInlined() || fn->isDeleted() || fn->isDefaulted()) return false;
            if (fn->getTemplateSpecializationKind() != TSK_Undeclared || isa<CXXDeductionGuideDecl>(fn)) return false;
            if (fn->hasAttr<GNUInlineAttr>()) return false;
            return fn->hasExternalFormalLinkage();
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            if (isa<ParmVarDecl>(var) || var->isLocalVarDeclOrParm()) return false;
            if (var->isThisDeclarationADefinition() != VarDecl::Definition) return false;
            if (var->isInline() || var->isConstexpr()) return false;
            if (var->getTemplateSpecializationKind() != TSK_Undeclared) return false;
            return var->hasExternalFormalLinkage();
        }
        return false;
    }

    // `T (name);` in a function: parsed as a declaration of `name`, although it
    // reads as a conversion of `name` to T.
    static bool paren_declarator(const VarDecl *var) {
        if (isa<ParmVarDecl>(var) || !var->isLocalVarDecl()) return false;
        TypeSourceInfo *info = var->getTypeSourceInfo();
        if (info == nullptr) return false;
        TypeLoc loc = info->getTypeLoc();
        if (auto qualified = loc.getAs<QualifiedTypeLoc>()) loc = qualified.getUnqualifiedLoc();
        auto paren = loc.getAs<ParenTypeLoc>();
        if (!paren) return false;
        TypeLoc inner = paren.getInnerLoc();
        if (auto qualified = inner.getAs<QualifiedTypeLoc>()) inner = qualified.getUnqualifiedLoc();
        if (inner.getAs<PointerTypeLoc>() || inner.getAs<ReferenceTypeLoc>() || inner.getAs<MemberPointerTypeLoc>() ||
            inner.getAs<ParenTypeLoc>() || inner.getAs<ArrayTypeLoc>() || inner.getAs<FunctionTypeLoc>() ||
            inner.getAs<BlockPointerTypeLoc>()) {
            return false;
        }
        const Expr *init = var->getInit();
        if (init == nullptr) return true;
        const auto *construct = dyn_cast<CXXConstructExpr>(init);
        return construct != nullptr && construct->getNumArgs() == 0 && construct->getParenOrBraceRange().isInvalid();
    }

    // The sub-statements of a statement, by the node they will get: an implicit
    // cast is not recorded, so its operand stands for it.
    void note_roles(const Stmt *stmt) {
        auto mark = [&](const Stmt *body, const char *role) {
            if (body == nullptr) return;
            if (const auto *cast = dyn_cast<ImplicitCastExpr>(body)) body = cast->IgnoreImpCasts();
            roles_[body] = role;
        };
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            mark(branch->getThen(), "then");
            mark(branch->getElse(), "else");
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            mark(loop->getBody(), "body");
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) {
            mark(loop->getBody(), "body");
        } else if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            mark(loop->getBody(), "body");
            mark(loop->getInit(), "init");
            mark(loop->getInc(), "step");
        } else if (const auto *loop = dyn_cast<CXXForRangeStmt>(stmt)) {
            mark(loop->getBody(), "body");
            mark(loop->getInit(), "init");
        } else if (const auto *choice = dyn_cast<SwitchStmt>(stmt)) {
            mark(choice->getBody(), "body");
            mark(choice->getInit(), "init");
        }
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) mark(branch->getInit(), "init");
    }

    // The first backslash-newline after `from` on the same logical line.
    Pos first_splice(SourceLocation from) {
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(from);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(at.first, &invalid);
        if (invalid) return Pos();
        for (unsigned offset = at.second; offset < buffer.size(); ++offset) {
            char ch = buffer[offset];
            if (ch == '\n') break;
            if (ch != '\\') continue;
            unsigned next = offset + 1;
            while (next < buffer.size() && (buffer[next] == ' ' || buffer[next] == '\t' || buffer[next] == '\r')) ++next;
            if (next < buffer.size() && buffer[next] == '\n') return pos_of(sm_.getComposedLoc(at.first, offset));
        }
        return Pos();
    }

    // A literal as written: the characters from its first to its last token in the
    // file that spells them; "" when they are not in one file (a token made by ##,
    // pieces of a string from different macros).
    std::string literal_spelling(const Stmt *stmt) const {
        SourceLocation begin = sm_.getSpellingLoc(stmt->getBeginLoc());
        SourceLocation end = sm_.getSpellingLoc(stmt->getEndLoc());
        if (begin.isInvalid() || end.isInvalid() || sm_.isWrittenInScratchSpace(begin)) return "";
        if (sm_.getFileID(begin) != sm_.getFileID(end)) return "";
        unsigned first = sm_.getFileOffset(begin);
        unsigned last = sm_.getFileOffset(end) + Lexer::MeasureTokenLength(end, sm_, context_.getLangOpts());
        if (last < first || last - first > 4096) return "";
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(sm_.getFileID(begin), &invalid);
        if (invalid || last > buffer.size()) return "";
        return buffer.slice(first, last).str();
    }

    // The character before `loc` on its line (spaces skipped), "" at the line start.
    std::string char_before(SourceLocation loc) const {
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (spelled.isInvalid() || sm_.isWrittenInScratchSpace(spelled)) return "";
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(spelled);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(at.first, &invalid);
        if (invalid) return "";
        for (unsigned back = std::min<unsigned>(at.second, static_cast<unsigned>(buffer.size())); back > 0; --back) {
            char ch = buffer[back - 1];
            if (ch == '\n') return "";
            if (ch != ' ' && ch != '\t' && ch != '\r') return std::string(1, ch);
        }
        return "";
    }

    // The leftmost token of the declarator: the first *, &, ( or the name.
    SourceLocation declarator_start(const DeclaratorDecl *decl) const {
        SourceLocation start = decl->getLocation();
        TypeSourceInfo *info = decl->getTypeSourceInfo();
        if (info == nullptr || start.isInvalid()) return start;
        auto earlier = [&](SourceLocation loc) {
            if (loc.isValid() && loc.isFileID() == start.isFileID() &&
                sm_.isBeforeInTranslationUnit(loc, start) &&
                sm_.isBeforeInTranslationUnit(decl->getBeginLoc(), loc)) {
                start = loc;
            }
        };
        TypeLoc loc = info->getTypeLoc();
        for (int depth = 0; depth < 32 && !loc.isNull(); ++depth) {
            if (auto qualified = loc.getAs<QualifiedTypeLoc>()) {
                loc = qualified.getUnqualifiedLoc();
            } else if (auto pointer = loc.getAs<PointerTypeLoc>()) {
                earlier(pointer.getStarLoc());
                loc = pointer.getPointeeLoc();
            } else if (auto reference = loc.getAs<ReferenceTypeLoc>()) {
                earlier(reference.getSigilLoc());
                loc = reference.getPointeeLoc();
            } else if (auto member = loc.getAs<MemberPointerTypeLoc>()) {
                earlier(member.getStarLoc());
                loc = member.getPointeeLoc();
            } else if (auto paren = loc.getAs<ParenTypeLoc>()) {
                earlier(paren.getLParenLoc());
                loc = paren.getInnerLoc();
            } else if (auto array = loc.getAs<ArrayTypeLoc>()) {
                loc = array.getElementLoc();
            } else if (auto function = loc.getAs<FunctionTypeLoc>()) {
                loc = function.getReturnLoc();
            } else {
                break;
            }
        }
        return start;
    }

    // The first `restrict` (or __restrict, __restrict__) written in the declaration,
    // up to a function body or an initializer.  Spelled through a macro: the place
    // of the macro; not found: the name.
    Pos restrict_token(const NamedDecl *decl) {
        SourceLocation first = sm_.getExpansionLoc(decl->getBeginLoc());
        SourceLocation last = sm_.getExpansionLoc(decl->getEndLoc());
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (const Stmt *body = fn->getBody()) last = sm_.getExpansionLoc(body->getBeginLoc());
        } else if (const auto *var = dyn_cast<VarDecl>(decl)) {
            if (const Expr *init = var->getInit()) last = sm_.getExpansionLoc(init->getBeginLoc());
        }
        Pos fallback = pos_of(sm_.getExpansionLoc(decl->getLocation()));
        if (first.isInvalid() || last.isInvalid() || sm_.getFileID(first) != sm_.getFileID(last)) return fallback;
        FileID file = sm_.getFileID(first);
        unsigned upto = sm_.getFileOffset(last);
        llvm::StringRef buffer = sm_.getBufferData(file);
        Lexer lexer(sm_.getLocForStartOfFile(file), context_.getLangOpts(), buffer.begin(),
                    sm_.getCharacterData(first), buffer.end());
        Token tok;
        for (;;) {
            lexer.LexFromRawLexer(tok);
            if (tok.is(tok::eof) || sm_.getFileOffset(tok.getLocation()) > upto) break;
            if (tok.is(tok::raw_identifier)) {
                llvm::StringRef word = tok.getRawIdentifier();
                if (word == "restrict" || word == "__restrict" || word == "__restrict__") {
                    return pos_of(tok.getLocation());
                }
            }
        }
        return fallback;
    }

    // Is the declaration inside a template instantiation: an enclosing function
    // or class that is an instantiation (not the template itself)?
    static bool inside_instantiation(const Decl *decl) {
        for (const DeclContext *ctx = decl->getDeclContext(); ctx != nullptr; ctx = ctx->getParent()) {
            if (const auto *fn = dyn_cast<FunctionDecl>(ctx)) {
                if (fn->isTemplateInstantiation()) return true;
            } else if (const auto *record = dyn_cast<CXXRecordDecl>(ctx)) {
                TemplateSpecializationKind kind = record->getTemplateSpecializationKind();
                if (kind == TSK_ImplicitInstantiation || kind == TSK_ExplicitInstantiationDefinition ||
                    kind == TSK_ExplicitInstantiationDeclaration) return true;
            }
        }
        return false;
    }

    // Is the declared array bound written as a plain integer literal (not a
    // macro, not an expression)?
    static bool literal_array_bound(const DeclaratorDecl *decl) {
        TypeSourceInfo *info = decl->getTypeSourceInfo();
        if (info == nullptr) return false;
        TypeLoc loc = info->getTypeLoc();
        if (auto qualified = loc.getAs<QualifiedTypeLoc>()) loc = qualified.getUnqualifiedLoc();
        auto array = loc.getAs<ConstantArrayTypeLoc>();
        if (!array) return false;
        const Expr *size = array.getSizeExpr();
        if (size == nullptr) return false;
        size = size->IgnoreParenImpCasts();
        return isa<IntegerLiteral>(size) && !size->getBeginLoc().isMacroID();
    }

    // Does the function holding this local modify it, or let its address escape
    // (Clang's ExprMutationAnalyzer, conservative)?
    //
    // The analyzer looks at the innermost statement that holds the variable's
    // declaration (its block, or the for/if/while/switch of a condition
    // variable): the variable cannot be named outside it. A fresh analyzer over
    // the whole function body per question made a function with thousands of
    // locals in blocks of their own (AIML's registerBuiltins, 15000 lines)
    // quadratic, and the unit ran into the worker timeout. The answer is kept per
    // variable, and the analyzer of the last scope is kept with its memo: the
    // checks ask about the same variables again (OC-0388 up to four rounds).
    bool mutated_in_function(const VarDecl *var) {
        auto known = mutated_.find(var);
        if (known != mutated_.end()) return known->second;
        const Stmt *scope = mutation_scope(var);
        bool mutated = scope == nullptr || mutation_analyzer(scope).isMutated(var);
        mutated_.emplace(var, mutated);
        return mutated;
    }

    // The statement every use of a local lies in: the nearest enclosing statement
    // that is not its DeclStmt; the function body for parameters and when the
    // parent map gives no single answer (template instantiations).
    const Stmt *mutation_scope(const VarDecl *var) {
        const auto *fn = dyn_cast_or_null<FunctionDecl>(var->getParentFunctionOrMethod());
        const Stmt *body = fn == nullptr ? nullptr : fn->getBody();
        if (body == nullptr || isa<ParmVarDecl>(var)) return body;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Decl *>(var));
        for (int depth = 0; depth < 4; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return body;
            node = parents[0];
            const Stmt *stmt = node.get<Stmt>();
            if (stmt == nullptr) return body;
            if (!isa<DeclStmt>(stmt)) return stmt;
        }
        return body;
    }

    ExprMutationAnalyzer &mutation_analyzer(const Stmt *scope) {
        if (mutation_scope_ != scope || !mutation_analyzer_) {
            mutation_scope_ = scope;
            mutation_analyzer_ = std::make_unique<ExprMutationAnalyzer>(*scope, context_);
        }
        return *mutation_analyzer_;
    }

    static std::string storage_name(StorageClass storage) {
        switch (storage) {
        case SC_Static: return "static";
        case SC_Extern: return "extern";
        case SC_Register: return "register";
        case SC_Auto: return "auto";
        default: return "";
        }
    }

    // Is `restrict` written anywhere in this type: on it, a pointee, an array
    // element, a parameter or the result of a function type?
    static bool has_restrict(QualType type) {
        for (int depth = 0; depth < 16 && !type.isNull(); ++depth) {
            if (type.isRestrictQualified()) {
                return true;
            }
            const Type *ptr = type.getTypePtr();
            if (const auto *pointer = dyn_cast<PointerType>(ptr)) {
                type = pointer->getPointeeType();
            } else if (const auto *array = dyn_cast<ArrayType>(ptr)) {
                type = array->getElementType();
            } else if (const auto *proto = dyn_cast<FunctionProtoType>(ptr)) {
                for (QualType param : proto->getParamTypes()) {
                    if (has_restrict(param)) return true;
                }
                type = proto->getReturnType();
            } else if (const auto *paren = dyn_cast<ParenType>(ptr)) {
                type = paren->getInnerType();
            } else {
                return false;
            }
        }
        return false;
    }

    // A range the preprocessor skipped (#if not taken), kept by file as start
    // offsets; sorted by finish_files.
    void note_skipped(SourceRange range) {
        SourceLocation start = range.getBegin();
        if (start.isInvalid() || !start.isFileID()) return;
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(start);
        unsigned length = sm_.getFileOffset(range.getEnd()) >= at.second
                              ? sm_.getFileOffset(range.getEnd()) - at.second : 0;
        skipped_[at.first].push_back({at.second, at.second + length});
    }

    // Is the offset inside a skipped range of the file?
    bool offset_skipped(FileID fid, unsigned offset) const {
        auto known = skipped_.find(fid);
        if (known == skipped_.end()) return false;
        auto next = std::upper_bound(known->second.begin(), known->second.end(),
                                     std::make_pair(offset, ~0u));
        if (next == known->second.begin()) return false;
        --next;
        return offset >= next->first && offset <= next->second;
    }

    // Does the preprocessor skip any code between the two ends of `range`?
    bool skips_inside(SourceRange range) const {
        SourceLocation first = sm_.getExpansionLoc(range.getBegin());
        SourceLocation last = sm_.getExpansionLoc(range.getEnd());
        if (first.isInvalid() || last.isInvalid()) return false;
        std::pair<FileID, unsigned> from = sm_.getDecomposedLoc(first);
        std::pair<FileID, unsigned> upto = sm_.getDecomposedLoc(last);
        if (from.first != upto.first) return false;
        auto known = skipped_.find(from.first);
        if (known == skipped_.end()) return false;
        auto next = std::lower_bound(known->second.begin(), known->second.end(),
                                     std::make_pair(from.second, 0u));
        return next != known->second.end() && next->first <= upto.second;
    }

    // A file the preprocessor enters, so that headers with nothing else recorded
    // are known too.
    void note_entered(SourceLocation loc) {
        if (loc.isValid() && loc.isFileID()) {
            file_of(loc);
            note_include(loc);
        }
    }

    // An #include written by the user: name and body hold the header name as
    // written (`setjmp.h`, `<setjmp.h>`), pos the #, name_pos the < or ", defined_file_uid the file
    // entered.  A header name made by a macro is not recorded.
    void note_include(SourceLocation entered) {
        SourceLocation include = sm_.getIncludeLoc(sm_.getFileID(entered));
        if (include.isInvalid()) return;
        include = sm_.getExpansionLoc(include);
        if (!user_file_loc(include)) return;
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(include);
        llvm::StringRef buffer = sm_.getBufferData(at.first);
        unsigned start = std::min<unsigned>(at.second, static_cast<unsigned>(buffer.size()));
        while (start > 0 && buffer[start - 1] != '\n') --start;
        unsigned end = start;
        while (end < buffer.size() && buffer[end] != '\n') ++end;
        llvm::StringRef line = buffer.slice(start, end);
        size_t hash = line.find_first_not_of(" \t");
        if (hash == llvm::StringRef::npos || line[hash] != '#') return;
        llvm::StringRef rest = line.substr(hash + 1).ltrim(" \t");
        if (!rest.consume_front("include") && !rest.consume_front("import")) return;
        rest.consume_front("_next");
        rest = rest.ltrim(" \t");
        if (rest.empty() || (rest[0] != '<' && rest[0] != '"')) return;
        size_t stop = rest.find(rest[0] == '<' ? '>' : '"', 1);
        if (stop == llvm::StringRef::npos) return;
        MacroRec rec;
        rec.uid = static_cast<int>(macros.size());
        rec.kind = "include";
        rec.name = rest.substr(1, stop - 1).str();
        rec.body = rest.substr(0, stop + 1).str();
        rec.pos = pos_of(sm_.getComposedLoc(at.first, start + static_cast<unsigned>(hash)));
        rec.name_pos = pos_of(sm_.getComposedLoc(at.first, static_cast<unsigned>(rest.data() - buffer.data())));
        rec.defined_file_uid = file_of(entered);
        macros.push_back(rec);
    }

    // A macro of a system header expanded in the user's code: pos is where its name
    // is spelled (in a macro body of the user: that body), name_pos the expansion in
    // the file.  Macros of the user are not recorded; there are too many.
    void note_expansion(Preprocessor &pp, const Token &name, const MacroDefinition &definition,
                        const MacroArgs *args) {
        const MacroInfo *info = definition.getMacroInfo();
        if (info == nullptr) return;
        SourceLocation defined = info->getDefinitionLoc();
        if (defined.isInvalid() || !defined.isFileID() || !sm_.isInSystemHeader(defined)) return;
        SourceLocation spelled = sm_.getSpellingLoc(name.getLocation());
        if (!user_file_loc(spelled)) return;
        MacroRec rec;
        rec.uid = static_cast<int>(macros.size());
        rec.kind = "expansion";
        rec.name = pp.getSpelling(name);
        rec.pos = pos_of(spelled);
        rec.name_pos = pos_of(sm_.getExpansionLoc(name.getLocation()));
        rec.function_like = info->isFunctionLike();
        rec.defined_file_uid = file_of(defined);
        static const llvm::Regex constant_macro("^U?INT(8|16|32|64|MAX)_C$");
        if (args != nullptr && info->getNumParams() == 1 && args->getNumMacroArguments() == 1 && constant_macro.match(rec.name)) {
            note_constant_macro(pp, rec.name, args);
        }
        if (args != nullptr && info->getNumParams() == 1 && args->getNumMacroArguments() == 1) {
            const Token *tok = args->getUnexpArgument(0);
            // an argument that a wrapping macro passed on (MA_ASSERT(MA_FALSE)
            // calls assert(condition)) is placed where that macro was given it
            if (tok != nullptr && tok->isNot(tok::eof)) {
                SourceLocation at = tok->getLocation();
                rec.argument_pos = pos_of(at.isMacroID() && sm_.isMacroArgExpansion(at) ? sm_.getFileLoc(at) : sm_.getSpellingLoc(at));
            }
            if (tok != nullptr && tok->isNot(tok::eof) && ctype_name(rec.name)) ctype_args_.insert(sm_.getSpellingLoc(tok->getLocation()).getRawEncoding());
            for (; tok != nullptr && tok->isNot(tok::eof); ++tok) {
                if (!rec.body.empty()) rec.body += " ";
                rec.body += pp.getSpelling(*tok);
            }
        }
        macros.push_back(rec);
    }

    // Is `loc` in a real file of the user (not a system header, not the command
    // line or the predefines)?
    bool user_file_loc(SourceLocation loc) const {
        if (loc.isInvalid() || !loc.isFileID()) return false;
        if (!sm_.getFileEntryRefForID(sm_.getFileID(loc))) return false;
        return !sm_.isInSystemHeader(loc);
    }

    void note_define(Preprocessor &pp, const Token &name, const MacroDirective *directive) {
        SourceLocation loc = name.getLocation();
        const MacroInfo *info = directive != nullptr ? directive->getMacroInfo() : nullptr;
        if (info == nullptr || !user_file_loc(loc)) return;
        MacroRec rec = directive_rec("define", pp, name);
        rec.function_like = info->isFunctionLike();
        rec.variadic = info->isVariadic();
        rec.param_count = static_cast<int>(info->getNumParams());
        rec.line_count = static_cast<int>(sm_.getSpellingLineNumber(info->getDefinitionEndLoc()) -
                                          sm_.getSpellingLineNumber(info->getDefinitionLoc())) + 1;
        if (rec.line_count > 1) rec.splice_pos = first_splice(info->getDefinitionLoc());
        llvm::ArrayRef<Token> tokens = info->tokens();
        int operators = 0;
        for (size_t at = 0; at < tokens.size(); ++at) {
            const Token &tok = tokens[at];
            bool stringize = tok.is(tok::hash) && rec.function_like;
            bool paste = tok.is(tok::hashhash);
            if (stringize || paste) {
                ++operators;
                if (stringize) ++rec.stringize_count; else ++rec.paste_count;
                if (operators == 1) {
                    rec.first_operator = pos_of(paste && at > 0 ? tokens[at - 1].getLocation() : tok.getLocation());
                } else if (operators == 2) {
                    rec.second_operator = pos_of(tok.getLocation());
                }
                if (stringize && at + 2 < tokens.size() && tokens[at + 2].is(tok::hashhash) &&
                    rec.stringize_paste.line == 0) {
                    rec.stringize_paste = pos_of(tokens[at + 2].getLocation());
                }
            }
            if (const IdentifierInfo *ident = tok.getIdentifierInfo()) {
                llvm::StringRef word = ident->getName();
                if (word == "__FILE__" || word == "__LINE__" || word == "__func__" ||
                    word == "__FUNCTION__" || word == "__PRETTY_FUNCTION__" ||
                    word == "__FILE_NAME__" || call_site_macros_.count(word.str()) > 0) {
                    rec.uses_call_site = true;
                }
            }
            if (rec.body.size() < 4096) {
                if (!rec.body.empty()) rec.body += ' ';
                rec.body += pp.getSpelling(tok);
            }
        }
        if (rec.uses_call_site) call_site_macros_.insert(rec.name);
        macros.push_back(rec);
        if (rec.function_like) note_mixed_params(info);
        if (rec.function_like) note_generic_reuse(info);
        note_ucn_paste(info, pp);
    }

    // A backslash and u or U (with hex digits) pasted by ## into something
    // that would be a universal character name: mark ucn_paste at the
    // backslash.
    void note_ucn_paste(const MacroInfo *info, Preprocessor &pp) {
        llvm::ArrayRef<Token> tokens = info->tokens();
        for (size_t at = 2; at < tokens.size(); ++at) {
            if (!tokens[at].is(tok::hashhash)) continue;
            const Token &word = tokens[at - 1];
            const Token &slash = tokens[at - 2];
            const IdentifierInfo *ident = word.getIdentifierInfo();
            if (ident == nullptr || word.hasLeadingSpace() || !slash.is(tok::unknown) || pp.getSpelling(slash) != "\\") continue;
            llvm::StringRef name = ident->getName();
            if (name.empty() || (name[0] != 'u' && name[0] != 'U')) continue;
            bool hex = true;
            for (char letter : name.drop_front()) hex = hex && llvm::isHexDigit(letter);
            if (hex) add_spelled_mark("ucn_paste", slash.getLocation());
        }
    }

    // A parameter that is an operand of # or ## and also used where it is
    // expanded: kind mixed_param at the first expanded use (name the parameter).
    // A function-like macro whose _Generic association uses a parameter twice:
    // mark generic_reuse at the association's first token.
    void note_generic_reuse(const MacroInfo *info) {
        llvm::ArrayRef<Token> tokens = info->tokens();
        for (size_t start = 0; start < tokens.size(); ++start) {
            const IdentifierInfo *word = tokens[start].getIdentifierInfo();
            if (word == nullptr || word->getName() != "_Generic" || start + 1 >= tokens.size() || !tokens[start + 1].is(tok::l_paren)) continue;
            // find the parts: controlling expression, then associations
            std::vector<std::pair<size_t, size_t>> parts;
            size_t from = start + 2, at = start + 2;
            int depth = 0;
            for (; at < tokens.size(); ++at) {
                if (tokens[at].isOneOf(tok::l_paren, tok::l_square, tok::l_brace)) ++depth;
                if (tokens[at].isOneOf(tok::r_paren, tok::r_square, tok::r_brace)) {
                    if (depth == 0) break;
                    --depth;
                }
                if (depth == 0 && tokens[at].is(tok::comma)) {
                    parts.push_back({from, at});
                    from = at + 1;
                }
            }
            if (at >= tokens.size()) return;
            parts.push_back({from, at});
            size_t end = at;
            for (const IdentifierInfo *param : info->params()) {
                int outside = 0;
                for (size_t one = 0; one < tokens.size(); ++one) {
                    if ((one < start || one > end) && tokens[one].getIdentifierInfo() == param) ++outside;
                }
                for (size_t part = 1; part < parts.size(); ++part) {
                    size_t colon = parts[part].first;
                    int nest = 0;
                    while (colon < parts[part].second) {
                        if (tokens[colon].is(tok::l_paren)) ++nest;
                        if (tokens[colon].is(tok::r_paren)) --nest;
                        if (nest == 0 && tokens[colon].is(tok::colon)) break;
                        ++colon;
                    }
                    if (colon + 1 >= parts[part].second) continue;
                    int inside = 0;
                    for (size_t one = colon + 1; one < parts[part].second; ++one) {
                        if (tokens[one].getIdentifierInfo() == param) ++inside;
                    }
                    (void)outside;   // a use outside may sit on another branch of the macro
                    if (inside >= 2) {
                        SourceLocation loc = tokens[colon + 1].getLocation();
                        if (loc.isFileID()) add_ast_mark("generic_reuse", loc);
                    }
                }
            }
            start = end;
        }
    }

    void note_mixed_params(const MacroInfo *info) {
        llvm::ArrayRef<Token> tokens = info->tokens();
        for (const IdentifierInfo *param : info->params()) {
            bool operand = false;
            int plain = -1;
            for (size_t at = 0; at < tokens.size(); ++at) {
                if (tokens[at].getIdentifierInfo() != param) continue;
                bool stringized = at > 0 && tokens[at - 1].is(tok::hash);
                bool pasted = (at > 0 && tokens[at - 1].is(tok::hashhash)) ||
                              (at + 1 < tokens.size() && tokens[at + 1].is(tok::hashhash));
                if (stringized || pasted) {
                    operand = true;
                } else if (plain < 0) {
                    plain = static_cast<int>(at);
                }
            }
            if (!operand || plain < 0) continue;
            SourceLocation loc = tokens[static_cast<size_t>(plain)].getLocation();
            if (!loc.isFileID()) continue;
            MacroRec rec;
            rec.uid = static_cast<int>(macros.size());
            rec.kind = "mixed_param";
            rec.name = param->getName().str();
            rec.pos = pos_of(loc);
            rec.name_pos = rec.pos;
            macros.push_back(rec);
        }
    }

    void note_undef(Preprocessor &pp, const Token &name, const MacroDefinition &definition) {
        if (!user_file_loc(name.getLocation())) return;
        MacroRec rec = directive_rec("undef", pp, name);
        if (const MacroInfo *info = definition.getMacroInfo()) {
            SourceLocation defined = info->getDefinitionLoc();
            bool in_file = defined.isValid() && defined.isFileID() &&
                           sm_.getFileEntryRefForID(sm_.getFileID(defined));
            rec.defined_file_uid = in_file ? file_of(defined) : -2;
        }
        macros.push_back(rec);
    }

    // #pragma and _Pragma.  A _Pragma written in a macro body is placed at the
    // #define (its spelling); one from a system macro is not recorded.
    void note_pragma(SourceLocation loc) {
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (!user_file_loc(spelled)) return;
        MacroRec rec;
        rec.uid = static_cast<int>(macros.size());
        rec.kind = "pragma";
        rec.pos = pos_of(spelled);
        rec.name_pos = rec.pos;
        bool invalid = false;
        const char *text = sm_.getCharacterData(spelled, &invalid);
        if (!invalid && text != nullptr) {
            for (const char *at = text; *at != '\0' && *at != '\n' && rec.body.size() < 512; ++at) {
                rec.body += *at;
            }
        }
        macros.push_back(rec);
    }

    // After the preprocessor is done: the include guards of the headers, and the
    // skipped ranges in order.  A header counts as protected when Clang's
    // multiple-include optimisation sees a guard or #pragma once, or when every
    // piece of code in it sits in some guard block (several guarded blocks one
    // after the other, as in an amalgamated header); a header of directives only
    // is harmless when included again.  `first_line`/`first_column`: the first
    // token of code outside any guard.
    void finish_files(Preprocessor &pp) {
        for (auto &entry : skipped_) std::sort(entry.second.begin(), entry.second.end());
        HeaderSearch &search = pp.getHeaderSearchInfo();
        for (const auto &entry : file_ids_) {
            FileRec &rec = files[static_cast<size_t>(entry.second)];
            if (rec.kind != "header") continue;
            OptionalFileEntryRef file = sm_.getFileEntryRefForID(entry.first);
            if (!file) continue;
            if (search.isFileMultipleIncludeGuarded(*file)) continue;
            SourceLocation unguarded = unguarded_code(entry.first, pp.getLangOpts());
            if (unguarded.isInvalid()) continue;
            rec.include_guarded = false;
            rec.first_line = sm_.getSpellingLineNumber(unguarded);
            rec.first_column = sm_.getSpellingColumnNumber(unguarded);
            rec.included_in_declaration = included_in_declaration(sm_.getIncludeLoc(entry.first));
        }
    }

    // The line classes of every user file seen, after all records are in.
    void finish_lines(const LangOptions &lang) {
        finish_signals();
        finish_errno_helpers();
        finish_process_calls();
        finish_tss();
        finish_positions();
        finish_batch35();
        finish_batch36();
        finish_batch37();
        finish_diagnostics();
        finish_batch40();
        finish_batch41();
        finish_batch42();
        finish_batch43();
        finish_batch44();
        finish_batch45();
        finish_batch47();
        finish_batch48();
        finish_batch49();
        finish_batch50();
        finish_batch52();
        finish_batch53();
        finish_batch54();
        finish_batch55();
        finish_batch61();
        finish_batch63();
        finish_batch64();
        finish_batch65();
        finish_batch66();
        if (creates_threads_) {
            for (SourceLocation call : unsafe_calls_) add_ast_mark("unsafe_in_threads", call);
        }
        finish_macro_marks();
        for (const auto &entry : file_ids_) {
            FileRec &rec = files[static_cast<size_t>(entry.second)];
            if (rec.kind == "system_header" || !sm_.getFileEntryRefForID(entry.first)) continue;
            rec.line_classes = line_classes(entry.first, lang);
            rec.lexical_marks = lexical_marks(entry.first, lang);
            auto ast = ast_marks_.find(entry.first);
            if (ast != ast_marks_.end()) rec.lexical_marks += ast->second;
            auto in_macro = macro_marks_.find(entry.first);
            if (in_macro != macro_marks_.end()) rec.macro_marks = in_macro->second;
            auto fixes = fix_marks_.find(entry.first);
            if (fixes != fix_marks_.end()) rec.fix_marks = fixes->second;
        }
    }

    // One lexical mark at a file offset.
    void add_mark(std::string &out, const char *code, FileID fid, unsigned offset) const {
        out += code;
        out += ":" + std::to_string(sm_.getLineNumber(fid, offset)) + ":" +
               std::to_string(sm_.getColumnNumber(fid, offset)) + ";";
    }

    // The escapes of one string or character literal token: an octal or hex
    // escape not followed by another escape or the closing quote (open_escape, at
    // the literal), an escape the standard does not define (odd_escape, at the
    // backslash).  Raw strings have none.
    void literal_marks(std::string &out, FileID fid, unsigned start, llvm::StringRef text) const {
        size_t quote = text.find_first_of("'\"");
        if (quote == llvm::StringRef::npos || text.take_front(quote).contains('R')) return;
        if (text.size() < quote + 2) return;
        size_t close = text.size() - 1;
        bool open_seen = false;
        size_t idx = quote + 1;
        while (idx < close) {
            if (text[idx] != '\\') { ++idx; continue; }
            if (idx + 1 >= close) break;
            char kind = text[idx + 1];
            size_t next = idx + 2;
            bool numeric = false;
            if (kind == 'x' && next < close && text[next] == '{') {
                while (next < close && text[next] != '}') ++next;
                ++next;
            } else if (kind == 'x') {
                while (next < close && llvm::isHexDigit(text[next])) ++next;
                numeric = next > idx + 2;
            } else if (kind >= '0' && kind <= '7') {
                while (next < close && next < idx + 4 && text[next] >= '0' && text[next] <= '7') ++next;
                numeric = true;
            } else if ((kind == 'o' || kind == 'N' || kind == 'u' || kind == 'U') && next < close &&
                       text[next] == '{') {
                while (next < close && text[next] != '}') ++next;
                ++next;
            } else if (kind == '\n' || kind == '\r' || std::strchr("'\"?\\abfnrtvuU", kind) == nullptr) {
                if (kind != '\n' && kind != '\r') add_mark(out, "odd_escape", fid, start + static_cast<unsigned>(idx));
            }
            if (numeric && !open_seen && next < close && text[next] != '\\') {
                add_mark(out, "open_escape", fid, start);
                open_seen = true;
            }
            idx = next;
        }
    }

    // The argument list of a function-like macro written in a file (the name to
    // the closing parenthesis), for directive_in_args.
    void note_argument_range(const MacroDefinition &definition, SourceRange range) {
        const MacroInfo *info = definition.getMacroInfo();
        if (info == nullptr || !info->isFunctionLike()) return;
        SourceLocation begin = range.getBegin();
        SourceLocation end = range.getEnd();
        if (!begin.isFileID() || !end.isFileID()) return;
        std::pair<FileID, unsigned> from = sm_.getDecomposedLoc(begin);
        std::pair<FileID, unsigned> upto = sm_.getDecomposedLoc(end);
        if (from.first != upto.first || upto.second <= from.second) return;
        argument_ranges_[from.first].push_back({from.second, upto.second});
    }

    // The index of the argument range of the file that holds `offset`, -1 if none.
    int argument_range_of(FileID fid, unsigned offset) const {
        auto found = argument_ranges_.find(fid);
        if (found == argument_ranges_.end()) return -1;
        for (size_t idx = 0; idx < found->second.size(); ++idx) {
            const auto &range = found->second[idx];
            if (offset > range.first && offset < range.second) return static_cast<int>(idx);
        }
        return -1;
    }

    // OC-0141: a header name of an #include that holds ', \\, /* or // (and "
    // between < and >): mark header_name_chars at the opening " or <.
    void note_header_name(std::string &out, FileID fid, llvm::StringRef buffer, unsigned from) const {
        size_t eol = buffer.find('\n', from);
        if (eol == llvm::StringRef::npos) eol = buffer.size();
        llvm::StringRef rest = buffer.slice(from, eol).ltrim(" \t");
        if (rest.empty() || (rest[0] != '"' && rest[0] != '<')) return;
        size_t stop = rest.find(rest[0] == '<' ? '>' : '"', 1);
        if (stop == llvm::StringRef::npos) return;
        llvm::StringRef name = rest.substr(1, stop - 1);
        bool odd = name.contains('\'') || name.contains('\\') || name.contains("/*") || name.contains("//") ||
                   (rest[0] == '<' && name.contains('"'));
        if (odd) add_mark(out, "header_name_chars", fid, static_cast<unsigned>(rest.data() - buffer.data()));
    }

    // OC-0182: the argument of INTn_C, UINTn_C, INTMAX_C or UINTMAX_C that is
    // not one unsuffixed integer literal within the range of the type.
    void note_constant_macro(Preprocessor &pp, llvm::StringRef macro, const MacroArgs *args) {
        const Token *tok = args->getUnexpArgument(0);
        if (tok == nullptr || tok->is(tok::eof)) return;
        // A macro name as the whole argument: what it expands to is not looked at.
        if (tok->isAnyIdentifier() && (tok + 1)->is(tok::eof)) return;
        bool plain = tok->is(tok::numeric_constant) && (tok + 1)->is(tok::eof);
        if (plain) {
            std::string spelling = pp.getSpelling(*tok);
            static const llvm::Regex digits("^(0[xX][0-9a-fA-F]+|[0-9]+)$");
            unsigned long long value = 0;
            plain = digits.match(spelling) && !llvm::StringRef(spelling).getAsInteger(0, value);
            bool wide = macro.contains("MAX");
            unsigned bits = 64;
            if (!wide) {
                llvm::StringRef width = macro.drop_front(macro.starts_with("U") ? 4 : 3);
                width = width.drop_back(2);
                if (width.getAsInteger(10, bits)) bits = 64;
            }
            bool is_unsigned = macro.starts_with("U");
            unsigned long long limit = is_unsigned ? (bits >= 64 ? ~0ULL : (1ULL << bits) - 1) : (1ULL << (bits - 1)) - 1;
            plain = plain && value <= limit;
        }
        if (!plain) add_ast_mark("constant_macro_arg", tok->getLocation());
    }

    static bool known_directive(llvm::StringRef name) {
        static const char *const names[] = {"if", "ifdef", "ifndef", "elif", "elifdef", "elifndef", "else",
                                            "endif", "define", "undef", "include", "include_next", "import",
                                            "line", "error", "warning", "pragma", "ident", "sccs", "assert",
                                            "unassert", "embed"};
        for (const char *known : names) {
            if (name == known) return true;
        }
        return false;
    }

    // The lexical marks of a file (FileRec.lexical_marks).  The raw tokens, comments
    // kept; literals in skipped code and on #include, #error and #warning lines
    // are not looked at.
    std::string lexical_marks(FileID fid, const LangOptions &lang) const {
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(fid, &invalid);
        if (invalid) return "";
        std::string out;
        for (size_t at = 0; at + 2 < buffer.size(); ++at) {
            if (buffer[at] == '?' && buffer[at + 1] == '?' &&
                std::strchr("=(/)'<!>-", buffer[at + 2]) != nullptr && buffer[at + 2] != 0) {
                add_mark(out, "trigraph", fid, static_cast<unsigned>(at));
                at += 2;
            }
        }
        Lexer lexer(fid, sm_.getBufferOrFake(fid), sm_, lang);
        lexer.SetCommentRetentionState(true);
        Token tok;
        bool directive_quiet = false;
        bool after_hash = false;
        unsigned hash_offset = 0;
        std::set<int> reported_ranges;
        // OC-0140: has code (not a directive, a comment, skipped code, or the
        // `extern "C" {` and `}` around includes) come before an #include?
        bool in_directive = false;
        bool code_seen = false;
        int extern_stage = 0;
        int extern_open = 0;
        unsigned digraph_end = ~0u;
        while (true) {
            lexer.LexFromRawLexer(tok);
            if (tok.is(tok::eof)) break;
            if (tok.getLength() == 0) continue;
            unsigned offset = sm_.getFileOffset(tok.getLocation());
            if (offset + tok.getLength() > buffer.size()) break;
            llvm::StringRef text = buffer.substr(offset, tok.getLength());
            // A token right after a backslash continuation starts at the backslash.
            while (text.starts_with("\\")) {
                size_t rest = 1;
                while (rest < text.size() && (text[rest] == ' ' || text[rest] == '\t')) ++rest;
                if (rest < text.size() && text[rest] == '\r') ++rest;
                if (rest >= text.size() || text[rest] != '\n') break;
                text = text.drop_front(rest + 1);
                offset += static_cast<unsigned>(rest + 1);
            }
            if (text.empty()) continue;
            if (tok.isAtStartOfLine()) {
                directive_quiet = false;
                after_hash = tok.is(tok::hash);
                in_directive = after_hash;
                if (after_hash) {
                    hash_offset = offset;
                    int range = argument_range_of(fid, offset);
                    if (range >= 0 && reported_ranges.insert(range).second) add_mark(out, "directive_in_args", fid, offset);
                }
            } else if (after_hash) {
                after_hash = false;
                if (tok.is(tok::raw_identifier)) {
                    llvm::StringRef name = tok.getRawIdentifier();
                    directive_quiet = name == "include" || name == "include_next" || name == "import" ||
                                      name == "error" || name == "warning";
                    if (!known_directive(name)) add_mark(out, "invalid_directive", fid, hash_offset);
                    bool include = name == "include" || name == "include_next" || name == "import";
                    if (include && code_seen && !offset_skipped(fid, hash_offset)) add_mark(out, "late_include", fid, hash_offset);
                    if (include && !offset_skipped(fid, hash_offset)) note_header_name(out, fid, buffer, offset + static_cast<unsigned>(text.size()));
                } else if (!tok.isOneOf(tok::numeric_constant, tok::comment)) {
                    add_mark(out, "invalid_directive", fid, hash_offset);
                }
            }
            if (!in_directive && !code_seen && !tok.is(tok::comment) && !offset_skipped(fid, offset)) {
                if (extern_stage == 0 && tok.is(tok::raw_identifier) && tok.getRawIdentifier() == "extern") {
                    extern_stage = 1;
                } else if (extern_stage == 1 && (text == "\"C\"" || text == "\"C++\"")) {
                    extern_stage = 2;
                } else if (extern_stage == 2 && tok.is(tok::l_brace)) {
                    extern_stage = 0;
                    ++extern_open;
                } else if (extern_stage == 0 && extern_open > 0 && tok.is(tok::r_brace)) {
                    --extern_open;
                } else {
                    code_seen = true;
                }
            }
            if (tok.is(tok::comment)) {
                if (!offset_skipped(fid, offset)) note_comment_group(out, fid, buffer, offset, text);
                if (text.starts_with("/*")) {
                    size_t inner = text.find("/*", 2);
                    if (inner != llvm::StringRef::npos)
                        add_mark(out, "comment_open", fid, offset + static_cast<unsigned>(inner));
                } else if (text.starts_with("//")) {
                    size_t slash = text.find('\\');
                    while (slash != llvm::StringRef::npos) {
                        size_t rest = slash + 1;
                        while (rest < text.size() && (text[rest] == ' ' || text[rest] == '\t')) ++rest;
                        if (rest < text.size() && (text[rest] == '\n' || text[rest] == '\r')) {
                            add_mark(out, "comment_splice", fid, offset + static_cast<unsigned>(slash));
                            break;
                        }
                        slash = text.find('\\', slash + 1);
                    }
                }
                continue;
            }
            if (tok.isOneOf(tok::l_square, tok::r_square, tok::l_brace, tok::r_brace, tok::hash,
                            tok::hashhash) && (text[0] == '<' || text[0] == ':' || text[0] == '%')) {
                // one mark for adjacent digraphs such as <::>
                if (offset != digraph_end) add_mark(out, "digraph", fid, offset);
                digraph_end = offset + tok.getLength();
            }
            bool literal = tok::isStringLiteral(tok.getKind()) || tok.isOneOf(tok::char_constant,
                tok::wide_char_constant, tok::utf8_char_constant, tok::utf16_char_constant,
                tok::utf32_char_constant);
            if (literal && !directive_quiet && !offset_skipped(fid, offset)) literal_marks(out, fid, offset, text);
        }
        flush_comment_group(out);
        return out;
    }

    // Oculus' line counting: the raw tokens of the file, comments kept; a line
    // touched by a comment token is a comment line, by any other token a code
    // line, by both a mixed line, by none a blank line.  Code in #if 0 counts.
    std::string line_classes(FileID fid, const LangOptions &lang) const {
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(fid, &invalid);
        if (invalid) return "";
        size_t lines = static_cast<size_t>(buffer.count('\n'));
        if (!buffer.empty() && buffer.back() != '\n') ++lines;
        std::vector<unsigned char> marks(lines, 0);
        Lexer lexer(fid, sm_.getBufferOrFake(fid), sm_, lang);
        lexer.SetCommentRetentionState(true);
        Token tok;
        while (true) {
            lexer.LexFromRawLexer(tok);
            if (tok.is(tok::eof)) break;
            if (tok.getLength() == 0) continue;
            unsigned offset = sm_.getFileOffset(tok.getLocation());
            unsigned first = sm_.getLineNumber(fid, offset);
            unsigned last = sm_.getLineNumber(fid, offset + tok.getLength() - 1);
            unsigned char bit = tok.is(tok::comment) ? 2 : 1;
            for (unsigned line = first; line <= last && line >= 1 && line <= lines; ++line) {
                marks[line - 1] |= bit;
            }
        }
        std::string classes(lines, 'b');
        for (size_t at = 0; at < lines; ++at) {
            classes[at] = marks[at] == 1 ? 'x' : marks[at] == 2 ? 'c' : marks[at] == 3 ? 'm' : 'b';
        }
        return classes;
    }

    // A mark from the AST (FileRec.lexical_marks): at the expansion of `loc`, once.
    // OC-0241: a comment whose every line reads as C or C++ code and that holds
    // at least one statement (a line ending in ';' with an operator or a call).
    static bool code_keyword(llvm::StringRef word) {
        static const char *const words[] = {"auto", "bool", "break", "case", "char", "const", "continue", "default", "do",
            "double", "else", "enum", "extern", "float", "for", "goto", "if", "int", "long", "register", "return", "short",
            "signed", "sizeof", "static", "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while",
            "class", "namespace", "template", "typename", "public", "private", "protected", "virtual", "new", "delete",
            "const_cast", "static_cast", "dynamic_cast", "reinterpret_cast", "using", "constexpr", "inline", "nullptr",
            "true", "false", "NULL", "throw", "try", "catch", "operator", "noexcept", "override", "final"};
        for (const char *one : words) {
            if (word == one) return true;
        }
        return false;
    }

    // One line of a comment: 0 prose, 1 code without a statement, 2 a statement.
    static int code_line(llvm::StringRef line) {
        line = line.trim();
        if (line.empty()) return 1;
        char last = line.back();
        bool ends = last == ';' || last == '{' || last == '}';
        bool header = last == ')' && (line.starts_with("if") || line.starts_with("for") || line.starts_with("while") || line.starts_with("switch"));
        if (!ends && !header && line != "else") return 0;
        int plain_run = 0;
        bool operation = false;
        bool named = false;
        size_t at = 0;
        while (at < line.size()) {
            char one = line[at];
            if (std::isalpha(static_cast<unsigned char>(one)) || one == '_') {
                size_t end = at;
                while (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_')) ++end;
                llvm::StringRef word = line.slice(at, end);
                named = true;
                if (code_keyword(word)) {
                    plain_run = 0;
                    if (word == "return" || word == "break" || word == "continue" || word == "goto") operation = true;
                } else if (++plain_run >= 3) {
                    return 0;
                }
                at = end;
                continue;
            }
            if (one == ' ' || one == '\t') {
                ++at;
                continue;
            }
            plain_run = 0;
            if (std::isdigit(static_cast<unsigned char>(one))) {
                while (at < line.size() && (std::isalnum(static_cast<unsigned char>(line[at])) || line[at] == '.')) ++at;
                continue;
            }
            if (one == '"' || one == '\'') {
                size_t close = line.find(one, at + 1);
                if (close == llvm::StringRef::npos || (one == '\'' && close > at + 3)) return 0;
                at = close + 1;
                continue;
            }
            if (one == '=' || one == '(' || one == '[' || one == '+' || one == '-' || one == '>' || one == '<') operation = true;
            // a full stop followed by a space ends a sentence
            if (one == '.' && at + 1 < line.size() && line[at + 1] == ' ') return 0;
            if (one == '`' || one == '@' || one == '$') return 0;
            ++at;
        }
        return last == ';' && operation && named ? 2 : 1;
    }

    // Consecutive line comments that each start their line form one comment;
    // it is judged as a whole when the group ends.
    struct CommentGroup {
        FileID file;
        unsigned first = 0;
        unsigned end = 0;
        std::string text;
        bool open = false;
    };
    mutable CommentGroup comment_group_;

    void flush_comment_group(std::string &out) const {
        if (comment_group_.open && code_comment(comment_group_.text)) add_mark(out, "commented_code", comment_group_.file, comment_group_.first);
        comment_group_ = CommentGroup();
    }

    void note_comment_group(std::string &out, FileID fid, llvm::StringRef buffer, unsigned offset, llvm::StringRef text) const {
        unsigned line_start = offset;
        while (line_start > 0 && (buffer[line_start - 1] == ' ' || buffer[line_start - 1] == '\t')) --line_start;
        bool alone = line_start == 0 || buffer[line_start - 1] == '\n';
        bool line_comment = text.starts_with("//");
        if (line_comment && alone && comment_group_.open && comment_group_.file == fid) {
            llvm::StringRef between = buffer.slice(comment_group_.end, line_start);
            if (between.trim().empty() && between.count('\n') == 1) {
                comment_group_.text += "\n" + text.drop_front(2).str();
                comment_group_.end = offset + static_cast<unsigned>(text.size());
                return;
            }
        }
        flush_comment_group(out);
        if (line_comment && alone) {
            comment_group_.open = true;
            comment_group_.file = fid;
            comment_group_.first = offset;
            comment_group_.end = offset + static_cast<unsigned>(text.size());
            comment_group_.text = "//" + text.drop_front(2).str();
            return;
        }
        if (code_comment(text)) add_mark(out, "commented_code", fid, offset);
    }

    static bool code_comment(llvm::StringRef text) {
        llvm::StringRef body = text;
        bool block = body.starts_with("/*");
        if (block) {
            body = body.drop_front(2);
            if (body.ends_with("*/")) body = body.drop_back(2);
        } else {
            body = body.drop_front(2);
        }
        if (body.starts_with("*") || body.starts_with("!") || body.starts_with("/") || body.starts_with("<")) return false;  // documentation
        if (body.contains("@code") || body.contains("\\code") || body.contains("Example") || body.contains("example") ||
            body.contains("Copyright") || body.contains("License") || body.contains("e.g.") || body.contains("i.e.") ||
            body.contains("NOLINT") || body.contains("TODO") || body.contains("FIXME"))
            return false;
        bool statement = false;
        llvm::SmallVector<llvm::StringRef, 8> lines;
        body.split(lines, '\n');
        for (llvm::StringRef line : lines) {
            line = line.trim();
            if (block && line.starts_with("*")) line = line.drop_front(1).trim();
            int kind = code_line(line);
            if (kind == 0) return false;
            if (kind == 2) statement = true;
        }
        return statement;
    }

    // The source text from `begin` to the end of the token at `last`, when both
    // are written in one file outside macros; "" otherwise.
    std::string fix_source(SourceLocation begin, SourceLocation last) const {
        if (begin.isInvalid() || last.isInvalid() || begin.isMacroID() || last.isMacroID()) return "";
        if (sm_.getFileID(begin) != sm_.getFileID(last) || sm_.isInSystemHeader(begin)) return "";
        SourceLocation after = Lexer::getLocForEndOfToken(last, 0, sm_, context_.getLangOpts());
        if (after.isInvalid() || sm_.getFileOffset(after) < sm_.getFileOffset(begin)) return "";
        bool invalid = false;
        llvm::StringRef text = Lexer::getSourceText(CharSourceRange::getCharRange(begin, after), sm_,
                                                    context_.getLangOpts(), &invalid);
        return invalid ? std::string() : text.str();
    }

    // A fix for the mark `code` at `key`: the text from `begin` to the end of the
    // token at `last` becomes `text` (FileRec.fix_marks).
    void add_fix(const char *code, SourceLocation key, SourceLocation begin, SourceLocation last,
                 const std::string &text) {
        if (key.isMacroID() || begin.isMacroID() || last.isMacroID()) return;
        if (fix_source(begin, last).empty() || sm_.getFileID(key) != sm_.getFileID(begin)) return;
        SourceLocation after = Lexer::getLocForEndOfToken(last, 0, sm_, context_.getLangOpts());
        std::string escaped;
        for (char ch : text) {
            if (ch == '%') escaped += "%25";
            else if (ch == ';') escaped += "%3B";
            else if (ch == '\n') escaped += "%0A";
            else if (ch == '\r') escaped += "%0D";
            else escaped += ch;
        }
        std::string &out = fix_marks_[sm_.getFileID(key)];
        out += std::string(code) + ":" + std::to_string(sm_.getSpellingLineNumber(key)) + ":" +
               std::to_string(sm_.getSpellingColumnNumber(key)) + ":" +
               std::to_string(sm_.getSpellingLineNumber(begin)) + ":" +
               std::to_string(sm_.getSpellingColumnNumber(begin)) + ":" +
               std::to_string(sm_.getSpellingLineNumber(after)) + ":" +
               std::to_string(sm_.getSpellingColumnNumber(after)) + ":" + escaped + ";";
    }

    // OC-0126: an ignored result made explicit: `static_cast<void>(f())` (C:
    // `(void)f()`).  Opt-in: it hides a missing error check (doc/autofix.md).
    void note_discard_fix(const CallExpr *call) {
        std::string text = fix_source(call->getBeginLoc(), call->getEndLoc());
        if (text.empty()) return;
        std::string discarded = context_.getLangOpts().CPlusPlus ? "static_cast<void>(" + text + ")" : "(void)" + text;
        add_fix("unused_result", call->getBeginLoc(), call->getBeginLoc(), call->getEndLoc(), discarded);
    }

    // OC-0352: the initializer a local without one gets: `= 0` (0U unsigned, 0.0
    // floating, '\0' char, false C++ bool, nullptr or NULL pointers), `{}` for C++
    // arrays and classes and `= {0}` for C arrays and structures.  Nothing for
    // enums, C _Bool, atomics and variably modified types.  Opt-in: it turns a
    // read of an indeterminate value into a read of zero.
    void note_init_fix(const VarDecl *var) {
        QualType type = var->getType();
        const LangOptions &lang = context_.getLangOpts();
        if (type.isNull() || type->isVariablyModifiedType() || type->isAtomicType() || type.isVolatileQualified() || type->isEnumeralType()) return;
        std::string tail;
        QualType plain = type.getCanonicalType();
        if (plain->isPointerType() || plain->isMemberPointerType() || plain->isBlockPointerType()) {
            if (lang.CPlusPlus11) tail = " = nullptr";
            else if (context_.Idents.get("NULL").hasMacroDefinition()) tail = " = NULL";
            else tail = " = 0";
        } else if (plain->isBooleanType()) {
            if (!lang.CPlusPlus) return;
            tail = " = false";
        } else if (plain->isSpecificBuiltinType(BuiltinType::Char_S) || plain->isSpecificBuiltinType(BuiltinType::Char_U)) {
            tail = " = '\\0'";
        } else if (plain->isRealFloatingType()) {
            if (plain->isSpecificBuiltinType(BuiltinType::Float)) tail = " = 0.0F";
            else if (plain->isSpecificBuiltinType(BuiltinType::LongDouble)) tail = " = 0.0L";
            else if (plain->isSpecificBuiltinType(BuiltinType::Double)) tail = " = 0.0";
            else return;
        } else if (plain->isIntegerType()) {
            tail = plain->isUnsignedIntegerType() ? " = 0U" : " = 0";
        } else if (plain->isArrayType() || plain->isRecordType()) {
            if (const auto *record = plain->getAsCXXRecordDecl()) {
                if (record->hasUserProvidedDefaultConstructor()) return;
            }
            if (plain->isUnionType() && !lang.CPlusPlus) return;
            tail = lang.CPlusPlus ? "{}" : " = {0}";
        } else {
            return;
        }
        SourceLocation last = var->getSourceRange().getEnd();
        std::string text = fix_source(last, last);
        if (text.empty()) return;
        add_fix("uninitialised_local", var->getLocation(), last, last, text + tail);
    }

    // OC-0260: `const` for a local that declares one variable: before the type
    // (`const int n`, `const auto x`, `const Alias p`), or before the name when the
    // declarator makes a pointer (`int *const p`, `int (*const fn)(int)`), where a
    // leading const would qualify what it points to.
    void note_const_fix(const VarDecl *var) {
        if (var->getTypeSourceInfo() == nullptr) return;
        TypeLoc spelled = var->getTypeSourceInfo()->getTypeLoc();
        while (true) {
            if (auto qualified = spelled.getAs<QualifiedTypeLoc>()) spelled = qualified.getUnqualifiedLoc();
            else if (auto attributed = spelled.getAs<AttributedTypeLoc>()) spelled = attributed.getModifiedLoc();
            else break;
        }
        bool declarator = !spelled.getAs<PointerTypeLoc>().isNull() || !spelled.getAs<MemberPointerTypeLoc>().isNull() ||
                          !spelled.getAs<ParenTypeLoc>().isNull() || !spelled.getAs<BlockPointerTypeLoc>().isNull();
        SourceLocation name = var->getLocation();
        if (declarator) {
            add_fix("could_be_const", name, name, name, "const " + var->getName().str());
            return;
        }
        SourceLocation start = var->getTypeSpecStartLoc();
        std::string first = fix_source(start, start);
        if (first.empty()) return;
        add_fix("could_be_const", name, start, start, "const " + first);
    }

    // Whether `expr` can be the left operand of != without parentheses: a
    // primary, postfix or unary expression or a cast.
    static bool tight_operand(const Expr *expr) {
        return isa<DeclRefExpr>(expr) || isa<MemberExpr>(expr) || isa<ArraySubscriptExpr>(expr) ||
               isa<IntegerLiteral>(expr) || isa<CharacterLiteral>(expr) || isa<UnaryOperator>(expr) ||
               isa<CStyleCastExpr>(expr) || isa<CXXNamedCastExpr>(expr) || isa<ParenExpr>(expr) ||
               (isa<CallExpr>(expr) && !isa<CXXOperatorCallExpr>(expr));
    }

    // OC-0103: the comparison that makes `condition` Boolean: `p != nullptr`
    // (NULL in C, when it is defined), `n != 0` (0U unsigned), `c != '\0'`.  For a
    // negated condition (`negation` is the !) the whole `!x` becomes `x == ...`.
    // Nothing for floating values (that would be an OC-0257 comparison), enums,
    // classes and condition variables.
    void note_condition_fix(const Expr *condition, const UnaryOperator *negation) {
        const Expr *plain = condition->IgnoreParenImpCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) {
                if (ref->getLocation() == var->getLocation()) return;  // a condition variable
            }
        }
        QualType type = plain->getType();
        if (type.isNull() || type->isDependentType()) return;
        const LangOptions &lang = context_.getLangOpts();
        std::string zero;
        if (type->isPointerType() || type->isMemberPointerType()) {
            if (lang.CPlusPlus11) zero = "nullptr";
            else if (context_.Idents.get("NULL").hasMacroDefinition()) zero = "NULL";
        } else if (type->isEnumeralType() || type->isBooleanType()) {
            return;
        } else if (type->isCharType()) {
            zero = "'\\0'";
        } else if (type->isIntegerType()) {
            zero = type->isUnsignedIntegerType() ? "0U" : "0";
        }
        if (zero.empty()) return;
        std::string text = fix_source(plain->getBeginLoc(), plain->getEndLoc());
        if (text.empty()) return;
        if (!tight_operand(plain)) text = "(" + text + ")";
        SourceLocation key = plain->getBeginLoc();
        if (negation == nullptr) {
            add_fix("non_boolean_condition", key, plain->getBeginLoc(), plain->getEndLoc(), text + " != " + zero);
            return;
        }
        // `!x` -> `x == 0`; in parentheses unless its parent takes an equality
        // without them (a condition, && or ||, parentheses)
        bool bare = false;
        DynTypedNodeList parents = context_.getParents(*negation);
        if (parents.size() == 1) {
            if (const auto *up = parents[0].get<Stmt>()) {
                if (isa<ParenExpr>(up) || isa<IfStmt>(up) || isa<WhileStmt>(up) || isa<DoStmt>(up) || isa<ForStmt>(up)) bare = true;
                if (const auto *logic = dyn_cast<BinaryOperator>(up)) bare = logic->isLogicalOp();
                if (const auto *choice = dyn_cast<ConditionalOperator>(up)) bare = choice->getCond()->IgnoreParens() == negation;
                if (const auto *cast = dyn_cast<ImplicitCastExpr>(up)) {
                    DynTypedNodeList above = context_.getParents(*cast);
                    if (above.size() == 1) {
                        if (const auto *top = above[0].get<Stmt>()) {
                            if (isa<IfStmt>(top) || isa<WhileStmt>(top) || isa<DoStmt>(top) || isa<ForStmt>(top)) bare = true;
                            if (const auto *logic = dyn_cast<BinaryOperator>(top)) bare = logic->isLogicalOp();
                        }
                    }
                }
            }
        }
        std::string compared = text + " == " + zero;
        if (!bare) compared = "(" + compared + ")";
        add_fix("non_boolean_condition", key, negation->getBeginLoc(), negation->getSubExpr()->getEndLoc(), compared);
    }

    // Whether converting a pointer or reference from `from` to `to` drops a
    // const or volatile of what it points to.
    static bool drops_qualifiers(QualType from, QualType to) {
        QualType source = from->isPointerType() ? from->getPointeeType() : from;
        QualType target = (to->isPointerType() || to->isReferenceType()) ? to->getPointeeType() : to;
        if (source.isNull() || target.isNull()) return false;
        Qualifiers have = source.getQualifiers();
        Qualifiers want = target.getQualifiers();
        return (have.hasConst() && !want.hasConst()) || (have.hasVolatile() && !want.hasVolatile());
    }

    // OC-0254: the named cast that does what the C-style or functional cast
    // `stmt` does: `(T)e` and `T(e)` -> `static_cast<T>(e)`, `const_cast`,
    // `reinterpret_cast`.  Nothing when the cast needs two named casts (it drops
    // a qualifier and converts), is dependent, or is not written in one file.
    void note_cast_fix(const Stmt *stmt) {
        const auto *cast = dyn_cast<ExplicitCastExpr>(stmt);
        if (cast == nullptr || !(isa<CStyleCastExpr>(cast) || isa<CXXFunctionalCastExpr>(cast))) return;
        if (cast->isTypeDependent() || cast->isValueDependent()) return;
        const Expr *operand = cast->getSubExprAsWritten();
        QualType to = cast->getTypeAsWritten();
        QualType from = operand->getType();
        if (operand->isGLValue() && !to->isReferenceType()) from = from.getUnqualifiedType();
        const char *name = "static_cast";
        switch (cast->getCastKind()) {
        case CK_Dependent: return;
        case CK_BitCast: {
            bool void_side = (from->isPointerType() && from->getPointeeType()->isVoidType()) ||
                             (to->isPointerType() && to->getPointeeType()->isVoidType());
            bool function_side = from->isFunctionPointerType() || to->isFunctionPointerType();
            if (!void_side || function_side) name = "reinterpret_cast";
            if ((from->isPointerType() || to->isReferenceType()) && drops_qualifiers(from, to)) return;
            break;
        }
        case CK_LValueBitCast: case CK_LValueToRValueBitCast: case CK_IntegralToPointer: case CK_PointerToIntegral:
        case CK_ReinterpretMemberPointer:
            name = "reinterpret_cast";
            if ((from->isPointerType() || to->isReferenceType()) && drops_qualifiers(from, to)) return;
            break;
        case CK_NoOp:
            if ((from->isPointerType() && to->isPointerType()) || to->isReferenceType()) {
                if (drops_qualifiers(from, to)) {
                    // const_cast only when the pointee stays the same type apart
                    // from qualifiers: (void *)text with `const char *text` drops
                    // const and converts, which needs two named casts.
                    QualType source = from->isPointerType() ? from->getPointeeType() : from;
                    QualType target = to->getPointeeType();
                    if (!context_.hasSameUnqualifiedType(source, target)) return;
                    name = "const_cast";
                }
            }
            break;
        default:
            if ((from->isPointerType() && to->isPointerType()) && drops_qualifiers(from, to)) return;
            break;
        }
        std::string type_text;
        SourceLocation begin = cast->getBeginLoc();
        SourceLocation last = cast->getEndLoc();
        std::string operand_text;
        if (const auto *cstyle = dyn_cast<CStyleCastExpr>(cast)) {
            SourceLocation open = cstyle->getLParenLoc();
            SourceLocation close = cstyle->getRParenLoc();
            if (open.isMacroID() || close.isMacroID()) return;
            std::string inside = fix_source(open, close);
            if (inside.size() < 2) return;
            type_text = inside.substr(1, inside.size() - 2);
            const Expr *inner = operand;
            if (const auto *paren = dyn_cast<ParenExpr>(inner)) inner = paren->getSubExpr();
            operand_text = fix_source(inner->getBeginLoc(), inner->getEndLoc());
        } else {
            const auto *functional = llvm::cast<CXXFunctionalCastExpr>(cast);
            if (functional->getLParenLoc().isInvalid() || functional->getRParenLoc().isInvalid()) return;
            TypeSourceInfo *info = functional->getTypeInfoAsWritten();
            if (info == nullptr) return;
            SourceRange written = info->getTypeLoc().getSourceRange();
            type_text = fix_source(written.getBegin(), written.getEnd());
            std::string inside = fix_source(functional->getLParenLoc(), functional->getRParenLoc());
            if (inside.size() < 2) return;
            operand_text = inside.substr(1, inside.size() - 2);
        }
        size_t first = type_text.find_first_not_of(" \t");
        size_t final = type_text.find_last_not_of(" \t");
        if (first == std::string::npos || operand_text.empty()) return;
        type_text = type_text.substr(first, final - first + 1);
        if (type_text.find('\n') != std::string::npos) return;
        const LangOptions &lang = context_.getLangOpts();
        if (!lang.CPlusPlus11 && type_text.back() == '>') type_text += " ";
        if (!lang.CPlusPlus11 && type_text.front() == ':') type_text = " " + type_text;
        add_fix("c_style_cast", begin, begin, last, std::string(name) + "<" + type_text + ">(" + operand_text + ")");
    }

    void add_ast_mark(const char *code, SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || sm_.isInSystemHeader(at)) return;
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(at);
        if (!ast_mark_seen_.insert({code, place.first, place.second}).second) return;
        add_mark(ast_marks_[place.first], code, place.first, place.second);
        note_macro_place(origin_of_mark(loc), place);
    }

    // A file location a rule took from a macro expansion (used_at): the location
    // in the expansion, which knows the macro.
    SourceLocation origin_of_mark(SourceLocation loc) const {
        if (loc.isMacroID()) return loc;
        auto found = macro_origin_.find(loc.getRawEncoding());
        return found != macro_origin_.end() ? found->second : loc;
    }

    // A mark at `place` (the expansion of `loc`) whose code a user macro body
    // spells: the macro and the place in its body, once per expansion place.
    void note_macro_place(SourceLocation loc, std::pair<FileID, unsigned> place) {
        std::string name = body_macro(loc);
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (name.empty() && loc.isFileID()) {
            // a rule moved the place to the file first: at the name of a user
            // macro the code comes from its body (an argument starts later);
            // the macro is then reported at its #define
            auto expansion = user_expansions_.find(place);
            if (expansion == user_expansions_.end()) return;
            name = expansion->second.first;
            spelled = expansion->second.second;
        }
        if (name.empty()) return;
        if (!macro_place_seen_.insert({place.first, place.second}).second) return;
        macro_places_.push_back({place, name, spelled});
    }

    // FileRec.macro_marks, at the end: a place where a statement begins in the
    // expansion and ends outside it (`M(x) + y`) is left out, a mark there may be
    // about that statement and not about the macro body.
    void finish_macro_marks() {
        for (const MacroPlace &one : macro_places_) {
            if (escaping_place_.count(one.place) != 0) continue;
            Pos body = pos_of(one.spelled);
            if (body.file < 0) continue;
            macro_marks_[one.place.first] += std::to_string(sm_.getLineNumber(one.place.first, one.place.second)) + ":" +
                std::to_string(sm_.getColumnNumber(one.place.first, one.place.second)) + ":" + one.name + ":" +
                std::to_string(body.file) + ":" + std::to_string(body.line) + ":" + std::to_string(body.column) + ";";
        }
    }

    // add_ast_mark with a name as fourth part (code:line:col:name), which
    // rules match against configured names.
    void add_named_mark(const char *code, SourceLocation loc, llvm::StringRef name) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || sm_.isInSystemHeader(at)) return;
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(at);
        if (!ast_mark_seen_.insert({code, place.first, place.second}).second) return;
        std::string &out = ast_marks_[place.first];
        add_mark(out, code, place.first, place.second);
        out.pop_back();
        out += ":" + name.str() + ";";
        note_macro_place(origin_of_mark(loc), place);
    }

    // A function declared in a system header with this name.
    bool system_function(const FunctionDecl *callee, const char *name) const {
        if (callee == nullptr || callee->getIdentifier() == nullptr || callee->getName() != name) return false;
        SourceLocation spelled = sm_.getSpellingLoc(callee->getLocation());
        return spelled.isValid() && sm_.isInSystemHeader(spelled);
    }

    // The source text of an expression at its expansion.
    std::string expansion_text(const Expr *expr) const {
        CharSourceRange range = sm_.getExpansionRange(expr->getSourceRange());
        return Lexer::getSourceText(range, sm_, context_.getLangOpts()).str();
    }

    // pthread_kill with a signal that is a constant other than 0 (mark
    // thread_signal at the signal), pthread_setcanceltype with
    // PTHREAD_CANCEL_ASYNCHRONOUS (mark async_cancel at the argument).
    void note_thread_calls(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (call->getNumArgs() == 2 && system_function(callee, "pthread_kill")) {
            const Expr *signal = call->getArg(1);
            Expr::EvalResult value;
            if (!signal->isValueDependent() && signal->EvaluateAsInt(value, context_) && value.Val.getInt() != 0) {
                add_ast_mark("thread_signal", signal->getBeginLoc());
            }
        }
        if (call->getNumArgs() == 2 && system_function(callee, "pthread_setcanceltype")) {
            const Expr *kind = call->getArg(0);
            const auto *ref = dyn_cast<DeclRefExpr>(kind->IgnoreParenImpCasts());
            bool named = ref != nullptr && ref->getDecl()->getIdentifier() != nullptr &&
                         ref->getDecl()->getName() == "PTHREAD_CANCEL_ASYNCHRONOUS";
            if (named || expansion_text(kind) == "PTHREAD_CANCEL_ASYNCHRONOUS") add_ast_mark("async_cancel", kind->getBeginLoc());
        }
    }

    // A written std::vector<bool> (mark vector_bool at the argument).
    void note_vector_bool(TemplateSpecializationTypeLoc loc) {
        const auto *type = loc.getTypePtr();
        if (type == nullptr || loc.getNumArgs() < 1) return;
        const TemplateDecl *tmpl = type->getTemplateName().getAsTemplateDecl();
        if (tmpl == nullptr || tmpl->getIdentifier() == nullptr || tmpl->getName() != "vector" || !tmpl->isInStdNamespace()) return;
        TemplateArgumentLoc first = loc.getArgLoc(0);
        const TemplateArgument &arg = first.getArgument();
        if (arg.getKind() != TemplateArgument::Type || arg.getAsType().isNull() || arg.getAsType()->isDependentType()) return;
        if (!arg.getAsType().getCanonicalType()->isBooleanType()) return;
        add_ast_mark("vector_bool", first.getLocation());
    }

    static const RecordDecl *flexible_record(QualType type) {
        if (type.isNull()) return nullptr;
        const auto *record = type->getAsRecordDecl();
        if (record == nullptr || record->getDefinition() == nullptr) return nullptr;
        return record->getDefinition()->hasFlexibleArrayMember() ? record : nullptr;
    }

    // C: `a = b` of a structure with a flexible array member.
    bool flexible_copy(const BinaryOperator *binary) const {
        if (context_.getLangOpts().CPlusPlus || binary->getOpcode() != BO_Assign) return false;
        return flexible_record(binary->getLHS()->getType()) != nullptr;
    }

    // C: an object, parameter or return type by value of a structure with a
    // flexible array member (not an extern declaration, not a pointer).
    bool flexible_object(const Decl *decl) const {
        if (context_.getLangOpts().CPlusPlus) return false;
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) return flexible_record(fn->getReturnType()) != nullptr;
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || flexible_record(var->getType()) == nullptr) return false;
        if (isa<ParmVarDecl>(var)) return true;
        return var->isThisDeclarationADefinition() != VarDecl::DeclarationOnly;
    }

    // The expression a reference belongs to: up through parent expressions.
    const Expr *full_expression(const Expr *expr) const {
        const Expr *top = expr;
        while (true) {
            auto parents = context_.getParents(*top);
            if (parents.size() != 1) return top;
            const auto *outer = parents[0].get<Expr>();
            if (outer == nullptr) return top;
            top = outer;
        }
    }

    static void refs_to(const Stmt *stmt, const ValueDecl *decl, std::vector<const DeclRefExpr *> &out) {
        if (stmt == nullptr) return;
        if (const auto *unary = dyn_cast<UnaryExprOrTypeTraitExpr>(stmt)) {
            (void)unary;
            return;
        }
        if (isa<GenericSelectionExpr>(stmt)) return;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (ref->getDecl() == decl) out.push_back(ref);
        }
        for (const Stmt *child : stmt->children()) refs_to(child, decl, out);
    }

    static bool contains(const Stmt *stmt, const Stmt *part) {
        if (stmt == nullptr) return false;
        if (stmt == part) return true;
        for (const Stmt *child : stmt->children()) {
            if (contains(child, part)) return true;
        }
        return false;
    }

    // C: at the first reference to an atomic variable in its full expression,
    // each later reference marks (shape atomic_again) the operand of the
    // innermost expression holding both that holds the later one.
    void note_atomic_refs(const DeclRefExpr *ref) {
        if (context_.getLangOpts().CPlusPlus) return;
        const auto *var = dyn_cast<VarDecl>(ref->getDecl());
        if (var == nullptr || var->getType().isNull() || !var->getType()->isAtomicType()) return;
        std::vector<const DeclRefExpr *> refs;
        refs_to(full_expression(ref), var, refs);
        if (refs.size() < 2 || refs.front() != ref) return;
        for (size_t later = 1; later < refs.size(); ++later) {
            const Stmt *below = refs[later];
            while (true) {
                auto parents = context_.getParents(*below);
                if (parents.size() != 1) break;
                const auto *outer = parents[0].get<Expr>();
                if (outer == nullptr) break;
                if (contains(outer, ref)) {
                    const Stmt *operand = isa<Expr>(below) ? without_implicit_casts(cast<Expr>(below)) : below;
                    std::string &pending = pending_shape_[operand];
                    if (pending.find("atomic_again") == std::string::npos) add_pending(operand, "atomic_again");
                    break;
                }
                below = outer;
            }
        }
    }

    // A qualifier written on a function type taken from a typedef
    // (`const handler process;`): Clang drops it, the tokens keep it.
    bool qualified_function(const Decl *decl) const {
        if (context_.getLangOpts().CPlusPlus) return false;
        const TypeSourceInfo *written = nullptr;
        QualType held;
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            written = fn->getTypeSourceInfo();
            held = fn->getType();
        } else if (const auto *alias = dyn_cast<TypedefNameDecl>(decl)) {
            written = alias->getTypeSourceInfo();
            held = alias->getUnderlyingType();
        }
        if (written == nullptr || held.isNull() || !held->isFunctionType()) return false;
        TypeLoc loc = written->getTypeLoc().getUnqualifiedLoc();
        if (loc.getAs<FunctionTypeLoc>() || loc.getAs<ParenTypeLoc>() || loc.getAs<AttributedTypeLoc>()) return false;
        SourceLocation begin = decl->getBeginLoc(), name = decl->getLocation();
        if (begin.isMacroID() || name.isMacroID()) return false;
        std::pair<FileID, unsigned> from = sm_.getDecomposedLoc(begin), to = sm_.getDecomposedLoc(name);
        if (from.first != to.first || to.second <= from.second) return false;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(from.first, &invalid);
        if (invalid) return false;
        Lexer lexer(sm_.getLocForStartOfFile(from.first), context_.getLangOpts(), buffer.begin(), buffer.begin() + from.second, buffer.end());
        Token token;
        int depth = 0;
        while (!lexer.LexFromRawLexer(token) && sm_.getFileOffset(token.getLocation()) < to.second) {
            if (token.is(tok::l_paren)) ++depth;
            if (token.is(tok::r_paren)) --depth;
            if (depth != 0 || !token.is(tok::raw_identifier)) continue;
            llvm::StringRef word = token.getRawIdentifier();
            if (word == "const" || word == "volatile" || word == "restrict" || word == "_Atomic") return true;
        }
        return false;
    }

    static bool std_class(QualType type, const char *name) {
        if (type.isNull()) return false;
        const auto *record = type->getAsCXXRecordDecl();
        return record != nullptr && record->getIdentifier() != nullptr && record->getName() == name &&
               record->isInStdNamespace();
    }

    // Inside a while, do or for statement of the same function.
    bool inside_loop(const Stmt *stmt) const {
        DynTypedNode node = DynTypedNode::create(*stmt);
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.empty()) return false;
            node = parents[0];
            if (node.get<WhileStmt>() || node.get<DoStmt>() || node.get<ForStmt>() || node.get<CXXForRangeStmt>()) return true;
            if (node.get<FunctionDecl>() || node.get<LambdaExpr>() || node.get<BlockDecl>()) return false;
        }
    }

    static bool float_inside(const ASTContext &context, QualType type, int depth) {
        if (type.isNull() || depth > 8) return false;
        type = context.getBaseElementType(type.getCanonicalType());
        if (type->isRealFloatingType()) return true;
        const auto *record = type->getAsRecordDecl();
        if (record == nullptr || record->getDefinition() == nullptr) return false;
        for (const FieldDecl *field : record->getDefinition()->fields()) {
            if (float_inside(context, field->getType(), depth + 1)) return true;
        }
        return false;
    }

    // Library calls: memcmp of floating objects (mark float_memcmp at the
    // argument), cnd_wait and cnd_timedwait outside a loop (unlooped_wait), the
    // functions with hidden static state (unsafe_in_threads, when the unit
    // creates threads), and ctype functions given a plain or signed char.
    void note_library_calls(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return;
        SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
        if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return;
        llvm::StringRef name = callee->getName();
        if ((name == "memcmp" || name == "bcmp") && call->getNumArgs() == 3) {
            for (unsigned at = 0; at < 2; ++at) {
                QualType held = without_implicit_casts(call->getArg(at))->getType();
                if (held->isPointerType() && float_inside(context_, held->getPointeeType(), 0)) {
                    add_ast_mark("float_memcmp", call->getArg(at)->getBeginLoc());
                    break;
                }
            }
        }
        if ((name == "cnd_wait" || name == "cnd_timedwait") && !inside_loop(call)) add_ast_mark("unlooped_wait", call->getBeginLoc());
        if (name == "thrd_create" || name == "pthread_create") creates_threads_ = true;
        static const std::set<std::string> unsafe = {"strtok", "rand", "asctime", "ctime", "gmtime", "localtime",
                                                     "localeconv", "setlocale", "strerror", "tmpnam", "strsignal"};
        if (unsafe.count(name.str()) > 0) unsafe_calls_.push_back(call->getBeginLoc());
    }

    // The calls in a statement, not those in nested lambdas and blocks.
    static void calls_in(const Stmt *stmt, std::vector<const CallExpr *> &out) {
        if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) out.push_back(call);
        for (const Stmt *child : stmt->children()) calls_in(child, out);
    }

    // The function a call argument names, if it names one directly.
    static const FunctionDecl *named_function(const Expr *expr) {
        expr = expr->IgnoreParenImpCasts();
        if (const auto *address = dyn_cast<UnaryOperator>(expr)) {
            if (address->getOpcode() == UO_AddrOf) expr = address->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *ref = dyn_cast<DeclRefExpr>(expr);
        return ref != nullptr ? dyn_cast<FunctionDecl>(ref->getDecl()) : nullptr;
    }

    // A loop that never ends by its condition (for (;;), while (1)).
    bool endless_loop(const Stmt *stmt) const {
        const Expr *cond = nullptr;
        if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            if (loop->getCond() == nullptr) return true;
            cond = loop->getCond();
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            cond = loop->getCond();
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) {
            cond = loop->getCond();
        }
        if (cond == nullptr || cond->isValueDependent()) return false;
        Expr::EvalResult value;
        return cond->EvaluateAsInt(value, context_) && value.Val.getInt() != 0;
    }

    // Whether a statement may end without returning: a call of a noreturn or
    // jump function, an endless loop, or a call of a function whose body is not
    // seen (or that does so itself, one level deep).
    bool may_not_return(const Stmt *stmt, int depth) const {
        if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return false;
        if (endless_loop(stmt)) return true;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee == nullptr) return true;
            if (callee->isNoReturn()) return true;
            if (callee->getIdentifier() != nullptr) {
                llvm::StringRef name = callee->getName();
                if (name == "longjmp" || name == "siglongjmp" || name == "_longjmp" || name == "raise" || name == "kill") return true;
            }
            SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
            bool library = declared.isValid() && sm_.isInSystemHeader(declared);
            if (!library) {
                const FunctionDecl *defined = nullptr;
                if (!callee->hasBody(defined) || depth >= 1) return true;
                if (may_not_return(defined->getBody(), depth + 1)) return true;
            }
        }
        for (const Stmt *child : stmt->children()) {
            if (may_not_return(child, depth)) return true;
        }
        return false;
    }

    // signal, atexit, at_quick_exit, getc/putc, putenv and the uid functions:
    // collects signal calls and handlers for finish_signals, marks
    // stream_side_effect at a getc/putc stream argument with a side effect,
    // putenv_automatic at a putenv argument that is a local array, and
    // unchecked_setuid at a uid or gid change whose result is thrown away.
    void note_signal_calls(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return;
        SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
        if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return;
        llvm::StringRef name = callee->getName();
        if (name == "signal" && call->getNumArgs() == 2) {
            signal_calls_.push_back(call->getBeginLoc());
            if (const FunctionDecl *handler = named_function(call->getArg(1))) {
                signal_handlers_.insert(handler->getCanonicalDecl());
                std::string number = expansion_text(call->getArg(0));
                if (number == "SIGFPE" || number == "SIGILL" || number == "SIGSEGV" || number == "SIGBUS") {
                    fault_handlers_.insert(handler->getCanonicalDecl());
                }
            }
        }
        if ((name == "atexit" || name == "at_quick_exit") && call->getNumArgs() == 1) {
            if (const FunctionDecl *handler = named_function(call->getArg(0))) exit_handlers_.insert(handler->getCanonicalDecl());
        }
        int stream = -1;
        if ((name == "getc" || name == "getwc") && call->getNumArgs() == 1) stream = 0;
        if ((name == "putc" || name == "putwc") && call->getNumArgs() == 2) stream = 1;
        if (stream >= 0) {
            const Expr *arg = call->getArg(static_cast<unsigned>(stream));
            if (!arg->isValueDependent() && arg->HasSideEffects(context_)) add_ast_mark("stream_side_effect", sm_.getFileLoc(arg->getBeginLoc()));
        }
        if (name == "putenv" && call->getNumArgs() == 1) {
            const Expr *arg = call->getArg(0)->IgnoreParenImpCasts();
            if (const auto *address = dyn_cast<UnaryOperator>(arg)) {
                if (address->getOpcode() == UO_AddrOf) {
                    if (const auto *element = dyn_cast<ArraySubscriptExpr>(address->getSubExpr()->IgnoreParens())) arg = element->getBase()->IgnoreParenImpCasts();
                }
            }
            const auto *ref = dyn_cast<DeclRefExpr>(arg);
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            if (var != nullptr && var->hasLocalStorage() && var->getType()->isArrayType()) {
                add_ast_mark("putenv_automatic", sm_.getFileLoc(call->getArg(0)->getBeginLoc()));
            }
        }
        static const std::set<std::string> drops = {"setuid", "seteuid", "setreuid", "setresuid", "setgid", "setegid", "setregid", "setresgid", "setgroups"};
        if (drops.count(name.str()) > 0 && result_dropped(call)) {
            add_ast_mark("unchecked_setuid", call->getBeginLoc());
        }
    }

    // A call whose value is cast to void or used as a statement.
    bool result_dropped(const CallExpr *call) const {
        DynTypedNode node = DynTypedNode::create(*static_cast<const Stmt *>(call));
        for (int depth = 0; depth < 6; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return false;
            const Stmt *parent = parents[0].get<Stmt>();
            if (parent == nullptr) return false;
            if (isa<ParenExpr>(parent) || isa<ImplicitCastExpr>(parent)) {
                node = parents[0];
                continue;
            }
            if (const auto *cast = dyn_cast<ExplicitCastExpr>(parent)) return cast->getType()->isVoidType();
            return isa<CompoundStmt>(parent);
        }
        return false;
    }

    // buffer[strlen(buffer) - 1] on a buffer filled by fgets (collected for
    // finish_signals), and the reads that check the length first.
    void note_fgets_index(const Stmt *stmt) {
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (system_function(callee, "fgets") && call->getNumArgs() == 3) {
                if (const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts())) fgets_buffers_.insert(ref->getDecl());
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isComparisonOp() || binary->isLogicalOp()) {
                for (const Expr *side : {binary->getLHS(), binary->getRHS()}) {
                    if (const ValueDecl *decl = strlen_of(side)) length_checked_.insert(decl);
                }
            }
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_Deref || unary->getOpcode() == UO_LNot) {
                const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParenImpCasts());
                if (ref != nullptr) length_checked_.insert(ref->getDecl());
                if (const ValueDecl *decl = strlen_of(unary->getSubExpr())) length_checked_.insert(decl);
            }
            return;
        }
        const Expr *cond = nullptr;
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) cond = branch->getCond();
        if (const auto *loop = dyn_cast<WhileStmt>(stmt)) cond = loop->getCond();
        if (const auto *loop = dyn_cast<ForStmt>(stmt)) cond = loop->getCond();
        if (const auto *choice = dyn_cast<ConditionalOperator>(stmt)) cond = choice->getCond();
        if (cond != nullptr) {
            if (const ValueDecl *decl = strlen_of(cond)) length_checked_.insert(decl);
            return;
        }
        const auto *element = dyn_cast<ArraySubscriptExpr>(stmt);
        if (element == nullptr) return;
        const auto *base = dyn_cast<DeclRefExpr>(element->getBase()->IgnoreParenImpCasts());
        if (base == nullptr) return;
        const Expr *index = element->getIdx()->IgnoreParenImpCasts();
        Expr::EvalResult value;
        if (!index->isValueDependent() && index->EvaluateAsInt(value, context_)) {
            if (value.Val.getInt() == 0) length_checked_.insert(base->getDecl());
            return;
        }
        const auto *minus = dyn_cast<BinaryOperator>(index);
        if (minus == nullptr || minus->getOpcode() != BO_Sub || strlen_of(minus->getLHS()) != base->getDecl()) return;
        const Expr *one = minus->getRHS();
        if (one->isValueDependent() || !one->EvaluateAsInt(value, context_) || value.Val.getInt() != 1) return;
        fgets_indexes_.push_back({base->getDecl(), element->getIdx()->getBeginLoc()});
    }

    // The variable of strlen(variable), or null.
    const ValueDecl *strlen_of(const Expr *expr) const {
        const auto *call = dyn_cast<CallExpr>(expr->IgnoreParenImpCasts());
        if (call == nullptr || call->getNumArgs() != 1 || !system_function(call->getDirectCallee(), "strlen")) return nullptr;
        const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
        return ref != nullptr ? ref->getDecl() : nullptr;
    }

    // At the end of the unit: signal_in_threads at signal calls when the unit
    // creates threads; exit_in_handler at exit and jumps in atexit handlers;
    // signal_in_handler at a signal call in a handler that installs a function;
    // fault_handler_returns at the closing brace of a SIGFPE/SIGILL/SIGSEGV/SIGBUS
    // handler that always returns; fgets_last_char at unchecked
    // buffer[strlen(buffer) - 1].
    void finish_signals() {
        if (creates_threads_) {
            for (SourceLocation call : signal_calls_) add_ast_mark("signal_in_threads", call);
        }
        for (const FunctionDecl *handler : exit_handlers_) {
            const FunctionDecl *defined = nullptr;
            if (!handler->hasBody(defined)) continue;
            std::vector<const CallExpr *> calls;
            calls_in(defined->getBody(), calls);
            for (const CallExpr *call : calls) {
                const FunctionDecl *callee = call->getDirectCallee();
                for (const char *name : {"exit", "quick_exit", "longjmp", "siglongjmp", "_longjmp"}) {
                    if (system_function(callee, name)) add_ast_mark("exit_in_handler", call->getBeginLoc());
                }
            }
        }
        for (const FunctionDecl *handler : signal_handlers_) {
            const FunctionDecl *defined = nullptr;
            if (!handler->hasBody(defined)) continue;
            std::vector<const CallExpr *> calls;
            calls_in(defined->getBody(), calls);
            for (const CallExpr *call : calls) {
                if (call->getNumArgs() == 2 && system_function(call->getDirectCallee(), "signal") && named_function(call->getArg(1)) != nullptr) {
                    add_ast_mark("signal_in_handler", call->getBeginLoc());
                }
            }
        }
        for (const FunctionDecl *handler : fault_handlers_) {
            const FunctionDecl *defined = nullptr;
            if (!handler->hasBody(defined)) continue;
            const auto *body = dyn_cast<CompoundStmt>(defined->getBody());
            if (body == nullptr || may_not_return(body, 0)) continue;
            add_ast_mark("fault_handler_returns", body->getRBracLoc());
        }
        for (const auto &entry : fgets_indexes_) {
            if (fgets_buffers_.count(entry.first) > 0 && length_checked_.count(entry.first) == 0) add_ast_mark("fgets_last_char", entry.second);
        }
    }

    // A statement and its ancestors up to the function body.
    std::vector<const Stmt *> stmt_chain(const Stmt *stmt) const {
        std::vector<const Stmt *> chain{stmt};
        DynTypedNode node = DynTypedNode::create(*stmt);
        for (int depth = 0; depth < 256; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) break;
            const Stmt *parent = parents[0].get<Stmt>();
            if (parent == nullptr) break;
            chain.push_back(parent);
            node = parents[0];
        }
        return chain;
    }

    // Whether first runs before second on one path of the same function: they
    // meet in a block (first in an earlier statement), in the left side of &&,
    // || or comma, or first in the condition of an if whose branch holds second.
    bool sequenced_before(const Stmt *first, const Stmt *second) const {
        std::vector<const Stmt *> one = stmt_chain(first);
        std::vector<const Stmt *> two = stmt_chain(second);
        for (size_t at = 1; at < one.size(); ++at) {
            auto found = std::find(two.begin(), two.end(), one[at]);
            if (found == two.end()) continue;
            if (found == two.begin()) return false;
            const Stmt *meet = one[at];
            const Stmt *left = one[at - 1];
            const Stmt *right = *(found - 1);
            if (left == right) return false;
            if (const auto *block = dyn_cast<CompoundStmt>(meet)) {
                for (const Stmt *child : block->body()) {
                    if (child == left) return true;
                    if (child == right) return false;
                }
                return false;
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(meet)) {
                bool ordered = binary->getOpcode() == BO_LAnd || binary->getOpcode() == BO_LOr || binary->getOpcode() == BO_Comma;
                return ordered && left == binary->getLHS() && right == binary->getRHS();
            }
            if (const auto *branch = dyn_cast<IfStmt>(meet)) {
                return left == branch->getCond() && (right == branch->getThen() || right == branch->getElse());
            }
            return false;
        }
        return false;
    }

    // A library function by name that this unit only declares (also when the
    // user's code redeclares it).
    bool declared_library(const FunctionDecl *callee, const std::set<std::string> &names) const {
        if (callee == nullptr || callee->getIdentifier() == nullptr || names.count(callee->getName().str()) == 0) return false;
        if (callee->hasBody() || isa<CXXMethodDecl>(callee)) return false;
        return callee->getDeclContext()->getRedeclContext()->isTranslationUnit() || callee->isInStdNamespace();
    }

    // Batch 33 facts: privilege changes (uid_calls_, gid_calls_), environment
    // changes and envp uses, constant srand seeds (constant_seed), asctime of a
    // local struct tm, writes through pointers set from a string literal.
    void note_process_calls(const Stmt *stmt) {
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            const auto *param = dyn_cast<ParmVarDecl>(ref->getDecl());
            const auto *owner = param != nullptr ? dyn_cast<FunctionDecl>(param->getDeclContext()) : nullptr;
            if (owner != nullptr && owner->isMain() && param->getFunctionScopeIndex() == 2) envp_refs_.push_back(ref);
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isComparisonOp()) {
                for (const Expr *side : {binary->getLHS(), binary->getRHS()}) {
                    const auto *member = dyn_cast<MemberExpr>(side->IgnoreParenImpCasts());
                    const auto *base = member != nullptr ? dyn_cast<DeclRefExpr>(member->getBase()->IgnoreParenImpCasts()) : nullptr;
                    if (base != nullptr) fields_checked_.insert(base->getDecl());
                }
            }
            if (binary->isAssignmentOp()) note_literal_write(binary->getLHS(), binary->getLHS());
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp()) note_literal_write(unary->getSubExpr(), unary);
            if (unary->getOpcode() == UO_AddrOf) {
                if (const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParenImpCasts())) literal_unsure_.insert(ref->getDecl());
            }
            return;
        }
        if (const auto *var = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : var->decls()) {
                const auto *local = dyn_cast<VarDecl>(decl);
                if (local == nullptr || !local->hasLocalStorage() || !local->getType()->isPointerType() || local->getInit() == nullptr) continue;
                if (isa<StringLiteral>(local->getInit()->IgnoreParenCasts())) literal_pointers_.insert(local);
            }
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        static const std::set<std::string> uid = {"setuid", "seteuid", "setreuid", "setresuid"};
        static const std::set<std::string> gid = {"setgid", "setegid", "setregid", "setresgid", "setgroups"};
        static const std::set<std::string> env = {"setenv", "putenv", "unsetenv", "clearenv"};
        static const std::set<std::string> writers = {"strcpy", "strncpy", "strcat", "strncat", "strtok", "memset", "memcpy", "memmove", "sprintf", "snprintf", "gets", "fgets"};
        if (declared_library(callee, uid)) uid_calls_.push_back(call);
        if (declared_library(callee, gid)) gid_calls_.push_back(call);
        if (declared_library(callee, env)) env_calls_.push_back(call);
        if (call->getNumArgs() == 1 && system_function(callee, "srand")) {
            const Expr *seed = call->getArg(0);
            Expr::EvalResult value;
            if (!seed->isValueDependent() && seed->EvaluateAsInt(value, context_)) add_ast_mark("constant_seed", sm_.getFileLoc(seed->getBeginLoc()));
        }
        if (call->getNumArgs() == 1 && system_function(callee, "asctime")) {
            const auto *address = dyn_cast<UnaryOperator>(call->getArg(0)->IgnoreParenImpCasts());
            const auto *ref = address != nullptr && address->getOpcode() == UO_AddrOf ? dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParenImpCasts()) : nullptr;
            if (ref != nullptr && isa<VarDecl>(ref->getDecl())) asctime_args_.push_back({ref->getDecl(), call->getArg(0)->getBeginLoc()});
        }
        if (call->getNumArgs() >= 1 && callee != nullptr && callee->getIdentifier() != nullptr && writers.count(callee->getName().str()) > 0 &&
            system_function(callee, callee->getName().str().c_str())) {
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
            if (ref != nullptr) literal_writes_.push_back({ref->getDecl(), call->getArg(0)->getBeginLoc()});
        }
    }

    // A write to p[i] or *p (at where), or a new value for p itself.
    void note_literal_write(const Expr *target, const Expr *where) {
        target = target->IgnoreParenImpCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(target)) {
            literal_unsure_.insert(ref->getDecl());
            return;
        }
        const Expr *base = nullptr;
        if (const auto *element = dyn_cast<ArraySubscriptExpr>(target)) base = element->getBase();
        if (const auto *unary = dyn_cast<UnaryOperator>(target)) {
            if (unary->getOpcode() == UO_Deref) base = unary->getSubExpr();
        }
        const auto *ref = base != nullptr ? dyn_cast<DeclRefExpr>(base->IgnoreParenImpCasts()) : nullptr;
        if (ref != nullptr) literal_writes_.push_back({ref->getDecl(), where->getBeginLoc()});
    }

    // An object a signal handler may touch: volatile sig_atomic_t, an atomic
    // type, or a const object.
    static bool handler_safe_object(QualType type) {
        if (type.isConstQualified() || type->isAtomicType()) return true;
        if (std_class(type, "atomic") || std_class(type, "atomic_flag")) return true;
        if (!type.isVolatileQualified()) return false;
        for (QualType step = type; !step.isNull();) {
            const auto *named = step->getAs<TypedefType>();
            if (named == nullptr) break;
            if (named->getDecl()->getName() == "sig_atomic_t") return true;
            step = named->getDecl()->getUnderlyingType();
        }
        return false;
    }

    // The references and calls of a statement, outside lambdas, blocks and
    // unevaluated operands.
    static void refs_and_calls(const Stmt *stmt, std::vector<const DeclRefExpr *> &refs, std::vector<const CallExpr *> &calls) {
        if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt)) return;
        if (const auto *address = dyn_cast<UnaryOperator>(stmt)) {
            if (address->getOpcode() == UO_AddrOf && isa<DeclRefExpr>(address->getSubExpr()->IgnoreParens())) return;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) refs.push_back(ref);
        if (const auto *call = dyn_cast<CallExpr>(stmt)) calls.push_back(call);
        for (const Stmt *child : stmt->children()) refs_and_calls(child, refs, calls);
    }

    // The C and POSIX async-signal-safe functions.
    static bool async_safe(llvm::StringRef name) {
        static const std::set<std::string> safe = {
            "_Exit", "_exit", "abort", "quick_exit", "signal", "accept", "access", "aio_error", "aio_return", "aio_suspend",
            "alarm", "bind", "cfgetispeed", "cfgetospeed", "cfsetispeed", "cfsetospeed", "chdir", "chmod", "chown",
            "clock_gettime", "close", "connect", "creat", "dup", "dup2", "dup3", "execl", "execle", "execv", "execve",
            "faccessat", "fchdir", "fchmod", "fchmodat", "fchown", "fchownat", "fcntl", "fdatasync", "fexecve", "ffs",
            "fork", "_Fork", "fstat", "fstatat", "fsync", "ftruncate", "futimens", "getegid", "geteuid", "getgid",
            "getgroups", "getpeername", "getpgrp", "getpid", "getppid", "getsockname", "getsockopt", "getuid", "htonl",
            "htons", "kill", "link", "linkat", "listen", "longjmp", "lseek", "lstat", "memccpy", "memchr", "memcmp",
            "memcpy", "memmove", "memset", "mkdir", "mkdirat", "mkfifo", "mkfifoat", "mknod", "mknodat", "ntohl",
            "ntohs", "open", "openat", "pause", "pipe", "pipe2", "poll", "pselect", "pthread_kill", "pthread_self",
            "pthread_sigmask", "raise", "read", "readlink", "readlinkat", "recv", "recvfrom", "recvmsg", "rename",
            "renameat", "rmdir", "select", "sem_post", "send", "sendmsg", "sendto", "setgid", "setpgid", "setsid",
            "setsockopt", "setuid", "shutdown", "sigaction", "sigaddset", "sigdelset", "sigemptyset", "sigfillset",
            "sigismember", "siglongjmp", "sigpause", "sigpending", "sigprocmask", "sigqueue", "sigset", "sigsuspend",
            "sleep", "sockatmark", "socket", "socketpair", "stat", "stpcpy", "stpncpy", "strcat", "strchr", "strcmp",
            "strcpy", "strcspn", "strlen", "strncat", "strncmp", "strncpy", "strnlen", "strpbrk", "strrchr", "strspn",
            "strstr", "strtok_r", "symlink", "symlinkat", "tcdrain", "tcflow", "tcflush", "tcgetattr", "tcgetpgrp",
            "tcsendbreak", "tcsetattr", "tcsetpgrp", "time", "timer_getoverrun", "timer_gettime", "timer_settime",
            "times", "umask", "uname", "unlink", "unlinkat", "utime", "utimensat", "utimes", "wait", "waitpid",
            "wcpcpy", "wcpncpy", "wcscat", "wcschr", "wcscmp", "wcscpy", "wcscspn", "wcslen", "wcsncat", "wcsncmp",
            "wcsncpy", "wcsnlen", "wcspbrk", "wcsrchr", "wcsspn", "wcsstr", "wcstok", "wmemchr", "wmemcmp", "wmemcpy",
            "wmemmove", "wmemset", "write", "__errno_location", "__error", "_longjmp", "__sigsetjmp"};
        return safe.count(name.str()) > 0;
    }

    // At the end of the unit: privilege order, envp after an environment
    // change, asctime of unchecked fields, writes into string literals, and what
    // signal handlers call and touch.
    void finish_process_calls() {
        for (const CallExpr *group : gid_calls_) {
            for (const CallExpr *user : uid_calls_) {
                if (sequenced_before(user, group)) {
                    add_ast_mark("late_group_drop", group->getBeginLoc());
                    break;
                }
            }
        }
        for (const DeclRefExpr *ref : envp_refs_) {
            for (const CallExpr *change : env_calls_) {
                if (sequenced_before(change, ref)) {
                    add_ast_mark("stale_envp", ref->getBeginLoc());
                    break;
                }
            }
        }
        for (const auto &entry : asctime_args_) {
            if (fields_checked_.count(entry.first) == 0) add_ast_mark("unchecked_asctime", entry.second);
        }
        for (const auto &entry : literal_writes_) {
            const auto *var = dyn_cast<VarDecl>(entry.first);
            if (var != nullptr && literal_pointers_.count(var) > 0 && literal_unsure_.count(var) == 0) add_ast_mark("literal_write", entry.second);
        }
        for (const FunctionDecl *handler : signal_handlers_) {
            const FunctionDecl *defined = nullptr;
            if (!handler->hasBody(defined)) continue;
            std::vector<const DeclRefExpr *> refs;
            std::vector<const CallExpr *> calls;
            refs_and_calls(defined->getBody(), refs, calls);
            for (const DeclRefExpr *ref : refs) {
                const auto *var = dyn_cast<VarDecl>(ref->getDecl());
                if (var != nullptr && var->hasGlobalStorage() && !handler_safe_object(var->getType())) add_ast_mark("handler_shared_object", ref->getBeginLoc());
            }
            for (const CallExpr *call : calls) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee == nullptr || callee->getIdentifier() == nullptr || isa<CXXMethodDecl>(callee)) continue;
                unsigned builtin = callee->getBuiltinID();
                if (builtin != 0 && !context_.BuiltinInfo.isLibFunction(builtin) && !context_.BuiltinInfo.isPredefinedLibFunction(builtin)) continue;
                SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
                if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) continue;
                if (!async_safe(callee->getName())) add_ast_mark("unsafe_in_handler", call->getBeginLoc());
            }
        }
    }

    // Whether a function is known to let an exception out: it is not nothrow
    // and its body (looked at up to a depth) has a throwing point, or it is a
    // library function of C++ (not extern "C") with no body in the unit.
    // Functions of the user's without a body here are not known (phase 2).
    bool known_throwing(const FunctionDecl *fn, int depth) {
        if (fn == nullptr) return false;
        const auto *proto = fn->getType()->getAs<FunctionProtoType>();
        if (proto != nullptr && !isUnresolvedExceptionSpec(proto->getExceptionSpecType()) && proto->isNothrow()) return false;
        if (fn->getBuiltinID() != 0) return false;
        const FunctionDecl *canonical = fn->getCanonicalDecl();
        auto known = throwing_memo_.find(canonical);
        if (known != throwing_memo_.end()) return known->second;
        const FunctionDecl *defined = nullptr;
        bool result = false;
        if (fn->hasBody(defined) && defined->getBody() != nullptr) {
            if (depth >= 10) return false;
            throwing_memo_[canonical] = false;
            std::vector<const Stmt *> points;
            throwing_points(defined->getBody(), depth + 1, points, true);
            if (const auto *ctor = dyn_cast<CXXConstructorDecl>(defined)) {
                for (const CXXCtorInitializer *init : ctor->inits()) {
                    if (points.empty() && init->getInit() != nullptr && init->isWritten()) throwing_points(init->getInit(), depth + 1, points, true);
                }
            }
            result = !points.empty();
        } else {
            SourceLocation declared = sm_.getSpellingLoc(fn->getLocation());
            bool library = declared.isValid() && sm_.isInSystemHeader(declared);
            result = library && !fn->isExternC() && !fn->isInExternCContext();
        }
        throwing_memo_[canonical] = result;
        return result;
    }

    // The outermost points of a statement that are known to throw: a throw, a
    // new that is not nothrow, a call or construction of a known throwing
    // function.  Try blocks (with any handler), lambdas and unevaluated
    // operands are skipped.  With first_only it stops at the first point.
    void throwing_points(const Stmt *stmt, int depth, std::vector<const Stmt *> &out, bool first_only) {
        if (stmt == nullptr || (first_only && !out.empty())) return;
        if (isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt) || isa<CXXNoexceptExpr>(stmt) ||
            isa<CXXTypeidExpr>(stmt) || isa<DeclRefExpr>(stmt)) {
            return;
        }
        if (const auto *attempt = dyn_cast<CXXTryStmt>(stmt)) {
            for (unsigned at = 0; at < attempt->getNumHandlers(); ++at) throwing_points(attempt->getHandler(at)->getHandlerBlock(), depth, out, first_only);
            return;
        }
        bool point = false;
        if (isa<CXXThrowExpr>(stmt)) point = true;
        if (const auto *fresh = dyn_cast<CXXNewExpr>(stmt)) {
            const FunctionDecl *op = fresh->getOperatorNew();
            point = op != nullptr && !fresh->shouldNullCheckAllocation() && known_throwing(op, depth);
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) point = known_throwing(call->getDirectCallee(), depth);
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (!make->getConstructor()->isTrivial()) point = known_throwing(make->getConstructor(), depth);
        }
        if (point) {
            out.push_back(stmt);
            return;
        }
        for (const Stmt *child : stmt->children()) throwing_points(child, depth, out, first_only);
    }

    // C++ functions written noexcept (or throw()) with a throwing point
    // (noexcept_throw at each), and destructors with one (destructor_throw).
    void note_throwing_bodies(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !context_.getLangOpts().CPlusPlus || !context_.getLangOpts().CXXExceptions) return;
        if (!fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->isImplicit() || fn->isDefaulted()) return;
        if (fn->isTemplateInstantiation() || !user_location(sm_, fn->getLocation())) return;
        const auto *proto = fn->getType()->getAs<FunctionProtoType>();
        if (proto == nullptr) return;
        const char *code = nullptr;
        if (isa<CXXDestructorDecl>(fn)) {
            code = "destructor_throw";
        } else {
            ExceptionSpecificationType spec = proto->getExceptionSpecType();
            if (spec == EST_BasicNoexcept || spec == EST_NoexceptTrue || spec == EST_DynamicNone) code = "noexcept_throw";
        }
        if (code == nullptr) return;
        std::vector<const Stmt *> points;
        throwing_points(fn->getBody(), 0, points, false);
        for (const Stmt *point : points) add_ast_mark(code, point->getBeginLoc());
    }

    // A variable of static storage outside functions whose initialiser can
    // throw before main (not constant-initialised, not thread_local).
    bool throwing_static(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || !context_.getLangOpts().CPlusPlus || !context_.getLangOpts().CXXExceptions) return false;
        if (!var->hasGlobalStorage() || var->isLocalVarDecl() || var->getTLSKind() != VarDecl::TLS_None || var->isConstexpr()) return false;
        if (!var->isThisDeclarationADefinition() || var->getInit() == nullptr || var->getType()->isDependentType()) return false;
        if (var->isTemplated() || isa<VarTemplateSpecializationDecl>(var) || var->isStaticDataMember() && var->getTemplateInstantiationPattern() != nullptr) return false;
        if (!user_location(sm_, var->getLocation())) return false;
        if (var->hasConstantInitialization()) return false;
        std::vector<const Stmt *> points;
        throwing_points(var->getInit(), 0, points, true);
        return !points.empty();
    }

    // A local std::thread that is never named again: it is destroyed while
    // joinable.
    bool unjoined_thread(const Decl *decl) const {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || !var->isLocalVarDecl() || var->isStaticLocal() || var->isReferenced()) return false;
        if (!std_class(var->getType(), "thread") || var->getType()->isReferenceType()) return false;
        const auto *make = var->getInit() != nullptr ? dyn_cast<CXXConstructExpr>(var->getInit()->IgnoreImplicit()) : nullptr;
        if (make == nullptr || make->getNumArgs() == 0 || make->getConstructor()->isDefaultConstructor()) return false;
        return user_location(sm_, var->getLocation());
    }

    // fsetpos and fgetpos positions (finish_process_calls), and sin_port or
    // sin6_port given a host-order value: a non-zero constant or a parameter
    // not of type in_port_t (mark host_order_port at the value).
    void note_stream_positions(const Stmt *stmt) {
        if (const auto *assign = dyn_cast<BinaryOperator>(stmt)) {
            if (assign->getOpcode() != BO_Assign) return;
            const auto *member = dyn_cast<MemberExpr>(assign->getLHS()->IgnoreParenImpCasts());
            const auto *field = member != nullptr ? dyn_cast<FieldDecl>(member->getMemberDecl()) : nullptr;
            if (field == nullptr || field->getIdentifier() == nullptr || (field->getName() != "sin_port" && field->getName() != "sin6_port")) return;
            SourceLocation declared = sm_.getSpellingLoc(field->getLocation());
            if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return;
            const Expr *value = assign->getRHS()->IgnoreParenImpCasts();
            if (isa<CallExpr>(value) || expansion_text(assign->getRHS()).find("hton") != std::string::npos) return;
            bool host = false;
            Expr::EvalResult constant;
            if (!value->isValueDependent() && value->EvaluateAsInt(constant, context_)) {
                host = constant.Val.getInt() != 0;
            } else if (const auto *ref = dyn_cast<DeclRefExpr>(value)) {
                const auto *param = dyn_cast<ParmVarDecl>(ref->getDecl());
                bool network = false;
                if (param != nullptr) {
                    for (QualType step = param->getType(); !step.isNull();) {
                        const auto *named = step->getAs<TypedefType>();
                        if (named == nullptr) break;
                        if (named->getDecl()->getName() == "in_port_t") network = true;
                        step = named->getDecl()->getUnderlyingType();
                    }
                }
                host = param != nullptr && !network;
            }
            if (host) add_ast_mark("host_order_port", assign->getRHS()->getBeginLoc());
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || call->getNumArgs() != 2) return;
        const FunctionDecl *callee = call->getDirectCallee();
        bool set = system_function(callee, "fsetpos");
        bool get = system_function(callee, "fgetpos");
        if (!set && !get) return;
        const auto *address = dyn_cast<UnaryOperator>(call->getArg(1)->IgnoreParenImpCasts());
        const auto *place = address != nullptr && address->getOpcode() == UO_AddrOf ? dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParenImpCasts()) : nullptr;
        if (place == nullptr) return;
        const auto *stream = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
        const ValueDecl *from = stream != nullptr ? stream->getDecl() : nullptr;
        if (set) position_sets_.push_back({place->getDecl(), from, call->getArg(1)->getBeginLoc()});
        if (get) position_gets_.push_back({place->getDecl(), from});
    }

    // fsetpos of a position that no fgetpos of the same stream filled.
    void finish_positions() {
        for (const PositionUse &use : position_sets_) {
            bool filled = false;
            for (const auto &get : position_gets_) {
                if (get.first != use.position) continue;
                if (get.second == nullptr || use.stream == nullptr || get.second == use.stream) filled = true;
            }
            if (!filled) add_ast_mark("foreign_position", use.where);
        }
    }

    // The parameter of a function template (or generic lambda) declared T&&
    // with T a template type parameter of that same function: a forwarding
    // reference.
    static bool forwarding_param(const ValueDecl *decl) {
        const auto *param = dyn_cast_or_null<ParmVarDecl>(decl);
        if (param == nullptr) return false;
        const auto *ref = param->getType()->getAs<RValueReferenceType>();
        if (ref == nullptr) return false;
        QualType pointee = ref->getPointeeTypeAsWritten();
        if (pointee.hasQualifiers()) return false;
        const auto *parm_type = pointee->getAs<TemplateTypeParmType>();
        if (parm_type == nullptr) return false;
        const auto *fn = dyn_cast<FunctionDecl>(param->getDeclContext());
        const FunctionTemplateDecl *tmpl = fn != nullptr ? fn->getDescribedFunctionTemplate() : nullptr;
        if (tmpl == nullptr) return false;
        const TemplateParameterList *own = tmpl->getTemplateParameters();
        return parm_type->getDepth() == own->getDepth() && parm_type->getIndex() < own->size() &&
               isa<TemplateTypeParmDecl>(own->getParam(parm_type->getIndex()));
    }

    // Batch 35 statement facts: a forwarding reference passed on without
    // std::forward (mark unforwarded), throw operands that can throw
    // (throwing_operand), atoi-style conversions and strto* without an end
    // pointer (unchecked_conversion), device names opened (device_path),
    // narrow/wide strings cast into the other family (wrong_width_string),
    // and the facts of readlink, stat/open and fgets failure.
    void note_batch35(const Stmt *stmt) {
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (!forwarding_param(ref->getDecl())) return;
            auto parents = context_.getParents(*ref);
            if (parents.size() != 1) return;
            const auto *call = parents[0].get<CallExpr>();
            const auto *make = parents[0].get<CXXConstructExpr>();
            const auto *unresolved = parents[0].get<CXXUnresolvedConstructExpr>();
            bool argument = false;
            if (call != nullptr && !isa<CXXOperatorCallExpr>(call) && call->getCallee() != ref) {
                for (const Expr *arg : call->arguments()) argument = argument || arg == ref;
                std::string callee = expansion_text(call->getCallee());
                if (callee.find("forward") != std::string::npos || callee.find("move") != std::string::npos) argument = false;
            }
            if (make != nullptr && make->getNumArgs() > 0 && !make->isElidable()) {
                for (const Expr *arg : make->arguments()) argument = argument || arg == ref;
            }
            if (unresolved != nullptr) {
                for (const Expr *arg : unresolved->arguments()) argument = argument || arg == ref;
            }
            if (argument && single_plain_use(ref)) add_ast_mark("unforwarded", ref->getBeginLoc());
            return;
        }
        if (const auto *raise = dyn_cast<CXXThrowExpr>(stmt)) {
            if (!context_.getLangOpts().CXXExceptions || raise->getSubExpr() == nullptr || raise->isTypeDependent()) return;
            const Expr *operand = raise->getSubExpr()->IgnoreImplicit();
            while (true) {
                if (const auto *cast = dyn_cast<CXXFunctionalCastExpr>(operand)) { operand = cast->getSubExpr()->IgnoreImplicit(); continue; }
                if (const auto *bind = dyn_cast<CXXBindTemporaryExpr>(operand)) { operand = bind->getSubExpr()->IgnoreImplicit(); continue; }
                if (const auto *temp = dyn_cast<MaterializeTemporaryExpr>(operand)) { operand = temp->getSubExpr()->IgnoreImplicit(); continue; }
                break;
            }
            std::vector<const Stmt *> points;
            const auto *make = dyn_cast<CXXConstructExpr>(operand);
            const CXXRecordDecl *record = make != nullptr ? make->getConstructor()->getParent() : nullptr;
            if (record != nullptr && record->isInStdNamespace()) {
                for (const Expr *arg : make->arguments()) throwing_points(arg, 0, points, true);
            } else {
                throwing_points(operand, 0, points, true);
            }
            if (!points.empty()) add_ast_mark("throwing_operand", raise->getSubExpr()->getBeginLoc());
            return;
        }
        if (const auto *assign = dyn_cast<BinaryOperator>(stmt)) {
            if (!assign->isAssignmentOp()) return;
            const Expr *target = assign->getLHS()->IgnoreParenImpCasts();
            const Expr *base = nullptr;
            if (const auto *element = dyn_cast<ArraySubscriptExpr>(target)) base = element->getBase();
            if (const auto *deref = dyn_cast<UnaryOperator>(target)) {
                if (deref->getOpcode() == UO_Deref) base = deref->getSubExpr();
            }
            const auto *ref = base != nullptr ? dyn_cast<DeclRefExpr>(base->IgnoreParenImpCasts()) : nullptr;
            if (ref != nullptr) buffer_writes_.push_back({ref->getDecl(), assign});
            return;
        }
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            note_fgets_failure(branch);
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return;
        SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
        if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return;
        llvm::StringRef name = callee->getName();
        if (name == "atoi" || name == "atol" || name == "atoll" || name == "atof") add_ast_mark("unchecked_conversion", call->getBeginLoc());
        static const std::set<std::string> strto = {"strtol", "strtoll", "strtoul", "strtoull", "strtod", "strtof", "strtold", "strtoimax", "strtoumax",
                                                    "wcstol", "wcstoll", "wcstoul", "wcstoull", "wcstod", "wcstof", "wcstold"};
        if (strto.count(name.str()) > 0 && call->getNumArgs() >= 2) {
            const Expr *end = call->getArg(1);
            if (end->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull) add_ast_mark("unchecked_conversion", call->getBeginLoc());
        }
        if ((name == "fopen" || name == "open" || name == "freopen" || name == "open64" || name == "fopen64") && call->getNumArgs() >= 1) {
            const auto *text = dyn_cast<StringLiteral>(call->getArg(0)->IgnoreParenImpCasts());
            if (text != nullptr && text->getCharByteWidth() == 1 && device_name(text->getString())) add_ast_mark("device_path", call->getArg(0)->getBeginLoc());
        }
        bool narrow = name.starts_with("str");
        bool wide = name.starts_with("wcs");
        if (narrow || wide) {
            for (unsigned at = 0; at < call->getNumArgs(); ++at) {
                const auto *cast = dyn_cast<ExplicitCastExpr>(call->getArg(at)->IgnoreParenImpCasts());
                if (cast == nullptr || !cast->getType()->isPointerType()) continue;
                QualType from = cast->getSubExpr()->IgnoreParenImpCasts()->getType();
                if (!from->isPointerType()) continue;
                QualType held = from->getPointeeType().getCanonicalType().getUnqualifiedType();
                QualType made = cast->getType()->getPointeeType().getCanonicalType().getUnqualifiedType();
                bool held_wide = held->isWideCharType() || held->isChar16Type() || held->isChar32Type() || wide_typedef(from->getPointeeType());
                bool made_narrow = made->isCharType();
                bool held_narrow = held->isCharType();
                bool made_wide = made->isWideCharType() || wide_typedef(cast->getType()->getPointeeType());
                if ((narrow && made_narrow && held_wide) || (wide && made_wide && held_narrow)) add_ast_mark("wrong_width_string", cast->getSubExpr()->getBeginLoc());
            }
        }
        note_sync_call(call, name);
        if ((name == "cnd_wait" || name == "cnd_timedwait" || name == "pthread_cond_wait" || name == "pthread_cond_timedwait") && call->getNumArgs() >= 2) {
            std::string cond = static_object_address(call->getArg(0));
            std::string lock = static_object_address(call->getArg(1));
            if (!cond.empty() && !lock.empty() && !call->getBeginLoc().isMacroID()) cond_waits_.push_back({cond, lock, call->getArg(1)});
        }
        if (name == "readlink" && call->getNumArgs() == 3) {
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(1)->IgnoreParenImpCasts());
            if (ref != nullptr) readlinks_.push_back({ref->getDecl(), call});
        }
        if ((name == "stat" || name == "lstat") && call->getNumArgs() == 2) {
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
            if (ref != nullptr) path_checks_.push_back({ref->getDecl(), call});
        }
        if ((name == "open" || name == "fopen" || name == "open64" || name == "fopen64") && call->getNumArgs() >= 2) {
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
            bool nofollow = name.starts_with("open") && expansion_text(call->getArg(1)).find("O_NOFOLLOW") != std::string::npos;
            if (ref != nullptr && !nofollow) path_opens_.push_back({ref->getDecl(), call});
        }
        // a const char * argument: the buffer read as a string
        for (unsigned at = 0; at < call->getNumArgs() && at < callee->getNumParams(); ++at) {
            QualType param = callee->getParamDecl(at)->getType();
            if (!param->isPointerType() || !param->getPointeeType().isConstQualified() || !param->getPointeeType()->isCharType()) continue;
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(at)->IgnoreParenImpCasts());
            if (ref != nullptr) string_reads_.push_back({ref->getDecl(), ref});
        }
    }

    // A type spelled through the typedef wchar_t, char16_t or char32_t (C).
    static bool wide_typedef(QualType type) {
        for (QualType step = type; !step.isNull();) {
            const auto *named = step->getAs<TypedefType>();
            if (named == nullptr) return false;
            llvm::StringRef name = named->getDecl()->getName();
            if (name == "wchar_t" || name == "char16_t" || name == "char32_t") return true;
            step = named->getDecl()->getUnderlyingType();
        }
        return false;
    }

    // The only reference to its parameter in the function, not inside a loop
    // or a pack expansion (where forwarding would move the object twice).
    bool single_plain_use(const DeclRefExpr *ref) const {
        const auto *param = cast<ParmVarDecl>(ref->getDecl());
        const auto *fn = dyn_cast<FunctionDecl>(param->getDeclContext());
        if (fn == nullptr || fn->getBody() == nullptr || inside_loop(ref)) return false;
        std::vector<const Stmt *> work{fn->getBody()};
        int uses = 0;
        while (!work.empty()) {
            const Stmt *here = work.back();
            work.pop_back();
            if (here == nullptr) continue;
            if (const auto *other = dyn_cast<DeclRefExpr>(here)) {
                if (other->getDecl() == param) ++uses;
            }
            for (const Stmt *child : here->children()) work.push_back(child);
        }
        if (uses != 1) return false;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Stmt *>(ref));
        for (int depth = 0; depth < 64; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return true;
            node = parents[0];
            if (node.get<PackExpansionExpr>() != nullptr || node.get<CXXFoldExpr>() != nullptr) return false;
            if (node.get<FunctionDecl>() != nullptr) return true;
        }
        return true;
    }

    // Literal names of devices: /dev/..., and the reserved DOS names.
    static bool device_name(llvm::StringRef path) {
        if (path.starts_with("/dev/")) return true;
        std::string lower = path.lower();
        size_t dot = lower.find('.');
        std::string stem = dot == std::string::npos ? lower : lower.substr(0, dot);
        static const std::set<std::string> dos = {"con", "nul", "prn", "aux", "com1", "com2", "com3", "com4", "lpt1", "lpt2", "lpt3"};
        return dos.count(stem) > 0;
    }

    // if (fgets(b, ...) == NULL) or !fgets(...): the first use of b in the
    // failure branch before b is written (mark failed_fgets_buffer).
    void note_fgets_failure(const IfStmt *branch) {
        const Expr *cond = branch->getCond()->IgnoreParenImpCasts();
        const CallExpr *call = nullptr;
        bool failure_then = true;
        if (const auto *not_op = dyn_cast<UnaryOperator>(cond)) {
            if (not_op->getOpcode() == UO_LNot) call = dyn_cast<CallExpr>(not_op->getSubExpr()->IgnoreParenImpCasts());
        } else if (const auto *compare = dyn_cast<BinaryOperator>(cond)) {
            if (compare->getOpcode() == BO_EQ || compare->getOpcode() == BO_NE) {
                failure_then = compare->getOpcode() == BO_EQ;
                const Expr *left = compare->getLHS()->IgnoreParenImpCasts();
                const Expr *right = compare->getRHS()->IgnoreParenImpCasts();
                if (right->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull) call = dyn_cast<CallExpr>(left);
                else if (left->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull) call = dyn_cast<CallExpr>(right);
            }
        } else {
            call = dyn_cast<CallExpr>(cond);
            failure_then = false;
        }
        if (call == nullptr || call->getNumArgs() != 3) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (!system_function(callee, "fgets") && !system_function(callee, "fgetws")) return;
        const auto *buffer = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
        if (buffer == nullptr) return;
        const Stmt *failed = failure_then ? branch->getThen() : branch->getElse();
        if (failed == nullptr) return;
        std::vector<const Stmt *> steps;
        if (const auto *block = dyn_cast<CompoundStmt>(failed)) {
            for (const Stmt *child : block->body()) steps.push_back(child);
        } else {
            steps.push_back(failed);
        }
        for (const Stmt *step : steps) {
            std::vector<const DeclRefExpr *> refs;
            std::vector<const CallExpr *> calls;
            refs_and_calls(step, refs, calls);
            const DeclRefExpr *use = nullptr;
            for (const DeclRefExpr *ref : refs) {
                if (ref->getDecl() == buffer->getDecl()) {
                    use = ref;
                    break;
                }
            }
            if (use == nullptr) continue;
            if (const auto *assign = dyn_cast<BinaryOperator>(step->IgnoreContainers())) {
                if (assign->isAssignmentOp()) return;
            }
            for (const CallExpr *inner : calls) {
                const FunctionDecl *fn = inner->getDirectCallee();
                if (fn == nullptr || fn->getIdentifier() == nullptr || inner->getNumArgs() == 0) continue;
                static const std::set<std::string> writers = {"memset", "strcpy", "strncpy", "snprintf", "sprintf", "memcpy", "fgets", "strcat"};
                const auto *first = dyn_cast<DeclRefExpr>(inner->getArg(0)->IgnoreParenImpCasts());
                if (writers.count(fn->getName().str()) > 0 && first != nullptr && first->getDecl() == buffer->getDecl()) return;
            }
            add_ast_mark("failed_fgets_buffer", use->getBeginLoc());
            return;
        }
    }

    // readlink results read as strings without a write in between
    // (unterminated_link), opens of a path that stat/lstat looked at first
    // (checked_then_opened).
    // `&object`, `&object.member`, `&object[2]` of an object with static
    // storage duration: the same text names the same object everywhere
    std::string static_object_address(const Expr *arg) const {
        const auto *unary = dyn_cast<UnaryOperator>(arg->IgnoreParenImpCasts());
        if (unary == nullptr || unary->getOpcode() != UO_AddrOf) return "";
        const Expr *step = unary->getSubExpr()->IgnoreParenImpCasts();
        for (int depth = 0; depth < 16; ++depth) {
            if (const auto *member = dyn_cast<MemberExpr>(step)) {
                if (member->isArrow()) return "";
                step = member->getBase()->IgnoreParenImpCasts();
                continue;
            }
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(step)) {
                __int128 value = 0;
                if (!literal_value(index->getIdx(), value)) return "";
                step = index->getBase()->IgnoreParenImpCasts();
                continue;
            }
            break;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(step);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasGlobalStorage() || var->isTemplated()) return "";
        return object_key(unary->getSubExpr());
    }
    // waits on one condition variable with another mutex than its first wait
    // (mark condition_other_mutex at the mutex argument, OC-0225)
    void finish_condition_waits() {
        std::map<std::string, std::string> first;
        std::set<const Expr *> marked;
        for (const auto &wait : cond_waits_) {
            auto known = first.find(std::get<0>(wait));
            if (known == first.end()) {
                first[std::get<0>(wait)] = std::get<1>(wait);
                continue;
            }
            if (known->second == std::get<1>(wait) || marked.count(std::get<2>(wait)) > 0) continue;
            SourceLocation place = sm_.getExpansionLoc(std::get<2>(wait)->getBeginLoc());
            if (!place.isValid() || !user_location(sm_, place)) continue;
            marked.insert(std::get<2>(wait));
            add_ast_mark("condition_other_mutex", place);
        }
    }

    // OC-0220 / OC-0226: synchronisation objects and thread-specific storage
    // keys with static storage that are used in the unit but never initialised
    // there (no mtx_init, cnd_init, pthread_*_init or tss_create on them, no
    // initialiser, address never given to a project function), when the
    // object is not visible to other units (mark sync_uninitialized and
    // tss_uncreated at the first use).
    static bool sync_typed(QualType type, std::initializer_list<llvm::StringRef> names) {
        for (QualType step = type; !step.isNull();) {
            const auto *named = step->getAs<TypedefType>();
            if (named == nullptr) return false;
            for (llvm::StringRef name : names) {
                if (named->getDecl()->getName() == name) return true;
            }
            step = named->getDecl()->getUnderlyingType();
        }
        return false;
    }
    // the static object behind `&object` (or `object` for keys) and its key
    const VarDecl *sync_object(const Expr *arg, bool address, std::string &key) const {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (address) {
            const auto *unary = dyn_cast<UnaryOperator>(plain);
            if (unary == nullptr || unary->getOpcode() != UO_AddrOf) return nullptr;
            plain = unary->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasGlobalStorage() || var->isTemplated()) return nullptr;
        key = std::to_string(reinterpret_cast<uintptr_t>(var->getCanonicalDecl()));
        return var;
    }
    void note_sync_call(const CallExpr *call, llvm::StringRef name) {
        static const std::set<std::string> inits = {"mtx_init", "cnd_init", "pthread_mutex_init", "pthread_cond_init", "tss_create", "pthread_key_create"};
        static const std::set<std::string> uses = {"mtx_lock", "mtx_timedlock", "mtx_trylock", "mtx_unlock", "mtx_destroy", "cnd_signal", "cnd_broadcast",
                                                   "cnd_destroy", "cnd_wait", "cnd_timedwait", "pthread_mutex_lock", "pthread_mutex_trylock",
                                                   "pthread_mutex_unlock", "pthread_mutex_destroy", "pthread_cond_signal", "pthread_cond_broadcast",
                                                   "pthread_cond_destroy", "pthread_cond_wait", "pthread_cond_timedwait"};
        static const std::set<std::string> key_uses = {"tss_get", "tss_set", "tss_delete", "pthread_getspecific", "pthread_setspecific", "pthread_key_delete"};
        std::string key;
        if (inits.count(name.str()) > 0 && call->getNumArgs() >= 1) {
            if (sync_object(call->getArg(0), true, key) != nullptr) sync_initialized_.insert(key);
            return;
        }
        if (uses.count(name.str()) > 0) {
            unsigned count = name.contains("wait") ? std::min(2U, call->getNumArgs()) : std::min(1U, call->getNumArgs());
            for (unsigned at = 0; at < count; ++at) {
                if (const VarDecl *var = sync_object(call->getArg(at), true, key)) sync_uses_.push_back({key, var, call->getArg(at), false});
            }
            return;
        }
        if (key_uses.count(name.str()) > 0 && call->getNumArgs() >= 1) {
            if (const VarDecl *var = sync_object(call->getArg(0), false, key)) sync_uses_.push_back({key, var, call->getArg(0), true});
        }
    }
    // `&object` of a synchronisation object or key given to anything but the
    // library (a project init function may initialise it)
    void note_batch110(const Stmt *stmt) {
        const auto *unary = dyn_cast<UnaryOperator>(stmt);
        if (unary == nullptr || unary->getOpcode() != UO_AddrOf) return;
        std::string key;
        const VarDecl *var = sync_object(unary, true, key);
        if (var == nullptr || !sync_typed(var->getType(), {"mtx_t", "cnd_t", "tss_t", "pthread_mutex_t", "pthread_cond_t", "pthread_key_t"})) return;
        const auto *call = dyn_cast_or_null<CallExpr>(plain_parent(unary));
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee != nullptr && sm_.isInSystemHeader(sm_.getSpellingLoc(callee->getLocation()))) return;
        sync_initialized_.insert(key);
    }
    void finish_sync_uses() {
        std::set<std::string> reported;
        for (const SyncUse &use : sync_uses_) {
            const VarDecl *var = use.var;
            if (sync_initialized_.count(use.key) > 0 || reported.count(use.key) > 0) continue;
            reported.insert(use.key);
            // visible to other units: they may initialise it (phase 2)
            if (var->isExternallyVisible() || var->hasExternalStorage()) continue;
            bool initialised = false;
            for (const VarDecl *redecl : var->redecls()) initialised = initialised || redecl->hasInit();
            if (initialised) continue;
            if (use.key_use ? !sync_typed(var->getType(), {"tss_t", "pthread_key_t"}) : !sync_typed(var->getType(), {"mtx_t", "cnd_t", "pthread_mutex_t", "pthread_cond_t"})) continue;
            SourceLocation place = sm_.getExpansionLoc(use.arg->getBeginLoc());
            if (!place.isValid() || !user_location(sm_, place)) continue;
            add_ast_mark(use.key_use ? "tss_uncreated" : "sync_uninitialized", place);
        }
    }
    void finish_batch35() {
        finish_condition_waits();
        finish_sync_uses();
        for (const auto &read : string_reads_) {
            for (const auto &link : readlinks_) {
                if (link.first != read.first || !sequenced_before(link.second, read.second)) continue;
                bool written = false;
                for (const auto &write : buffer_writes_) {
                    if (write.first == read.first && sequenced_before(link.second, write.second) && sequenced_before(write.second, read.second)) written = true;
                }
                if (!written) {
                    add_ast_mark("unterminated_link", read.second->getBeginLoc());
                    break;
                }
            }
        }
        for (const auto &opened : path_opens_) {
            for (const auto &checked : path_checks_) {
                if (checked.first == opened.first && sequenced_before(checked.second, opened.second)) {
                    add_ast_mark("checked_then_opened", opened.second->getBeginLoc());
                    break;
                }
            }
        }
    }

    // Macros defined in the main file, and the macros referenced anywhere
    // (expanded, tested, undefined): unused_macro for the rest at the end.
    void note_main_define(const Token &name, const MacroInfo *info) {
        if (info == nullptr || !sm_.isInMainFile(name.getLocation())) return;
        if (const IdentifierInfo *ident = name.getIdentifierInfo()) {
            if (guard_candidates_.count(ident->getName().str()) > 0) return;
        }
        main_macros_.push_back({info, name.getLocation()});
    }
    void note_macro_use(const MacroDefinition &definition) {
        if (const MacroInfo *info = definition.getMacroInfo()) used_macros_.insert(info);
    }
    // A user macro expanded in the source text: at the place of its name, the
    // macro and where it is defined (FileRec.macro_marks for marks a rule moved
    // to the file before marking it).
    std::map<std::pair<FileID, unsigned>, std::pair<std::string, SourceLocation>> user_expansions_;
    void note_user_expansion(const Token &name, const MacroDefinition &definition) {
        const MacroInfo *info = definition.getMacroInfo();
        const IdentifierInfo *ident = name.getIdentifierInfo();
        SourceLocation at = name.getLocation();
        if (info == nullptr || ident == nullptr || info->tokens().empty() || !at.isFileID() || !user_location(sm_, at)) return;
        SourceLocation defined = info->getDefinitionLoc();
        if (!defined.isFileID() || !user_location(sm_, defined)) return;
        user_expansions_[sm_.getDecomposedLoc(at)] = {ident->getName().str(), defined};
    }
    void note_ifndef(const Token &name, const MacroDefinition &definition) {
        if (definition.getMacroInfo() == nullptr) {
            if (const IdentifierInfo *ident = name.getIdentifierInfo()) guard_candidates_.insert(ident->getName().str());
        }
        note_macro_use(definition);
    }

    // A statement after return, break, continue, goto, throw or a call of a
    // noreturn function in the same block (mark dead_statement at it), unless
    // it holds a label, case or default, or either comes from a macro.
    void note_dead_statements(const CompoundStmt *block) {
        const Stmt *previous = nullptr;
        for (const Stmt *child : block->body()) {
            if (previous != nullptr && ends_flow(previous) && !holds_label(child) && !child->getBeginLoc().isMacroID() &&
                !previous->getBeginLoc().isMacroID() && !isa<NullStmt>(child) && !directive_between(previous, child)) {
                add_ast_mark("dead_statement", child->getBeginLoc());
                return;
            }
            previous = child;
        }
    }
    // A preprocessor directive between two statements (the second may be
    // reachable in another configuration).
    bool directive_between(const Stmt *first, const Stmt *second) const {
        SourceLocation from = first->getEndLoc();
        SourceLocation to = second->getBeginLoc();
        if (from.isMacroID() || to.isMacroID() || sm_.getFileID(from) != sm_.getFileID(to)) return true;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(sm_.getFileID(from), &invalid);
        if (invalid) return true;
        unsigned start = sm_.getFileOffset(from);
        unsigned end = sm_.getFileOffset(to);
        if (end <= start || end > buffer.size()) return true;
        llvm::StringRef gap = buffer.slice(start, end);
        size_t line = gap.find('\n');
        while (line != llvm::StringRef::npos) {
            llvm::StringRef rest = gap.drop_front(line + 1).ltrim(" \t");
            if (rest.starts_with("#")) return true;
            line = gap.find('\n', line + 1);
        }
        return false;
    }
    static bool ends_flow(const Stmt *stmt) {
        if (isa<ReturnStmt>(stmt) || isa<BreakStmt>(stmt) || isa<ContinueStmt>(stmt) || isa<GotoStmt>(stmt)) return true;
        const auto *expr = dyn_cast<Expr>(stmt);
        if (expr == nullptr) return false;
        expr = expr->IgnoreParenImpCasts();
        if (const auto *voided = dyn_cast<CStyleCastExpr>(expr)) expr = voided->getSubExpr()->IgnoreParenImpCasts();
        if (isa<CXXThrowExpr>(expr)) return true;
        const auto *call = dyn_cast<CallExpr>(expr);
        return call != nullptr && call->getDirectCallee() != nullptr && call->getDirectCallee()->isNoReturn();
    }
    static bool holds_label(const Stmt *stmt) {
        if (stmt == nullptr) return false;
        if (isa<LabelStmt>(stmt) || isa<SwitchCase>(stmt)) return true;
        if (isa<SwitchStmt>(stmt)) return false;
        for (const Stmt *child : stmt->children()) {
            if (holds_label(child)) return true;
        }
        return false;
    }

    // A comparison of EOF with a char operand (mark eof_char at the operand).
    void note_eof_compare(const BinaryOperator *compare) {
        if (compare->getOpcode() != BO_EQ && compare->getOpcode() != BO_NE) return;
        for (int side = 0; side < 2; ++side) {
            const Expr *eof = side == 0 ? compare->getLHS() : compare->getRHS();
            const Expr *other = side == 0 ? compare->getRHS() : compare->getLHS();
            if (expansion_text(eof) != "EOF") continue;
            const Expr *bare = other->IgnoreParenImpCasts();
            if (bare->getType()->isCharType()) add_ast_mark("eof_char", other->getBeginLoc());
        }
    }

    // C: a literal 0 or (void *)0 used as a null pointer, not spelled NULL
    // (mark literal_null at it).
    void note_literal_null(const ImplicitCastExpr *cast) {
        if (context_.getLangOpts().CPlusPlus || cast->getCastKind() != CK_NullToPointer) return;
        const Expr *inner = cast->getSubExpr()->IgnoreParens();
        if (const auto *voided = dyn_cast<CStyleCastExpr>(inner)) inner = voided->getSubExpr()->IgnoreParenImpCasts();
        const auto *literal = dyn_cast<IntegerLiteral>(inner);
        if (literal == nullptr || literal->getValue() != 0) return;
        SourceLocation at = cast->getSubExpr()->getBeginLoc();
        if (at.isMacroID() && !sm_.isMacroArgExpansion(at)) return;
        auto up = context_.getParents(*cast);
        if (up.size() == 1) {
            if (const auto *list = up[0].get<InitListExpr>()) {
                const InitListExpr *written = list->isSemanticForm() && list->getSyntacticForm() != nullptr ? list->getSyntacticForm() : list;
                if (written->getNumInits() == 1) return;   // {0}
            }
        }
        for (SourceLocation walk = at; walk.isMacroID(); walk = sm_.getImmediateMacroCallerLoc(walk)) {
            if (Lexer::getImmediateMacroName(walk, sm_, context_.getLangOpts()) == "NULL") return;
        }
        add_ast_mark("literal_null", at);
    }

    // C: a static object (file scope with internal linkage, or a static local)
    // that nothing refers to.
    bool unused_static(const Decl *decl) const {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || context_.getLangOpts().CPlusPlus || !var->hasGlobalStorage() || var->isReferenced()) return false;
        if (var->hasExternalStorage() || var->getType().isVolatileQualified() || var->getLocation().isMacroID()) return false;
        if (var->hasAttr<UnusedAttr>() || var->hasAttr<UsedAttr>() || var->hasAttr<SectionAttr>() || var->hasAttr<AliasAttr>()) return false;
        bool internal = var->isStaticLocal() || (var->isFileVarDecl() && var->getFormalLinkage() == Linkage::Internal);
        if (!internal || !var->isThisDeclarationADefinition()) return false;
        for (const VarDecl *other : var->redecls()) {
            if (other->isReferenced()) return false;
        }
        return user_location(sm_, var->getLocation()) && sm_.isInMainFile(sm_.getExpansionLoc(var->getLocation()));
    }

    // OC-0326: a value written to a local object that no path reads afterwards
    // (liveness after the write, like a dead-store check). Left out: constant
    // initialisers, volatile objects, objects whose address is taken, references,
    // statics, writes spelled in macros, and functions with inline assembly or
    // setjmp.
    class DeadStoreObserver : public LiveVariables::Observer {
    public:
        DeadStoreObserver(Tables &tables, const std::set<const VarDecl *> &escaped) : tables_(tables), escaped_(escaped) {}

        void observeStmt(const Stmt *stmt, const CFGBlock *, const LiveVariables::LivenessValues &live) override {
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (!binary->isAssignmentOp()) return;
                const auto *ref = dyn_cast<DeclRefExpr>(binary->getLHS()->IgnoreParenCasts());
                const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                if (var != nullptr && candidate(var) && !live.isLive(var)) tables_.mark_dead_store(binary->getLHS()->getBeginLoc());
            } else if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var == nullptr || var->getInit() == nullptr || !candidate(var) || live.isLive(var)) continue;
                    const Expr *init = var->getInit()->IgnoreParenImpCasts();
                    if (init->isEvaluatable(tables_.context_) || isa<InitListExpr>(init) || init->getType()->isRecordType()) continue;
                    if (!init->isNullPointerConstant(tables_.context_, Expr::NPC_ValueDependentIsNotNull) && tables_.read_somewhere(var))
                        tables_.mark_dead_store(var->getLocation());
                }
            }
        }

    private:
        bool candidate(const VarDecl *var) const {
            return var->hasLocalStorage() && !var->getType()->isReferenceType() &&
                   !var->getType().isVolatileQualified() && !var->getType()->isRecordType() && !var->getType()->isArrayType() &&
                   escaped_.count(var) == 0 && !var->hasAttr<UnusedAttr>() && !var->hasAttr<CleanupAttr>();
        }

        Tables &tables_;
        const std::set<const VarDecl *> &escaped_;
    };

    std::set<const VarDecl *> dead_store_reads_;

    bool read_somewhere(const VarDecl *var) const { return dead_store_reads_.count(var) > 0; }

    void mark_dead_store(SourceLocation loc) {
        if (loc.isInvalid() || loc.isMacroID() || !user_location(sm_, loc)) return;
        add_ast_mark("dead_store", loc);
    }

    // OC-0447: a local pointer that is freed (free, delete) on every path that
    // reaches a dereference, a call argument or a second free, with no write to
    // the pointer in between (a must-analysis over the CFG: one path without the
    // free keeps it silent). Left out: pointers whose address is taken, captured
    // or passed by reference, volatile pointers, and functions with asm, setjmp,
    // lambdas or blocks; realloc is not followed.
    using FreedSet = std::set<const VarDecl *>;

    const Stmt *plain_parent(const Stmt *stmt) const {
        const Stmt *here = stmt;
        for (int guard = 0; guard < 64; ++guard) {
            auto parents = context_.getParents(*here);
            if (parents.empty()) return nullptr;
            const Stmt *up = parents[0].get<Stmt>();
            if (up == nullptr) return nullptr;
            if (!isa<ParenExpr>(up) && !isa<ImplicitCastExpr>(up)) return up;
            here = up;
        }
        return nullptr;
    }

    const Expr *freed_operand(const Stmt *stmt) const {
        if (const auto *gone = dyn_cast<CXXDeleteExpr>(stmt)) return gone->getArgument();
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || call->getNumArgs() != 1) return nullptr;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr || callee->getName() != "free") return nullptr;
        const DeclContext *scope = callee->getDeclContext()->getRedeclContext();
        if (!scope->isTranslationUnit() && !scope->isStdNamespace()) return nullptr;
        return call->getArg(0);
    }

    static const VarDecl *pointer_var(const Expr *expr) {
        const auto *ref = expr != nullptr ? dyn_cast<DeclRefExpr>(expr->IgnoreParenImpCasts()) : nullptr;
        return ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
    }

    // one CFG element; reports only when `report` is set
    void freed_step(const Stmt *stmt, FreedSet &freed, const FreedSet &tracked, bool report) {
        if (const Expr *operand = freed_operand(stmt)) {
            const VarDecl *var = pointer_var(operand);
            if (var == nullptr || tracked.count(var) == 0) return;
            if (report && freed.count(var) > 0) mark_freed_use("double_free", operand->IgnoreParenImpCasts()->getBeginLoc());
            freed.insert(var);
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isAssignmentOp()) {
                if (const VarDecl *var = pointer_var(binary->getLHS())) freed.erase(var);
            }
            return;
        }
        if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : group->decls()) {
                if (const auto *var = dyn_cast<VarDecl>(decl)) freed.erase(var);
            }
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || freed.count(var) == 0) return;
        auto parents = context_.getParents(*ref);
        const Stmt *direct = parents.empty() ? nullptr : parents[0].get<Stmt>();
        while (direct != nullptr && isa<ParenExpr>(direct)) {
            auto above = context_.getParents(*direct);
            direct = above.empty() ? nullptr : above[0].get<Stmt>();
        }
        const auto *read = dyn_cast_or_null<ImplicitCastExpr>(direct);
        if (read == nullptr || read->getCastKind() != CK_LValueToRValue) {
            // written, incremented or bound to a reference: no longer known
            const auto *binary = dyn_cast_or_null<BinaryOperator>(direct);
            if (binary == nullptr || !binary->isAssignmentOp() || binary->getLHS()->IgnoreParens() != ref) freed.erase(var);
            return;
        }
        const Stmt *user = plain_parent(ref);
        bool access = false;
        if (const auto *unary = dyn_cast_or_null<UnaryOperator>(user)) access = unary->getOpcode() == UO_Deref;
        else if (const auto *index = dyn_cast_or_null<ArraySubscriptExpr>(user)) access = index->getBase()->IgnoreParenImpCasts() == ref;
        else if (const auto *member = dyn_cast_or_null<MemberExpr>(user)) access = member->isArrow();
        else if (const auto *call = dyn_cast_or_null<CallExpr>(user)) {
            access = freed_operand(call) == nullptr && call->getCallee()->IgnoreParenImpCasts() != ref;
        }
        if (access && report) mark_freed_use("use_after_free", ref->getLocation());
    }

    void mark_freed_use(const char *mark, SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark(mark, at);
    }

    void note_batch88_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        FreedSet tracked;
        FreedSet escaped;
        bool frees = false;
        bool opaque = false;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<MSAsmStmt>(stmt) || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) opaque = true;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && callee->getIdentifier() != nullptr && callee->getName().contains("setjmp")) opaque = true;
            }
            if (const Expr *operand = freed_operand(stmt)) {
                const VarDecl *var = pointer_var(operand);
                if (var != nullptr && var->hasLocalStorage() && var->getType()->isPointerType() && !var->getType().isVolatileQualified()) {
                    tracked.insert(var);
                    frees = true;
                }
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->getOpcode() == UO_AddrOf) {
                    if (const VarDecl *var = pointer_var(unary->getSubExpr())) escaped.insert(var);
                }
            }
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                if (ref->refersToEnclosingVariableOrCapture()) {
                    if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) escaped.insert(var);
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (!frees || opaque) return;
        for (const VarDecl *var : escaped) tracked.erase(var);
        if (tracked.empty()) return;
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::vector<std::optional<FreedSet>> exits(cfg->getNumBlockIDs());
        auto entry_state = [&](const CFGBlock *block, FreedSet &state) {
            if (block == &cfg->getEntry()) return true;
            bool seen = false;
            for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                const CFGBlock *from = pred.getReachableBlock();
                if (from == nullptr || !exits[from->getBlockID()].has_value()) continue;
                const FreedSet &other = *exits[from->getBlockID()];
                if (!seen) {
                    state = other;
                    seen = true;
                    continue;
                }
                FreedSet both;
                for (const VarDecl *var : state) {
                    if (other.count(var) > 0) both.insert(var);
                }
                state.swap(both);
            }
            return seen;
        };
        auto run_block = [&](const CFGBlock *block, FreedSet &state, bool report) {
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) freed_step(item->getStmt(), state, tracked, report);
            }
        };
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            FreedSet state;
            if (!entry_state(block, state)) continue;
            run_block(block, state, false);
            std::optional<FreedSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;
        for (const CFGBlock *block : *cfg) {
            FreedSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            run_block(block, state, true);
        }
    }

    // OC-0214 / OC-0215 / OC-0216: errno around the library functions that set
    // it (the standard list: strto*, wcsto*, ftell, fgetpos, fsetpos, fgetwc,
    // fputwc, wcrtomb, wcsrtombs, mbrtowc, mbrlen, mbsrtowcs). Bool dataflow over
    // the CFG of one function; only calls of functions declared in system headers
    // count as library calls.
    enum class ErrnoEvent { none, zero, write, setter, standard, foreign, unknown, read, test };

    static bool errno_accessor(const CallExpr *call) {
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee == nullptr || callee->getIdentifier() == nullptr) return false;
        llvm::StringRef name = callee->getName();
        return name == "__errno_location" || name == "__error" || name == "_errno" || name == "__errno" ||
               name == "___errno" || name == "z_errno";
    }

    static bool errno_object(const Expr *expr) {
        const auto *unary = expr != nullptr ? dyn_cast<UnaryOperator>(expr->IgnoreParenImpCasts()) : nullptr;
        if (unary == nullptr || unary->getOpcode() != UO_Deref) return false;
        return errno_accessor(dyn_cast<CallExpr>(unary->getSubExpr()->IgnoreParenImpCasts()));
    }

    static bool errno_setter(llvm::StringRef name) {
        static const std::set<std::string> names = {
            "ftell", "fgetpos", "fsetpos", "fgetwc", "fputwc", "strtoimax", "strtoumax", "strtol", "strtoul", "strtoll",
            "strtoull", "strtof", "strtod", "strtold", "wcstoimax", "wcstoumax", "wcstol", "wcstoul", "wcstoll", "wcstoull",
            "wcstof", "wcstod", "wcstold", "wcrtomb", "wcsrtombs", "mbrtowc", "mbrlen", "mbsrtowcs"};
        return names.count(name.str()) > 0;
    }

    // errno is the only sign of failure (OC-0215)
    static bool errno_only_signal(llvm::StringRef name) {
        return name.starts_with("strto") || name.starts_with("wcsto");
    }

    // the functions of the C standard library (C11), other than the setters
    static bool standard_function(llvm::StringRef name) {
        static const std::set<std::string> names = [] {
            std::set<std::string> all;
            std::istringstream words("abort abs acos acosf acosh acoshf acoshl acosl asctime asin asinf asinh asinhf asinhl asinl atan atan2 atan2f atan2l atanf atanh atanhf atanhl atanl atexit at_quick_exit atof atoi atol atoll bsearch btowc cabs cacos calloc cbrt cbrtf cbrtl ceil ceilf ceill clearerr clock copysign copysignf copysignl cos cosf cosh coshf coshl cosl ctime difftime div erf erfc erfcf erfcl erff erfl exit _Exit exp exp2 exp2f exp2l expf expl expm1 expm1f expm1l fabs fabsf fabsl fclose fdim fdimf fdiml feclearexcept fegetenv fegetexceptflag fegetround feholdexcept feof feraiseexcept ferror fesetenv fesetexceptflag fesetround fetestexcept feupdateenv fflush fgetc fgets fgetws floor floorf floorl fma fmaf fmal fmax fmaxf fmaxl fmin fminf fminl fmod fmodf fmodl fopen fprintf fputc fputs fputws fread free freopen frexp frexpf frexpl fscanf fseek fwide fwprintf fwrite fwscanf getc getchar getenv gets getwc getwchar gmtime hypot hypotf hypotl ilogb ilogbf ilogbl imaxabs imaxdiv isalnum isalpha isblank iscntrl isdigit isgraph islower isprint ispunct isspace isupper iswalnum iswalpha iswblank iswcntrl iswctype iswdigit iswgraph iswlower iswprint iswpunct iswspace iswupper iswxdigit isxdigit labs ldexp ldexpf ldexpl ldiv lgamma lgammaf lgammal llabs lldiv llrint llrintf llrintl llround llroundf llroundl localeconv localtime log log10 log10f log10l log1p log1pf log1pl log2 log2f log2l logb logbf logbl logf logl longjmp lrint lrintf lrintl lround lroundf lroundl malloc mblen mbsinit mbstowcs mbtowc memchr memcmp memcpy memmove memset mktime modf modff modfl nan nanf nanl nearbyint nearbyintf nearbyintl nextafter nextafterf nextafterl nexttoward nexttowardf nexttowardl perror pow powf powl printf putc putchar puts putwc putwchar qsort quick_exit raise rand realloc remainder remainderf remainderl remove remquo remquof remquol rename rewind rint rintf rintl round roundf roundl scalbln scalblnf scalblnl scalbn scalbnf scalbnl scanf setbuf setjmp setlocale setvbuf signal sin sinf sinh sinhf sinhl sinl snprintf sprintf sqrt sqrtf sqrtl srand sscanf strcat strchr strcmp strcoll strcpy strcspn strerror strftime strlen strncat strncmp strncpy strpbrk strrchr strspn strstr strtok strxfrm swprintf swscanf system tan tanf tanh tanhf tanhl tanl tgamma tgammaf tgammal time timespec_get tmpfile tmpnam tolower toupper towctrans towlower towupper trunc truncf truncl ungetc ungetwc vfprintf vfscanf vfwprintf vfwscanf vprintf vscanf vsnprintf vsprintf vsscanf vswprintf vswscanf vwprintf vwscanf wcrtomb wcscat wcschr wcscmp wcscoll wcscpy wcscspn wcsftime wcslen wcsncat wcsncmp wcsncpy wcspbrk wcsrchr wcsrtombs wcsspn wcsstr wcstok wcstombs wcsxfrm wctob wctomb wctrans wctype wmemchr wmemcmp wmemcpy wmemmove wmemset wprintf wscanf aligned_alloc mtx_lock mtx_unlock mtx_init mtx_destroy mtx_trylock mtx_timedlock thrd_create thrd_join thrd_detach thrd_exit thrd_sleep thrd_yield thrd_current thrd_equal cnd_wait cnd_signal cnd_broadcast cnd_init cnd_destroy cnd_timedwait tss_create tss_get tss_set tss_delete call_once");
            for (std::string word; words >> word;) all.insert(word);
            return all;
        }();
        return names.count(name.str()) > 0;
    }

    ErrnoEvent errno_event(const Stmt *stmt) const {
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (errno_accessor(call)) return ErrnoEvent::none;
            const FunctionDecl *callee = call->getDirectCallee();
            // the program's own functions and calls through pointers may call
            // a library function that sets errno
            if (callee == nullptr) return ErrnoEvent::unknown;
            if (callee->getIdentifier() != nullptr && callee->getName().starts_with("__builtin")) return ErrnoEvent::none;
            SourceLocation declared = callee->getLocation();
            if (!sm_.isInSystemHeader(sm_.getExpansionLoc(declared))) return ErrnoEvent::unknown;
            if (callee->getIdentifier() == nullptr) return ErrnoEvent::foreign;
            const DeclContext *scope = callee->getDeclContext()->getRedeclContext();
            bool plain = scope->isTranslationUnit() || scope->isStdNamespace() || scope->isExternCContext();
            if (plain && errno_setter(callee->getName())) return ErrnoEvent::setter;
            return plain && standard_function(callee->getName()) ? ErrnoEvent::standard : ErrnoEvent::foreign;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (!binary->isAssignmentOp() || !errno_object(binary->getLHS())) return ErrnoEvent::none;
            Expr::EvalResult value;
            bool zero = binary->getOpcode() == BO_Assign && binary->getRHS()->EvaluateAsInt(value, context_) && value.Val.getInt() == 0;
            return zero ? ErrnoEvent::zero : ErrnoEvent::write;
        }
        const auto *cast = dyn_cast<ImplicitCastExpr>(stmt);
        if (cast == nullptr || cast->getCastKind() != CK_LValueToRValue || !errno_object(cast->getSubExpr())) return ErrnoEvent::none;
        const Stmt *user = plain_parent(cast);
        if (const auto *binary = dyn_cast_or_null<BinaryOperator>(user)) {
            if (binary->isComparisonOp() || binary->isLogicalOp()) return ErrnoEvent::test;
        }
        if (const auto *unary = dyn_cast_or_null<UnaryOperator>(user)) {
            if (unary->getOpcode() == UO_LNot) return ErrnoEvent::test;
        }
        const Expr *operand = cast;
        const Expr *cond = nullptr;
        if (const auto *branch = dyn_cast_or_null<IfStmt>(user)) cond = branch->getCond();
        else if (const auto *loop = dyn_cast_or_null<WhileStmt>(user)) cond = loop->getCond();
        else if (const auto *loop = dyn_cast_or_null<DoStmt>(user)) cond = loop->getCond();
        else if (const auto *loop = dyn_cast_or_null<ForStmt>(user)) cond = loop->getCond();
        else if (const auto *choice = dyn_cast_or_null<SwitchStmt>(user)) cond = choice->getCond();
        else if (const auto *pick = dyn_cast_or_null<ConditionalOperator>(user)) cond = pick->getCond();
        if (cond != nullptr && cond->IgnoreParenImpCasts() == operand->IgnoreParenImpCasts()) return ErrnoEvent::test;
        return ErrnoEvent::read;
    }

    // forward or backward bool dataflow; `all` selects the meet (and / or);
    // `step` changes the fact for one event; returns the fact before each
    // element (forward) or after it (backward), keyed by the statement
    using ErrnoStep = std::function<void(ErrnoEvent, bool &)>;

    std::map<const Stmt *, bool> errno_flow(const CFG &cfg, const std::map<const Stmt *, ErrnoEvent> &events, bool forward, bool all,
                                            const ErrnoStep &step, bool start_fact = false) const {
        std::vector<std::optional<bool>> ends(cfg.getNumBlockIDs());
        auto event_of = [&](const Stmt *stmt) {
            auto found = events.find(stmt);
            return found == events.end() ? ErrnoEvent::none : found->second;
        };
        auto start_of = [&](const CFGBlock *block, bool &fact) {
            if (block == (forward ? &cfg.getEntry() : &cfg.getExit())) {
                fact = start_fact;
                return true;
            }
            bool seen = false;
            auto merge = [&](const CFGBlock *other) {
                if (other == nullptr || !ends[other->getBlockID()].has_value()) return;
                bool value = *ends[other->getBlockID()];
                fact = seen ? (all ? (fact && value) : (fact || value)) : value;
                seen = true;
            };
            if (forward) {
                for (const CFGBlock::AdjacentBlock &pred : block->preds()) merge(pred.getReachableBlock());
            } else {
                for (const CFGBlock::AdjacentBlock &succ : block->succs()) merge(succ.getReachableBlock());
            }
            return seen;
        };
        auto statements = [&](const CFGBlock *block) {
            std::vector<const Stmt *> list;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) list.push_back(item->getStmt());
            }
            if (!forward) std::reverse(list.begin(), list.end());
            return list;
        };
        std::deque<const CFGBlock *> queue{forward ? &cfg.getEntry() : &cfg.getExit()};
        size_t budget = 64 * cfg.getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            bool fact = false;
            if (!start_of(block, fact)) continue;
            for (const Stmt *stmt : statements(block)) step(event_of(stmt), fact);
            std::optional<bool> &slot = ends[block->getBlockID()];
            if (slot.has_value() && *slot == fact) continue;
            slot = fact;
            if (forward) {
                for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                    if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
                }
            } else {
                for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                    if (const CFGBlock *next = pred.getReachableBlock()) queue.push_back(next);
                }
            }
        }
        std::map<const Stmt *, bool> facts;
        if (!queue.empty()) return facts;
        for (const CFGBlock *block : cfg) {
            bool fact = false;
            if (!ends[block->getBlockID()].has_value() || !start_of(block, fact)) continue;
            for (const Stmt *stmt : statements(block)) {
                facts[stmt] = fact;
                step(event_of(stmt), fact);
            }
        }
        return facts;
    }

    void note_batch89_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        // only functions that touch errno, call a setter or call an errno helper get a CFG
        bool relevant = false;
        bool helper_calls = false;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty() && !relevant) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (errno_accessor(call) || (callee != nullptr && callee->getIdentifier() != nullptr && errno_setter(callee->getName())))
                    relevant = true;
                if (errno_helper(callee)) relevant = helper_calls = true;
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (!relevant) return;
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::map<const Stmt *, ErrnoEvent> events;
        bool reads = false;
        bool setters = false;
        for (const CFGBlock *block : *cfg) {
            for (const CFGElement &element : *block) {
                std::optional<CFGStmt> item = element.getAs<CFGStmt>();
                if (!item) continue;
                ErrnoEvent event = errno_event(item->getStmt());
                if (event == ErrnoEvent::none) continue;
                events[item->getStmt()] = event;
                if (event == ErrnoEvent::read || event == ErrnoEvent::test) reads = true;
                if (event == ErrnoEvent::setter) setters = true;
            }
        }
        if (!reads && !setters && !helper_calls) return;
        auto library = [](ErrnoEvent event) {
            return event == ErrnoEvent::setter || event == ErrnoEvent::standard || event == ErrnoEvent::foreign;
        };
        auto looked_at = [](ErrnoEvent event) { return event == ErrnoEvent::read || event == ErrnoEvent::test; };
        // errno known to be zero: set by `errno = 0`, lost at any library call
        auto zeroed = errno_flow(*cfg, events, true, true, [&](ErrnoEvent event, bool &fact) {
            if (event == ErrnoEvent::zero) fact = true;
            else if (event == ErrnoEvent::write || library(event)) fact = false;
        });
        // errno set by the last library call: a setter or a non-standard one
        ErrnoStep fresh_step = [&](ErrnoEvent event, bool &fact) {
            if (event == ErrnoEvent::setter || event == ErrnoEvent::foreign || event == ErrnoEvent::unknown) fact = true;
            else if (event == ErrnoEvent::standard) fact = false;
        };
        auto fresh = errno_flow(*cfg, events, true, true, fresh_step);
        // the same, with errno fresh when the function is entered (see finish_errno_helpers)
        auto fresh_from_entry = errno_flow(*cfg, events, true, true, fresh_step, true);
        for (const auto &[stmt, fact] : fresh) {
            const auto *call = dyn_cast<CallExpr>(stmt);
            if (call != nullptr && call->getDirectCallee() != nullptr) errno_fresh_calls_[call] = fact;
        }
        bool helper = !fn->isExternallyVisible() && !isa<CXXMethodDecl>(fn);
        // errno read on some path before another setter or write
        auto read_ahead = errno_flow(*cfg, events, false, false, [&](ErrnoEvent event, bool &fact) {
            if (looked_at(event)) fact = true;
            else if (event == ErrnoEvent::setter || event == ErrnoEvent::foreign || event == ErrnoEvent::unknown || event == ErrnoEvent::zero ||
                     event == ErrnoEvent::write)
                fact = false;
        });
        // errno read on every path before the next library call or the end
        auto tested_ahead = errno_flow(*cfg, events, false, true, [&](ErrnoEvent event, bool &fact) {
            if (looked_at(event)) fact = true;
            else if (library(event)) fact = false;
        });
        for (const auto &[stmt, event] : events) {
            if (event == ErrnoEvent::setter) {
                const auto *call = cast<CallExpr>(stmt);
                auto before = zeroed.find(stmt);
                auto after = read_ahead.find(stmt);
                auto checked = tested_ahead.find(stmt);
                if (before == zeroed.end() || after == read_ahead.end() || checked == tested_ahead.end()) continue;
                if (!before->second && after->second) mark_errno("errno_not_reset", call->getBeginLoc());
                if (before->second && !checked->second && errno_only_signal(call->getDirectCallee()->getName()))
                    mark_errno("errno_not_checked", call->getBeginLoc());
            } else if (event == ErrnoEvent::test) {
                auto known = fresh.find(stmt);
                if (known == fresh.end() || known->second) continue;
                auto from_entry = fresh_from_entry.find(stmt);
                if (helper && from_entry != fresh_from_entry.end() && from_entry->second)
                    errno_entry_tests_.push_back({fn->getCanonicalDecl(), stmt->getBeginLoc()});
                else
                    mark_errno("errno_stale_test", stmt->getBeginLoc());
            }
        }
    }

    // An internal function (static, unnamed namespace; no member) whose body reads
    // errno: its tests may inspect the errno of its callers (finish_errno_helpers).
    bool errno_helper(const FunctionDecl *callee) {
        if (callee == nullptr || callee->isExternallyVisible() || isa<CXXMethodDecl>(callee)) return false;
        const FunctionDecl *body_decl = nullptr;
        if (!callee->hasBody(body_decl) || body_decl == nullptr || !user_location(sm_, body_decl->getLocation())) return false;
        auto cached = errno_helpers_.find(body_decl);
        if (cached != errno_helpers_.end()) return cached->second;
        bool reads = false;
        std::vector<const Stmt *> work{body_decl->getBody()};
        while (!work.empty() && !reads) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) reads = errno_accessor(call);
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        errno_helpers_[body_decl] = reads;
        return reads;
    }

    // OC-0216 across calls.  A test of errno that is stale only on the path from the
    // entry of an internal function (static, unnamed namespace) inspects the errno
    // of its caller: `static int blocked(int r) { return errno == EAGAIN; }` after
    // `recv`.  It is fresh when every use of the function in this unit is a direct
    // call made where errno is fresh; an address taken, a call where it is not
    // fresh, or no call at all reports the test.
    void finish_errno_helpers() {
        if (errno_entry_tests_.empty()) return;
        std::map<const FunctionDecl *, bool> fresh_uses;
        for (const ErrnoEntryTest &test : errno_entry_tests_) fresh_uses.emplace(test.function, false);
        struct Uses : RecursiveASTVisitor<Uses> {
            std::map<const FunctionDecl *, std::vector<const DeclRefExpr *>> refs;
            bool VisitDeclRefExpr(DeclRefExpr *ref) {
                if (const auto *fn = dyn_cast<FunctionDecl>(ref->getDecl())) refs[fn->getCanonicalDecl()].push_back(ref);
                return true;
            }
        } uses;
        uses.TraverseDecl(context_.getTranslationUnitDecl());
        for (auto &[fn, fresh] : fresh_uses) {
            auto found = uses.refs.find(fn);
            if (found == uses.refs.end()) continue;
            fresh = true;
            for (const DeclRefExpr *ref : found->second) {
                const CallExpr *call = nullptr;
                for (const DynTypedNode &parent : context_.getParents(*ref)) {
                    const auto *decay = parent.get<ImplicitCastExpr>();
                    if (decay == nullptr) continue;
                    for (const DynTypedNode &above : context_.getParents(*decay)) {
                        const auto *candidate = above.get<CallExpr>();
                        if (candidate != nullptr && candidate->getCallee() == decay) call = candidate;
                    }
                }
                auto known = call != nullptr ? errno_fresh_calls_.find(call) : errno_fresh_calls_.end();
                if (known == errno_fresh_calls_.end() || !known->second) fresh = false;
            }
        }
        for (const ErrnoEntryTest &test : errno_entry_tests_) {
            if (!fresh_uses[test.function]) mark_errno("errno_stale_test", test.at);
        }
    }

    // A std::string `+`: the concatenation that builds a name.
    static bool string_plus(const Stmt *stmt) {
        const auto *call = dyn_cast_or_null<CXXOperatorCallExpr>(stmt);
        if (call == nullptr || call->getOperator() != OO_Plus) return false;
        const CXXRecordDecl *record = call->getType()->getAsCXXRecordDecl();
        return record != nullptr && record->getIdentifier() != nullptr && record->getName() == "basic_string";
    }

    // The wrappers between a string literal and the `+` that takes it.
    static const Expr *plain_operand(const Expr *expr) {
        while (expr != nullptr) {
            expr = expr->IgnoreImplicit()->IgnoreParens();
            if (const auto *construct = dyn_cast<CXXConstructExpr>(expr)) {
                if (construct->getNumArgs() == 0) return expr;
                expr = construct->getArg(0);
            } else if (const auto *functional = dyn_cast<CXXFunctionalCastExpr>(expr)) {
                expr = functional->getSubExpr();
            } else if (const auto *temporary = dyn_cast<MaterializeTemporaryExpr>(expr)) {
                expr = temporary->getSubExpr();
            } else if (const auto *bind = dyn_cast<CXXBindTemporaryExpr>(expr)) {
                expr = bind->getSubExpr();
            } else {
                return expr;
            }
        }
        return expr;
    }

    // The parts of a concatenation in order: the text of each literal, `*` for
    // any other operand.  False when a literal holds more than identifier
    // characters (then it builds no name).
    static bool concat_parts(const Expr *expr, std::string &pattern) {
        const Expr *operand = plain_operand(expr);
        if (string_plus(operand)) {
            const auto *call = cast<CXXOperatorCallExpr>(operand);
            return concat_parts(call->getArg(0), pattern) && concat_parts(call->getArg(1), pattern);
        }
        if (const auto *text = dyn_cast_or_null<StringLiteral>(operand)) {
            if (!text->isOrdinary()) return false;
            for (char letter : text->getString()) {
                if (!isAsciiIdentifierContinue(letter)) return false;
            }
            pattern += text->getString().str();
            return true;
        }
        if (pattern.empty() || pattern.back() != '*') pattern += '*';
        return true;
    }

    // OC-0237 and the other phase 2 rules: a literal in a std::string
    // concatenation that builds a name (`"aiml_regex_" + name`,
    // `"aiml_" + kind + "_handle_incref"`) gives the name as a glob
    // ("aiml_regex_*", "aiml_*_handle_incref"; a name of literals only is the
    // name itself): a function looked up by a name built so is called from
    // outside what the source shows.  "" otherwise.
    std::string built_name_pattern(const StringLiteral *text) {
        if (!text->isOrdinary()) return "";
        const Stmt *at = text;
        const Stmt *top = nullptr;
        for (int depth = 0; depth < 64; ++depth) {
            auto parents = context_.getParents(*at);
            if (parents.empty()) break;
            const Stmt *above = parents[0].get<Stmt>();
            if (above == nullptr) break;
            if (string_plus(above)) top = above;
            else if (!isa<ImplicitCastExpr, CXXConstructExpr, CXXFunctionalCastExpr, MaterializeTemporaryExpr, CXXBindTemporaryExpr,
                          ParenExpr, ExprWithCleanups>(above))
                break;
            at = above;
        }
        if (top == nullptr) return "";
        std::string pattern;
        if (!concat_parts(cast<Expr>(top), pattern)) return "";
        size_t letters = 0;
        for (char letter : pattern) {
            if (letter != '*') ++letters;
        }
        // enough of the name spelled out to mean one ("rt_" + kind is too little)
        if (letters < 4) return "";
        return pattern;
    }

    void mark_errno(const char *mark, SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark(mark, at);
    }

    // OC-0473: a string copied into a buffer one byte short: `p = malloc(strlen(s))`
    // (p written once, s unchanged) followed by strcpy(p, s), and strcpy of a
    // string literal into a local char array whose size it fills without room
    // for the terminator.
    static const FunctionDecl *library_callee(const CallExpr *call, std::initializer_list<llvm::StringRef> names) {
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee == nullptr || callee->getIdentifier() == nullptr) return nullptr;
        const DeclContext *scope = callee->getDeclContext()->getRedeclContext();
        if (!scope->isTranslationUnit() && !scope->isStdNamespace() && !scope->isExternCContext()) return nullptr;
        for (llvm::StringRef name : names) {
            if (callee->getName() == name) return callee;
        }
        return nullptr;
    }

    // `malloc(strlen(s))` -> s
    static const VarDecl *short_string_allocation(const Expr *expr) {
        const auto *call = expr != nullptr ? dyn_cast<CallExpr>(expr->IgnoreParenCasts()) : nullptr;
        if (library_callee(call, {"malloc"}) == nullptr || call->getNumArgs() != 1) return nullptr;
        const auto *length = dyn_cast<CallExpr>(call->getArg(0)->IgnoreParenImpCasts());
        if (library_callee(length, {"strlen"}) == nullptr || length->getNumArgs() != 1) return nullptr;
        return pointer_var(length->getArg(0));
    }

    void note_batch92_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::map<const VarDecl *, const VarDecl *> sized_by;
        std::map<const VarDecl *, int> writes;
        std::vector<const CallExpr *> copies;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var == nullptr || var->getInit() == nullptr) continue;
                    ++writes[var];
                    if (const VarDecl *source = short_string_allocation(var->getInit())) sized_by[var] = source;
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) {
                    if (const VarDecl *var = pointer_var(binary->getLHS())) {
                        ++writes[var];
                        if (const VarDecl *source = short_string_allocation(binary->getRHS())) sized_by[var] = source;
                    }
                }
            } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp() || unary->getOpcode() == UO_AddrOf) {
                    if (const VarDecl *var = pointer_var(unary->getSubExpr())) writes[var] += 2;
                }
            } else if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                if (library_callee(call, {"strcpy", "stpcpy"}) != nullptr && call->getNumArgs() == 2) copies.push_back(call);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const CallExpr *call : copies) {
            const Expr *target = call->getArg(0)->IgnoreParenImpCasts();
            const VarDecl *dest = pointer_var(target);
            // OC-0203: a literal longer than any named array it is copied into
            if (dest != nullptr) {
                const auto *text = dyn_cast<StringLiteral>(call->getArg(1)->IgnoreParenImpCasts());
                const auto *array = context_.getAsConstantArrayType(dest->getType());
                if (text != nullptr && array != nullptr && text->getCharByteWidth() == 1 && array->getSize().getZExtValue() <= text->getLength()) {
                    SourceLocation at = sm_.getExpansionLoc(call->getArg(1)->IgnoreParenImpCasts()->getBeginLoc());
                    if (at.isValid() && user_location(sm_, at)) add_ast_mark("overlong_string_copy", at);
                }
            }
            if (dest == nullptr || !dest->hasLocalStorage()) continue;
            const auto *literal = dyn_cast<StringLiteral>(call->getArg(1)->IgnoreParenImpCasts());
            if (literal != nullptr && !call->getArg(1)->getBeginLoc().isMacroID()) {
                const auto *array = context_.getAsConstantArrayType(dest->getType());
                if (array != nullptr && literal->getCharByteWidth() == 1 && array->getSize().getZExtValue() <= literal->getLength()) {
                    mark_short_buffer(target->getBeginLoc());
                }
                continue;
            }
            auto sized = sized_by.find(dest);
            const VarDecl *source = pointer_var(call->getArg(1));
            if (sized == sized_by.end() || source == nullptr || sized->second != source || writes[dest] != 1) continue;
            if (writes.count(source) > 0 && !isa<ParmVarDecl>(source)) {
                if (writes[source] > 1) continue;
            } else if (writes.count(source) > 0) continue;
            if (!source->hasLocalStorage()) continue;
            mark_short_buffer(target->getBeginLoc());
        }
    }

    void mark_short_buffer(SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("short_string_buffer", at);
    }

    // OC-0223: mtx_unlock, cnd_wait and cnd_timedwait with a mutex that is not
    // locked on every path from the function's start (a must-analysis over
    // the CFG). mtx_lock, mtx_trylock and mtx_timedlock lock; a call of the
    // program's own function or through a pointer may lock anything. The mark
    // names the function, so functions configured as called with the lock held
    // give no finding.
    using LockSet = std::set<std::string>;
    static constexpr const char *any_lock = "*";

    std::string mutex_key(const Expr *arg) const {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_AddrOf) return object_key(unary->getSubExpr());
        }
        std::string inner = object_key(plain);
        return inner.empty() ? "" : "*(" + inner + ")";
    }

    void lock_step(const Stmt *stmt, LockSet &held, const FunctionDecl *fn, bool report) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || !sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation()))) {
            if (callee == nullptr || !callee->isInlineBuiltinDeclaration()) held = {any_lock};
            return;
        }
        if (library_callee(call, {"mtx_lock", "mtx_trylock", "mtx_timedlock"}) != nullptr && call->getNumArgs() >= 1) {
            std::string key = mutex_key(call->getArg(0));
            if (!key.empty()) held.insert(key);
            return;
        }
        bool unlock = library_callee(call, {"mtx_unlock"}) != nullptr && call->getNumArgs() == 1;
        bool wait = library_callee(call, {"cnd_wait", "cnd_timedwait"}) != nullptr && call->getNumArgs() >= 2;
        if (!unlock && !wait) return;
        const Expr *arg = call->getArg(unlock ? 0 : 1);
        std::string key = mutex_key(arg);
        if (key.empty()) return;
        if (report && held.count(key) == 0 && held.count(any_lock) == 0 && fn->getIdentifier() != nullptr) {
            SourceLocation at = sm_.getExpansionLoc(arg->IgnoreParenImpCasts()->getBeginLoc());
            if (at.isValid() && user_location(sm_, at)) add_named_mark("unheld_mutex", at, fn->getName());
        }
        if (unlock) held.erase(key);
    }

    void note_batch98_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        bool relevant = false;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty() && !relevant) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (library_callee(dyn_cast<CallExpr>(stmt), {"mtx_unlock", "cnd_wait", "cnd_timedwait"}) != nullptr) relevant = true;
            if (isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return;
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (!relevant) return;
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::vector<std::optional<LockSet>> exits(cfg->getNumBlockIDs());
        auto entry_state = [&](const CFGBlock *block, LockSet &state) {
            if (block == &cfg->getEntry()) return true;
            bool seen = false;
            for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                const CFGBlock *from = pred.getReachableBlock();
                if (from == nullptr || !exits[from->getBlockID()].has_value()) continue;
                const LockSet &other = *exits[from->getBlockID()];
                if (!seen) {
                    state = other;
                    seen = true;
                    continue;
                }
                if (other.count(any_lock) > 0) continue;
                if (state.count(any_lock) > 0) {
                    state = other;
                    continue;
                }
                LockSet both;
                for (const std::string &key : state) {
                    if (other.count(key) > 0) both.insert(key);
                }
                state.swap(both);
            }
            return seen;
        };
        auto run_block = [&](const CFGBlock *block, LockSet &state, bool report) {
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) lock_step(item->getStmt(), state, fn, report);
            }
        };
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            LockSet state;
            if (!entry_state(block, state)) continue;
            run_block(block, state, false);
            std::optional<LockSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;
        for (const CFGBlock *block : *cfg) {
            LockSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            run_block(block, state, true);
        }
    }

    // OC-0465: a call known to block (read, write, recv, send, accept, connect,
    // poll, select, sleep, join, waitpid, system, fgets, fread ...) while a
    // mutex is held on every path from the function's start (a must-analysis;
    // pthread_mutex_lock and mtx_lock lock, the unlocks release, a call of a
    // project function or through a pointer may release anything). Functions
    // that mention O_NONBLOCK and calls with MSG_DONTWAIT are left out
    // (mark blocking_under_lock at the call).
    static bool blocking_call(const CallExpr *call) {
        return library_callee(call, {"read", "write", "pread", "pwrite", "readv", "writev", "recv", "recvfrom", "recvmsg", "send", "sendto",
                                     "sendmsg", "accept", "accept4", "connect", "select", "pselect", "poll", "ppoll", "epoll_wait", "sleep",
                                     "usleep", "nanosleep", "clock_nanosleep", "thrd_sleep", "pthread_join", "thrd_join", "wait", "waitpid",
                                     "system", "fgets", "fread", "getline", "getdelim", "getchar", "fgetc", "getc", "scanf", "fscanf", "flock",
                                     "fsync", "fdatasync", "sync"}) != nullptr;
    }
    void block_step(const Stmt *stmt, LockSet &held, bool report) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || !sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation()))) {
            if (callee == nullptr || !callee->isInlineBuiltinDeclaration()) held.clear();
            return;
        }
        if (library_callee(call, {"pthread_mutex_lock", "mtx_lock"}) != nullptr && call->getNumArgs() == 1) {
            std::string key = mutex_key(call->getArg(0));
            if (!key.empty()) held.insert(key);
            return;
        }
        if (library_callee(call, {"pthread_mutex_unlock", "mtx_unlock"}) != nullptr && call->getNumArgs() == 1) {
            std::string key = mutex_key(call->getArg(0));
            if (key.empty()) held.clear();
            else held.erase(key);
            return;
        }
        if (!report || held.empty() || !blocking_call(call)) return;
        for (const Expr *arg : call->arguments()) {
            if (expansion_text(arg).find("MSG_DONTWAIT") != std::string::npos) return;
        }
        SourceLocation at = sm_.getExpansionLoc(call->getBeginLoc());
        if (at.isValid() && user_location(sm_, at)) add_ast_mark("blocking_under_lock", at);
    }
    void note_batch111_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        bool locks = false;
        bool blocks = false;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt) || isa<CXXTryStmt>(stmt)) return;
            const auto *call = dyn_cast<CallExpr>(stmt);
            if (library_callee(call, {"pthread_mutex_lock", "mtx_lock"}) != nullptr) locks = true;
            if (call != nullptr && blocking_call(call)) blocks = true;
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (!locks || !blocks) return;
        {
            bool invalid = false;
            CharSourceRange range = CharSourceRange::getTokenRange(fn->getSourceRange());
            llvm::StringRef body = Lexer::getSourceText(range, sm_, context_.getLangOpts(), &invalid);
            if (invalid || body.contains("O_NONBLOCK")) return;
        }
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::vector<std::optional<LockSet>> exits(cfg->getNumBlockIDs());
        auto entry_state = [&](const CFGBlock *block, LockSet &state) {
            if (block == &cfg->getEntry()) return true;
            bool seen = false;
            for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                const CFGBlock *from = pred.getReachableBlock();
                if (from == nullptr || !exits[from->getBlockID()].has_value()) continue;
                const LockSet &other = *exits[from->getBlockID()];
                if (!seen) {
                    state = other;
                    seen = true;
                    continue;
                }
                LockSet both;
                for (const std::string &key : state) {
                    if (other.count(key) > 0) both.insert(key);
                }
                state.swap(both);
            }
            return seen;
        };
        auto run_block = [&](const CFGBlock *block, LockSet &state, bool report) {
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) block_step(item->getStmt(), state, report);
            }
        };
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            LockSet state;
            if (!entry_state(block, state)) continue;
            run_block(block, state, false);
            std::optional<LockSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;
        for (const CFGBlock *block : *cfg) {
            LockSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            run_block(block, state, true);
        }
    }

    // OC-0430: the format argument of a printf or scanf family call is an
    // object that holds outside input in the same function: main's argv
    // (argv[k]), the result of getenv, or a buffer filled by fgets, gets, fread,
    // read, recv or recvfrom. The object must not be written otherwise.
    void note_batch100_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::set<const VarDecl *> outside;
        std::map<const VarDecl *, int> writes;
        const VarDecl *argv = nullptr;
        if (fn->isMain() && fn->getNumParams() >= 2) argv = fn->getParamDecl(1);
        std::vector<std::pair<const CallExpr *, unsigned>> formats;
        auto from_environment = [&](const Expr *expr) {
            return library_callee(dyn_cast_or_null<CallExpr>(expr != nullptr ? expr->IgnoreParenCasts() : nullptr), {"getenv", "secure_getenv"}) != nullptr;
        };
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var == nullptr || var->getInit() == nullptr) continue;
                    ++writes[var];
                    if (from_environment(var->getInit())) outside.insert(var);
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) {
                    if (const VarDecl *var = pointer_var(binary->getLHS())) {
                        ++writes[var];
                        if (from_environment(binary->getRHS())) outside.insert(var);
                    }
                }
            } else if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                int buffer = -1;
                if (library_callee(call, {"fgets", "gets", "fread"}) != nullptr) buffer = 0;
                else if (library_callee(call, {"read", "recv", "recvfrom"}) != nullptr) buffer = 1;
                if (buffer >= 0 && call->getNumArgs() > static_cast<unsigned>(buffer)) {
                    if (const VarDecl *var = pointer_var(call->getArg(buffer))) outside.insert(var);
                }
                int format = -1;
                if (library_callee(call, {"printf", "scanf", "vprintf", "vscanf"}) != nullptr) format = 0;
                else if (library_callee(call, {"fprintf", "sprintf", "fscanf", "sscanf", "vfprintf", "vsprintf", "vfscanf", "vsscanf",
                                               "dprintf", "syslog"}) != nullptr)
                    format = 1;
                else if (library_callee(call, {"snprintf", "vsnprintf"}) != nullptr) format = 2;
                if (format >= 0 && call->getNumArgs() > static_cast<unsigned>(format)) formats.push_back({call, static_cast<unsigned>(format)});
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const auto &[call, index] : formats) {
            const Expr *arg = call->getArg(index)->IgnoreParenImpCasts();
            bool external = false;
            if (const auto *element = dyn_cast<ArraySubscriptExpr>(arg)) {
                const VarDecl *base = pointer_var(element->getBase());
                external = argv != nullptr && base == argv && writes.count(argv) == 0;
            } else if (const VarDecl *var = pointer_var(arg)) {
                bool environment = writes.count(var) > 0 && writes[var] == 1;
                bool buffer = var->getType()->isArrayType() && writes.count(var) == 0;
                external = outside.count(var) > 0 && (environment || buffer);
            }
            if (!external) continue;
            SourceLocation at = sm_.getExpansionLoc(arg->getBeginLoc());
            if (at.isValid() && user_location(sm_, at)) add_ast_mark("external_format", at);
        }
    }

    // OC-0422: a local pointer dereferenced (`*`, `->`, `[]`, or passed to a
    // library function that reads through it) where it may be null: set to
    // null, or to the result of a library function that returns null on
    // failure, on some path without a test in between. Branches on `p`, `!p`,
    // `p == NULL` and `p != NULL` refine the state per edge. Pointers copied to
    // another object, whose address is taken or that a lambda captures are
    // left out.
    using NullSet = std::set<const VarDecl *>;

    bool null_constant(const Expr *expr) const {
        return expr->IgnoreParenCasts()->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull);
    }

    // a second entry for a pointer whose null state comes only from a test
    // or a null constant
    // (`if (p == NULL)`); such facts end at the next merge of paths, because
    // later tests are often correlated with the first one
    static const VarDecl *tested_tag(const VarDecl *var) {
        return reinterpret_cast<const VarDecl *>(reinterpret_cast<uintptr_t>(var) | 1U);
    }

    static bool null_source(const Expr *expr, ASTContext &context) {
        const Expr *plain = expr->IgnoreParenCasts();
        if (plain->isNullPointerConstant(context, Expr::NPC_ValueDependentIsNotNull)) return true;
        return library_callee(dyn_cast<CallExpr>(plain), {"malloc", "calloc", "realloc", "aligned_alloc", "fopen", "freopen", "tmpfile",
                                                          "getenv", "strchr", "strrchr", "strstr", "strpbrk", "memchr", "strdup",
                                                          "localtime", "gmtime", "bsearch"}) != nullptr;
    }

    // the pointer arguments a library function reads or writes through
    static std::vector<unsigned> dereferenced_args(const CallExpr *call) {
        if (library_callee(call, {"memcpy", "memmove", "memcmp", "strcpy", "strcat", "strcmp", "strncpy", "strncat", "strncmp"}) != nullptr)
            return {0, 1};
        if (library_callee(call, {"memset", "strlen", "fclose", "fflush", "fgetc", "getc", "rewind", "ftell", "feof", "ferror"}) != nullptr)
            return {0};
        if (library_callee(call, {"fputs", "fputc", "putc"}) != nullptr) return {1};
        if (library_callee(call, {"fprintf", "fscanf"}) != nullptr) return {0};
        if (library_callee(call, {"fgets", "fwrite", "fread"}) != nullptr) return call->getNumArgs() == 4 ? std::vector<unsigned>{0, 3} : std::vector<unsigned>{0, 2};
        return {};
    }

    void null_step(const Stmt *stmt, NullSet &maybe, const NullSet &tracked, bool report) {
        auto mark = [&](const Expr *at) {
            SourceLocation place = sm_.getExpansionLoc(at->getBeginLoc());
            if (report && place.isValid() && user_location(sm_, place)) add_ast_mark("null_dereference", place);
        };
        if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || tracked.count(var) == 0) continue;
                maybe.erase(tested_tag(var));
                if (var->getInit() != nullptr && null_source(var->getInit(), context_)) {
                    maybe.insert(var);
                    if (null_constant(var->getInit())) maybe.insert(tested_tag(var));
                } else {
                    maybe.erase(var);
                }
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (!binary->isAssignmentOp()) return;
            const VarDecl *var = pointer_var(binary->getLHS());
            if (var == nullptr || tracked.count(var) == 0) return;
            maybe.erase(tested_tag(var));
            if (binary->getOpcode() == BO_Assign && null_source(binary->getRHS(), context_)) {
                maybe.insert(var);
                if (null_constant(binary->getRHS())) maybe.insert(tested_tag(var));
            } else {
                maybe.erase(var);
            }
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            for (unsigned idx : dereferenced_args(call)) {
                if (idx >= call->getNumArgs()) continue;
                const VarDecl *var = pointer_var(call->getArg(idx));
                if (var == nullptr || maybe.count(var) == 0) continue;
                mark(call->getArg(idx)->IgnoreParenImpCasts());
                maybe.erase(var);
                maybe.erase(tested_tag(var));
            }
            // an own function (or an indirect call) that receives the pointer
            // may test it and stop on null (`check_oom(p)`), so the fact ends
            const FunctionDecl *callee = call->getDirectCallee();
            bool own = callee == nullptr || !sm_.isInSystemHeader(sm_.getSpellingLoc(callee->getLocation()));
            if (own) {
                for (const Expr *arg : call->arguments()) {
                    const VarDecl *var = pointer_var(arg);
                    if (var == nullptr) continue;
                    maybe.erase(var);
                    maybe.erase(tested_tag(var));
                }
            }
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || maybe.count(var) == 0) return;
        const Stmt *user = plain_parent(ref);
        bool access = false;
        if (const auto *unary = dyn_cast_or_null<UnaryOperator>(user)) access = unary->getOpcode() == UO_Deref;
        else if (const auto *index = dyn_cast_or_null<ArraySubscriptExpr>(user)) access = index->getBase()->IgnoreParenImpCasts() == ref;
        else if (const auto *member = dyn_cast_or_null<MemberExpr>(user)) access = member->isArrow();
        if (!access) return;
        const Stmt *outer = user;
        for (int depth = 0; depth < 64 && outer != nullptr; ++depth) {
            if (isa<UnaryExprOrTypeTraitExpr>(outer)) return;
            auto parents = context_.getParents(*outer);
            outer = parents.empty() ? nullptr : parents[0].get<Stmt>();
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(user)) mark(unary);
        else mark(ref);
        maybe.erase(var);
        maybe.erase(tested_tag(var));
    }

    // the state along edge `index` of `block`'s terminator
    void null_edge(const CFGBlock *block, unsigned index, NullSet &maybe, const NullSet &tracked) const {
        if (block->succ_size() != 2) return;
        // the condition evaluated last in the block (`c` of `a && c`)
        const Expr *cond = block->getLastCondition();
        if (cond == nullptr) return;
        bool when_true_null = false;
        const Expr *plain = cond->IgnoreParenImpCasts();
        bool flip = false;
        while (const auto *negate = dyn_cast<UnaryOperator>(plain)) {
            if (negate->getOpcode() != UO_LNot) break;
            flip = !flip;
            plain = negate->getSubExpr()->IgnoreParenImpCasts();
        }
        const VarDecl *var = nullptr;
        if (const auto *store = dyn_cast<BinaryOperator>(plain)) {
            if (store->getOpcode() == BO_Assign) plain = store->getLHS()->IgnoreParenImpCasts();
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            var = dyn_cast<VarDecl>(ref->getDecl());
            when_true_null = false;
        } else if (const auto *compare = dyn_cast<BinaryOperator>(plain)) {
            if (!compare->isEqualityOp()) return;
            const Expr *side = nullptr;
            if (compare->getRHS()->IgnoreParenCasts()->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull)) side = compare->getLHS();
            else if (compare->getLHS()->IgnoreParenCasts()->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull)) side = compare->getRHS();
            if (side == nullptr) return;
            if (const auto *store = dyn_cast<BinaryOperator>(side->IgnoreParenImpCasts())) {
                if (store->getOpcode() == BO_Assign) side = store->getLHS();
            }
            var = pointer_var(side);
            when_true_null = compare->getOpcode() == BO_EQ;
        } else {
            return;
        }
        if (var == nullptr || tracked.count(var) == 0) return;
        if (flip) when_true_null = !when_true_null;
        bool null_here = index == 0 ? when_true_null : !when_true_null;
        if (null_here) {
            if (maybe.count(var) == 0) maybe.insert(tested_tag(var));
            maybe.insert(var);
        } else {
            maybe.erase(var);
            maybe.erase(tested_tag(var));
        }
    }

    void note_batch104_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        NullSet tracked;
        NullSet escaped;
        bool sources = false;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<MSAsmStmt>(stmt) || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var == nullptr) continue;
                    if (var->getInit() != nullptr) {
                        if (const VarDecl *copied = pointer_var(var->getInit()->IgnoreParenCasts())) escaped.insert(copied);
                    }
                    if (!var->hasLocalStorage() || !var->getType()->isPointerType() || var->getType().isVolatileQualified()) continue;
                    tracked.insert(var);
                    if (var->getInit() != nullptr && null_source(var->getInit(), context_)) sources = true;
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->getOpcode() == BO_Assign && null_source(binary->getRHS(), context_)) sources = true;
                if (binary->isEqualityOp() && (null_source(binary->getRHS(), context_) || null_source(binary->getLHS(), context_))) sources = true;
            } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->getOpcode() == UO_AddrOf) {
                    if (const VarDecl *var = pointer_var(unary->getSubExpr())) escaped.insert(var);
                }
                if (unary->getOpcode() == UO_LNot && unary->getSubExpr()->IgnoreParenImpCasts()->getType()->isPointerType()) sources = true;
            } else if (const auto *cast = dyn_cast<ImplicitCastExpr>(stmt)) {
                // a copy into another object: the copy may be tested instead
                if (cast->getCastKind() == CK_LValueToRValue) {
                    if (const VarDecl *var = pointer_var(cast->getSubExpr())) {
                        const Stmt *user = plain_parent(cast);
                        if (const auto *store = dyn_cast_or_null<BinaryOperator>(user)) {
                            if (store->isAssignmentOp() && store->getRHS()->IgnoreParenCasts() == cast->IgnoreParenCasts()) escaped.insert(var);
                        } else if (user != nullptr && (isa<DeclStmt>(user) || isa<InitListExpr>(user))) {
                            escaped.insert(var);
                        }
                    }
                }
            }
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                if (ref->refersToEnclosingVariableOrCapture()) {
                    if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) escaped.insert(var);
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const ParmVarDecl *param : fn->parameters()) {
            if (param->getType()->isPointerType() && !param->getType().isVolatileQualified()) tracked.insert(param);
        }
        if (!sources) return;
        for (const VarDecl *var : escaped) tracked.erase(var);
        if (tracked.empty()) return;
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::vector<std::optional<NullSet>> exits(cfg->getNumBlockIDs());
        auto entry_state = [&](const CFGBlock *block, NullSet &state) {
            if (block == &cfg->getEntry()) return true;
            std::vector<NullSet> edges;
            for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                const CFGBlock *from = pred.getReachableBlock();
                if (from == nullptr || !exits[from->getBlockID()].has_value()) continue;
                unsigned index = 0;
                for (const CFGBlock::AdjacentBlock &succ : from->succs()) {
                    if (succ.getReachableBlock() == block) {
                        NullSet edge = *exits[from->getBlockID()];
                        null_edge(from, index, edge, tracked);
                        edges.push_back(std::move(edge));
                    }
                    ++index;
                }
            }
            if (edges.size() == 1) {
                state = edges.front();
            } else {
                for (const NullSet &edge : edges) {
                    for (const VarDecl *var : edge) {
                        if ((reinterpret_cast<uintptr_t>(var) & 1U) == 0 && edge.count(tested_tag(var)) == 0) state.insert(var);
                    }
                }
            }
            return !edges.empty();
        };
        auto run_block = [&](const CFGBlock *block, NullSet &state, bool report) {
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) null_step(item->getStmt(), state, tracked, report);
            }
        };
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            NullSet state;
            if (!entry_state(block, state)) continue;
            run_block(block, state, false);
            std::optional<NullSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;
        for (const CFGBlock *block : *cfg) {
            NullSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            run_block(block, state, true);
        }
    }

    void note_batch87_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->isTemplateInstantiation()) return;
        if (!user_location(sm_, fn->getLocation()) || fn->getBody() == nullptr) return;
        // objects whose address is taken or that are captured, and plain reads
        std::set<const VarDecl *> escaped;
        std::map<const VarDecl *, int> named;
        dead_store_reads_.clear();
        bool opaque = false;
        std::vector<std::pair<const Stmt *, const Stmt *>> work{{fn->getBody(), nullptr}};
        while (!work.empty()) {
            auto [stmt, parent] = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<MSAsmStmt>(stmt)) opaque = true;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && callee->getIdentifier() != nullptr && callee->getName().contains("setjmp")) opaque = true;
            }
            if (isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) opaque = true;
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) {
                    const auto *unary = dyn_cast_or_null<UnaryOperator>(parent);
                    if (unary != nullptr && unary->getOpcode() == UO_AddrOf) escaped.insert(var);
                    if (ref->refersToEnclosingVariableOrCapture()) escaped.insert(var);
                    const auto *binary = dyn_cast_or_null<BinaryOperator>(parent);
                    bool written = binary != nullptr && binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParenCasts() == ref;
                    if (!written) dead_store_reads_.insert(var);
                    if (var->getType()->isArrayType()) escaped.insert(var);
                    SourceLocation spelled = sm_.getSpellingLoc(ref->getLocation());
                    if (spelled.isValid() && sm_.isWrittenInMainFile(spelled) == sm_.isWrittenInMainFile(fn->getLocation())) ++named[var];
                }
            }
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    if (const auto *var = dyn_cast<VarDecl>(decl)) ++named[var];
                }
            }
            if (const auto *member = dyn_cast<CXXMemberCallExpr>(stmt)) (void)member;
            for (const Stmt *child : stmt->children()) {
                const Stmt *up = stmt;
                if (isa<ParenExpr>(stmt) || isa<ImplicitCastExpr>(stmt)) up = parent;
                work.push_back({child, up});
            }
        }
        if (opaque) return;
        // a name written more often in the body than the AST uses it is also used
        // in code the preprocessor dropped (#if, macros that discard their
        // arguments): such objects are left out
        std::map<std::string, int> written;
        SourceRange range = fn->getBody()->getSourceRange();
        SourceLocation from = sm_.getExpansionLoc(range.getBegin());
        SourceLocation upto = sm_.getExpansionLoc(range.getEnd());
        if (from.isValid() && upto.isValid() && sm_.getFileID(from) == sm_.getFileID(upto)) {
            bool invalid = false;
            llvm::StringRef buffer = sm_.getBufferData(sm_.getFileID(from), &invalid);
            unsigned begin = sm_.getFileOffset(from);
            unsigned end = sm_.getFileOffset(upto);
            if (!invalid && begin < end && end <= buffer.size()) {
                Lexer lexer(sm_.getLocForStartOfFile(sm_.getFileID(from)), context_.getLangOpts(), buffer.begin(), buffer.begin() + begin, buffer.end());
                Token tok;
                while (!lexer.LexFromRawLexer(tok) && sm_.getFileOffset(tok.getLocation()) <= end) {
                    if (tok.is(tok::raw_identifier)) ++written[tok.getRawIdentifier().str()];
                }
            }
        }
        for (const ParmVarDecl *param : fn->parameters()) {
            if (param->getIdentifier() == nullptr) continue;
            auto text = written.find(param->getName().str());
            if (text != written.end() && text->second > named[param]) escaped.insert(param);
        }
        for (const auto &entry : named) {
            if (entry.first->getIdentifier() == nullptr || isa<ParmVarDecl>(entry.first)) continue;
            auto text = written.find(entry.first->getName().str());
            if (text != written.end() && text->second > entry.second) escaped.insert(entry.first);
        }
        AnalysisDeclContextManager manager(context_);
        AnalysisDeclContext *analysis = manager.getContext(fn);
        if (analysis == nullptr) return;
        analysis->getCFGBuildOptions().setAllAlwaysAdd();
        // keep branches that a configuration macro made constant (`IS_ENABLED(X) && flag`)
        analysis->getCFGBuildOptions().PruneTriviallyFalseEdges = false;
        if (analysis->getCFG() == nullptr) return;
        LiveVariables *live = analysis->getAnalysis<LiveVariables>();
        if (live == nullptr) return;
        DeadStoreObserver observer(*this, escaped);
        live->runOnAllBlocks(observer);
    }

    // A function declared noreturn whose end or a return is reachable (mark
    // noreturn_returns at the closing brace).
    void note_noreturn_returns(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->isTemplateInstantiation()) return;
        if (!fn->hasAttr<C11NoReturnAttr>() && !fn->hasAttr<CXX11NoReturnAttr>() && !fn->hasAttr<NoReturnAttr>()) return;
        if (!user_location(sm_, fn->getLocation())) return;
        const auto *body = dyn_cast<CompoundStmt>(fn->getBody());
        if (body == nullptr) return;
        CFG::BuildOptions options;
        std::unique_ptr<CFG> graph = CFG::buildCFG(fn, const_cast<CompoundStmt *>(body), const_cast<ASTContext *>(&context_), options);
        if (!graph) return;
        std::set<const CFGBlock *> seen;
        std::vector<const CFGBlock *> work{&graph->getEntry()};
        while (!work.empty()) {
            const CFGBlock *block = work.back();
            work.pop_back();
            if (block == nullptr || !seen.insert(block).second) continue;
            for (const CFGBlock::AdjacentBlock &next : block->succs()) {
                if (next.getReachableBlock() != nullptr) work.push_back(next.getReachableBlock());
            }
        }
        const CFGBlock &exit = graph->getExit();
        for (const CFGBlock::AdjacentBlock &before : exit.preds()) {
            const CFGBlock *block = before.getReachableBlock();
            if (block == nullptr || seen.count(block) == 0 || block->hasNoReturnElement()) continue;
            bool throws = false;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) {
                    if (isa<CXXThrowExpr>(item->getStmt())) throws = true;
                }
            }
            if (throws) continue;
            add_ast_mark("noreturn_returns", body->getRBracLoc());
            return;
        }
    }

    // Functions of the unit with a body, for the call graph (recursion_call).
    void note_graph_function(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->isTemplateInstantiation() || fn->isConstexpr()) return;
        if (!user_location(sm_, fn->getLocation())) return;
        graph_functions_.push_back(fn);
    }

    // Each cycle of direct calls once, at the call that closes it in a depth
    // first walk from the functions in source order.
    void finish_recursion() {
        std::map<const FunctionDecl *, std::vector<const CallExpr *>> calls;
        std::set<const FunctionDecl *> known;
        for (const FunctionDecl *fn : graph_functions_) known.insert(fn->getCanonicalDecl());
        for (const FunctionDecl *fn : graph_functions_) {
            std::vector<const CallExpr *> found;
            calls_in(fn->getBody(), found);
            for (const CallExpr *call : found) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && known.count(callee->getCanonicalDecl()) > 0) calls[fn->getCanonicalDecl()].push_back(call);
            }
        }
        std::map<const FunctionDecl *, int> state;   // 1 on the stack, 2 done
        for (const FunctionDecl *fn : graph_functions_) {
            if (state[fn->getCanonicalDecl()] == 0) recursion_walk(fn->getCanonicalDecl(), calls, state);
        }
    }
    void recursion_walk(const FunctionDecl *fn, std::map<const FunctionDecl *, std::vector<const CallExpr *>> &calls,
                        std::map<const FunctionDecl *, int> &state) {
        state[fn] = 1;
        for (const CallExpr *call : calls[fn]) {
            const FunctionDecl *callee = call->getDirectCallee()->getCanonicalDecl();
            if (state[callee] == 1) {
                add_ast_mark("recursion_call", call->getBeginLoc());
            } else if (state[callee] == 0) {
                recursion_walk(callee, calls, state);
            }
        }
        state[fn] = 2;
    }

    void finish_batch36() {
        // a name written more than once in the main file (also in skipped
        // code or another configuration) counts as used
        std::map<std::string, int> words;
        if (!main_macros_.empty()) {
            bool invalid = false;
            llvm::StringRef buffer = sm_.getBufferData(sm_.getMainFileID(), &invalid);
            size_t at = 0;
            while (!invalid && at < buffer.size()) {
                char letter = buffer[at];
                if (llvm::isAlpha(letter) || letter == '_') {
                    size_t start = at;
                    while (at < buffer.size() && (llvm::isAlnum(buffer[at]) || buffer[at] == '_')) ++at;
                    ++words[buffer.slice(start, at).str()];
                } else if (llvm::isDigit(letter)) {
                    while (at < buffer.size() && (llvm::isAlnum(buffer[at]) || buffer[at] == '_')) ++at;
                } else {
                    ++at;
                }
            }
        }
        for (const auto &entry : main_macros_) {
            if (used_macros_.count(entry.first) > 0) continue;
            bool invalid = false;
            const char *start = sm_.getCharacterData(entry.second, &invalid);
            if (invalid) continue;
            std::string name;
            while (*start != 0 && (llvm::isAlnum(*start) || *start == '_')) name += *start++;
            if (words[name] > 1) continue;
            add_spelled_mark("unused_macro", entry.second);
        }
        finish_recursion();
    }

    // The blocks of a CFG reachable from its entry; with stop_noreturn the
    // edges out of blocks with a noreturn call are not followed.
    static std::set<const CFGBlock *> reachable_blocks(const CFG &graph, bool stop_noreturn) {
        std::set<const CFGBlock *> seen;
        std::vector<const CFGBlock *> work{&graph.getEntry()};
        while (!work.empty()) {
            const CFGBlock *block = work.back();
            work.pop_back();
            if (block == nullptr || !seen.insert(block).second) continue;
            if (stop_noreturn && block->hasNoReturnElement()) continue;
            for (const CFGBlock::AdjacentBlock &next : block->succs()) {
                if (next.getReachableBlock() != nullptr) work.push_back(next.getReachableBlock());
            }
        }
        return seen;
    }
    static const Stmt *last_stmt(const CFGBlock &block) {
        const Stmt *last = nullptr;
        for (const CFGElement &element : block) {
            if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) last = item->getStmt();
        }
        return last;
    }

    // Function bodies by the CFG: missing_return (a non-void function whose
    // end can be reached without a return, at the closing brace) and
    // never_returns (a function that is not declared noreturn and whose exit
    // no path reaches, at its name).
    void note_function_paths(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->isTemplateInstantiation()) return;
        if (fn->isMain() || fn->isNoReturn() || fn->isImplicit() || fn->isDefaulted() || !user_location(sm_, fn->getLocation())) return;
        if (fn->getLocation().isMacroID()) return;
        const auto *body = dyn_cast<CompoundStmt>(fn->getBody());
        if (body == nullptr || isa<CoroutineBodyStmt>(fn->getBody())) return;
        CFG::BuildOptions options;
        std::unique_ptr<CFG> graph = CFG::buildCFG(fn, const_cast<CompoundStmt *>(body), const_cast<ASTContext *>(&context_), options);
        if (!graph) return;
        std::set<const CFGBlock *> seen = reachable_blocks(*graph, false);
        const CFGBlock &exit = graph->getExit();
        if (!fn->getReturnType()->isVoidType() && !fn->getReturnType()->isUndeducedType()) {
            for (const CFGBlock::AdjacentBlock &before : exit.preds()) {
                const CFGBlock *block = before.getReachableBlock();
                if (block == nullptr || seen.count(block) == 0 || block->hasNoReturnElement()) continue;
                // The try dispatch's edge to the exit is an exception no handler takes.
                const Stmt *terminator = block->getTerminatorStmt();
                if (terminator != nullptr && isa<CXXTryStmt>(terminator)) continue;
                const Stmt *last = last_stmt(*block);
                if (last != nullptr && (isa<ReturnStmt>(last) || isa<CXXThrowExpr>(last))) continue;
                add_ast_mark("missing_return", body->getRBracLoc());
                break;
            }
        }
        const auto *method = dyn_cast<CXXMethodDecl>(fn);
        if (method != nullptr && method->isVirtual()) return;
        std::set<const CFGBlock *> live = reachable_blocks(*graph, true);
        if (live.count(&exit) > 0 || body->body_empty()) return;
        bool throws = false;
        for (const CFGBlock *block : live) {
            const Stmt *last = last_stmt(*block);
            if (last != nullptr && isa<CXXThrowExpr>(last)) throws = true;
        }
        if (throws || directive_inside(body)) return;
        add_ast_mark("never_returns", fn->getLocation());
    }

    // A preprocessor directive inside a statement's text.
    bool directive_inside(const Stmt *stmt) const {
        SourceLocation from = stmt->getBeginLoc();
        SourceLocation to = stmt->getEndLoc();
        if (from.isMacroID() || to.isMacroID() || sm_.getFileID(from) != sm_.getFileID(to)) return true;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(sm_.getFileID(from), &invalid);
        if (invalid) return true;
        llvm::StringRef text = buffer.slice(sm_.getFileOffset(from), sm_.getFileOffset(to));
        size_t line = text.find('\n');
        while (line != llvm::StringRef::npos) {
            if (text.drop_front(line + 1).ltrim(" \t").starts_with("#")) return true;
            line = text.find('\n', line + 1);
        }
        return false;
    }

    // A local (automatic) object named by an expression: &local, a local
    // array that decays, or (want_ref) the local itself.
    const VarDecl *local_address(const Expr *expr, bool want_ref) const {
        const Expr *bare = expr->IgnoreParens();
        while (const auto *cast = dyn_cast<ImplicitCastExpr>(bare)) {
            CastKind kind = cast->getCastKind();
            bool plain = kind == CK_NoOp || kind == CK_DerivedToBase || kind == CK_UncheckedDerivedToBase || kind == CK_LValueToRValue || kind == CK_BitCast;
            if (!plain && !(kind == CK_ArrayToPointerDecay && !want_ref)) return nullptr;
            bare = cast->getSubExpr()->IgnoreParens();
        }
        if (const auto *address = dyn_cast<UnaryOperator>(bare)) {
            if (address->getOpcode() == UO_AddrOf) bare = address->getSubExpr()->IgnoreParenImpCasts();
            else return nullptr;
        } else if (!want_ref) {
            const auto *decay = dyn_cast<ImplicitCastExpr>(expr->IgnoreParens());
            if (decay == nullptr || decay->getCastKind() != CK_ArrayToPointerDecay) return nullptr;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(bare);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || var->getType()->isReferenceType()) return nullptr;
        if (isa<ParmVarDecl>(var) && var->getType()->isArrayType()) return nullptr;
        return var;
    }

    // `global = &local;` followed in the same block by `global = other;` with
    // no return, goto or break in between: the address is set back before the
    // local ends (a context pointer saved and restored around a call).
    bool restored_later(const BinaryOperator *assign) {
        const auto *target = dyn_cast<DeclRefExpr>(assign->getLHS()->IgnoreParenImpCasts());
        if (target == nullptr) return false;
        auto parents = context_.getParents(*assign);
        if (parents.size() != 1) return false;
        const auto *block = parents[0].get<CompoundStmt>();
        if (block == nullptr) return false;
        bool after = false;
        for (const Stmt *item : block->body()) {
            if (item == assign) {
                after = true;
                continue;
            }
            if (!after) continue;
            if (const auto *reset = dyn_cast<BinaryOperator>(item)) {
                const auto *ref = dyn_cast<DeclRefExpr>(reset->getLHS()->IgnoreParenImpCasts());
                if (reset->getOpcode() == BO_Assign && ref != nullptr && ref->getDecl() == target->getDecl()) {
                    return local_address(reset->getRHS(), false) == nullptr;
                }
            }
            if (leaves_block(item)) return false;
        }
        return false;
    }

    static bool leaves_block(const Stmt *stmt) {
        if (stmt == nullptr) return false;
        if (isa<ReturnStmt>(stmt) || isa<GotoStmt>(stmt) || isa<IndirectGotoStmt>(stmt) || isa<BreakStmt>(stmt) ||
            isa<ContinueStmt>(stmt) || isa<CXXThrowExpr>(stmt)) return true;
        if (isa<LambdaExpr>(stmt)) return false;
        for (const Stmt *child : stmt->children()) {
            if (leaves_block(child)) return true;
        }
        return false;
    }

    // Batch 37 statement facts: local addresses stored in longer-lived
    // objects or returned (escaping_address), overlapping copies
    // (overlapping_copy), free of something not allocated (free_unallocated),
    // FILE objects dereferenced (file_dereference), fclose and later uses.
    void note_batch37(const Stmt *stmt) {
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) {
            const Expr *value = back->getRetValue();
            const auto *fn = value != nullptr ? dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(back)) : nullptr;
            if (fn == nullptr || fn->isDependentContext()) return;
            bool by_ref = fn->getReturnType()->isReferenceType();
            if (!by_ref && !fn->getReturnType()->isPointerType()) return;
            if (local_address(value, by_ref) != nullptr) add_ast_mark("escaping_address", value->getBeginLoc());
            return;
        }
        if (const auto *assign = dyn_cast<BinaryOperator>(stmt)) {
            if (assign->getOpcode() == BO_Assign) {
                const Expr *target = assign->getLHS()->IgnoreParenImpCasts();
                bool longer = false;
                if (const auto *ref = dyn_cast<DeclRefExpr>(target)) {
                    const auto *var = dyn_cast<VarDecl>(ref->getDecl());
                    longer = var != nullptr && var->hasGlobalStorage();
                } else if (const auto *deref = dyn_cast<UnaryOperator>(target)) {
                    const auto *ref = deref->getOpcode() == UO_Deref ? dyn_cast<DeclRefExpr>(deref->getSubExpr()->IgnoreParenImpCasts()) : nullptr;
                    longer = ref != nullptr && isa<ParmVarDecl>(ref->getDecl());
                }
                if (longer && local_address(assign->getRHS(), false) != nullptr && !restored_later(assign)) {
                    add_ast_mark("escaping_address", assign->getRHS()->getBeginLoc());
                }
                const auto *ref = dyn_cast<DeclRefExpr>(target);
                if (ref != nullptr) stream_writes_.push_back({ref->getDecl(), assign});
            }
            return;
        }
        if (const auto *deref = dyn_cast<UnaryOperator>(stmt)) {
            if (deref->getOpcode() == UO_Deref && file_pointer(deref->getSubExpr()->getType()) && !system_spelled(deref->getBeginLoc())) {
                add_ast_mark("file_dereference", deref->getBeginLoc());
            }
            return;
        }
        if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            if (member->isArrow() && file_pointer(member->getBase()->getType()) && !system_spelled(member->getBeginLoc())) {
                add_ast_mark("file_dereference", member->getBeginLoc());
            }
            return;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (file_pointer(ref->getType())) stream_uses_.push_back({ref->getDecl(), ref});
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return;
        SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
        if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return;
        llvm::StringRef name = callee->getName();
        if ((name == "memcpy" || name == "strcpy" || name == "strncpy" || name == "strcat" || name == "strncat") && call->getNumArgs() >= 2) {
            long long first_offset = 0, second_offset = 0;
            bool first_known = true, second_known = true;
            const ValueDecl *first = copy_base(call->getArg(0), first_offset, first_known);
            const ValueDecl *second = copy_base(call->getArg(1), second_offset, second_known);
            bool apart = false;
            if (first_known && second_known && call->getNumArgs() == 3 && name == "memcpy") {
                Expr::EvalResult size;
                if (!call->getArg(2)->isValueDependent() && call->getArg(2)->EvaluateAsInt(size, context_)) {
                    long long gap = first_offset > second_offset ? first_offset - second_offset : second_offset - first_offset;
                    apart = gap >= size.Val.getInt().getExtValue();
                }
            }
            if (first != nullptr && first == second && first_known && second_known && !apart && !(first_known && second_known && first_offset == second_offset && name == "memcpy")) {
                add_ast_mark("overlapping_copy", call->getBeginLoc());
            }
        }
        if ((name == "free" || name == "realloc") && call->getNumArgs() >= 1) {
            const Expr *arg = call->getArg(0)->IgnoreParenCasts();
            bool bad = isa<StringLiteral>(arg);
            const auto *decay = dyn_cast<ImplicitCastExpr>(call->getArg(0)->IgnoreParens());
            while (decay != nullptr && decay->getCastKind() != CK_ArrayToPointerDecay) decay = dyn_cast<ImplicitCastExpr>(decay->getSubExpr()->IgnoreParens());
            if (decay != nullptr) {
                const auto *ref = dyn_cast<DeclRefExpr>(decay->getSubExpr()->IgnoreParenImpCasts());
                const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                bad = bad || (var != nullptr && !isa<ParmVarDecl>(var) && var->getType()->isArrayType());
            }
            if (const auto *address = dyn_cast<UnaryOperator>(arg)) {
                if (address->getOpcode() == UO_AddrOf) {
                    const auto *ref = dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParenImpCasts());
                    bad = bad || (ref != nullptr && isa<VarDecl>(ref->getDecl()) && !ref->getType()->isPointerType());
                }
            }
            if (bad) add_ast_mark("free_unallocated", call->getArg(0)->getBeginLoc());
        }
        if (name == "fclose" && call->getNumArgs() == 1) {
            const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
            if (ref != nullptr) stream_closes_.push_back({ref->getDecl(), call});
        }
    }

    // The variable a copy argument points into, and its constant offset.
    const ValueDecl *copy_base(const Expr *expr, long long &offset, bool &known) const {
        expr = expr->IgnoreParenCasts();
        if (const auto *sum = dyn_cast<BinaryOperator>(expr)) {
            if (sum->getOpcode() == BO_Add || sum->getOpcode() == BO_Sub) {
                Expr::EvalResult value;
                if (!sum->getRHS()->isValueDependent() && sum->getRHS()->EvaluateAsInt(value, context_)) {
                    offset += (sum->getOpcode() == BO_Add ? 1 : -1) * value.Val.getInt().getExtValue();
                } else {
                    known = false;
                }
                return copy_base(sum->getLHS(), offset, known);
            }
            return nullptr;
        }
        if (const auto *address = dyn_cast<UnaryOperator>(expr)) {
            if (address->getOpcode() != UO_AddrOf) return nullptr;
            const auto *element = dyn_cast<ArraySubscriptExpr>(address->getSubExpr()->IgnoreParens());
            if (element == nullptr) return nullptr;
            Expr::EvalResult value;
            if (!element->getIdx()->isValueDependent() && element->getIdx()->EvaluateAsInt(value, context_)) {
                offset += value.Val.getInt().getExtValue();
            } else {
                known = false;
            }
            return copy_base(element->getBase(), offset, known);
        }
        const auto *ref = dyn_cast<DeclRefExpr>(expr);
        return ref != nullptr ? ref->getDecl() : nullptr;
    }

    // A pointer to the library's FILE.
    static bool file_pointer(QualType type) {
        if (type.isNull() || !type->isPointerType()) return false;
        for (QualType step = type->getPointeeType(); !step.isNull();) {
            const auto *named = step->getAs<TypedefType>();
            if (named == nullptr) break;
            if (named->getDecl()->getName() == "FILE") return true;
            step = named->getDecl()->getUnderlyingType();
        }
        return false;
    }
    bool system_spelled(SourceLocation loc) const {
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        return spelled.isValid() && sm_.isInSystemHeader(spelled);
    }

    // The function that holds a statement.
    const Decl *enclosing_function_decl(const Stmt *stmt) const {
        DynTypedNode node = DynTypedNode::create(*stmt);
        for (int depth = 0; depth < 256; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.empty()) return nullptr;
            node = parents[0];
            if (node.get<LambdaExpr>() != nullptr) return nullptr;
            if (const auto *fn = node.get<FunctionDecl>()) return fn;
        }
        return nullptr;
    }

    // Uses of a FILE pointer that fclose ran before on one path, with no new
    // value in between (closed_stream_use).
    // True when nothing conditional (a branch, loop, switch, ?: or && / ||)
    // stands between first and the statement it shares with second, so first
    // runs whenever that shared statement goes on to second.
    bool unconditional_below(const Stmt *first, const Stmt *second) const {
        std::vector<const Stmt *> one = stmt_chain(first);
        std::vector<const Stmt *> two = stmt_chain(second);
        for (size_t at = 1; at < one.size(); ++at) {
            const Stmt *step = one[at];
            if (std::find(two.begin(), two.end(), step) != two.end()) return true;
            if (isa<IfStmt>(step) || isa<SwitchStmt>(step) || isa<WhileStmt>(step) || isa<DoStmt>(step) || isa<ForStmt>(step)) return false;
            if (isa<CXXForRangeStmt>(step) || isa<ConditionalOperator>(step) || isa<BinaryConditionalOperator>(step) || isa<SwitchCase>(step)) return false;
            if (const auto *binary = dyn_cast<BinaryOperator>(step)) {
                if (binary->getOpcode() == BO_LAnd || binary->getOpcode() == BO_LOr) return false;
            }
        }
        return false;
    }

    // Batch 38 marks from diagnostics (DiagSeen): implicit_int,
    // undeclared_call, include_form, orphan_conditional, atomic_void,
    // jump_into_try, early_catch_all, mixed_string_prefix, linkage_conflict.
    void finish_diagnostics() {
        if (diag_sink == nullptr) return;
        for (const DiagSeen &one : *diag_sink) {
            unsigned id = one.id;
            if (one.loc.isInvalid()) continue;
            if (id == diag::ext_missing_type_specifier) add_ast_mark("implicit_int", declaration_begin(one.loc));
            if (id == diag::err_static_non_static || id == diag::err_non_static_static) add_ast_mark("linkage_conflict", declaration_begin(one.loc));
            if (id == diag::ext_implicit_function_decl_c99 || id == diag::warn_implicit_function_decl || id == diag::ext_implicit_lib_function_decl || id == diag::ext_implicit_lib_function_decl_c99) {
                add_ast_mark("undeclared_call", one.loc);
            }
            if (id == diag::err_pp_expects_filename) add_ast_mark("include_form", one.loc);
            if (id == diag::err_pp_endif_without_if || id == diag::pp_err_else_without_if || id == diag::pp_err_elif_without_if) add_ast_mark("orphan_conditional", directive_hash(one.loc));
            if (id == diag::err_atomic_specifier_bad_type && one.atomic_void) add_ast_mark("atomic_void", one.loc);
            if ((id == diag::err_goto_into_protected_scope || id == diag::err_switch_into_protected_scope) && one.try_scope) add_ast_mark("jump_into_try", one.loc);
            if (id == diag::err_early_catch_all) add_ast_mark("early_catch_all", one.loc);
            if (id == diag::warn_unsequenced_mod_mod || id == diag::warn_unsequenced_mod_use) add_ast_mark("unsequenced_access", one.loc);
            if (id == diag::warn_mismatched_delete_new) add_ast_mark("ub_delete_form", one.loc);
            if (id == diag::warn_binding_null_to_reference) add_ast_mark("ub_null_reference", one.loc);
            if (!one.error && constraint_diagnostic(id) && !listed_diagnostic(id)) add_ast_mark("constraint_violation", one.loc);
            if (id == diag::err_unsupported_string_concat) add_ast_mark("mixed_string_prefix", one.loc);
            if (id == diag::warn_explicit_instantiation_after_specialization) add_ast_mark("instantiation_after_specialization", one.loc);
            if (id == diag::err_cast_pointer_to_non_pointer_int || id == diag::err_cast_pointer_from_non_pointer_int) add_ast_mark("float_pointer_cast", cast_open(one.loc));
            if (id == diag::err_missing_exception_specification || id == diag::err_mismatched_exception_spec || id == diag::ext_missing_exception_specification || id == diag::ext_mismatched_exception_spec) {
                add_ast_mark("exception_spec_mismatch", one.loc);
            }
            if (id == diag::ext_register_storage_class || id == diag::warn_deprecated_register) add_ast_mark("obsolescent", one.loc);
            if (id == diag::warn_cannot_pass_non_pod_arg_to_vararg || id == diag::warn_non_pod_vararg_with_format_string || id == diag::err_cannot_pass_to_vararg || id == diag::err_cannot_pass_to_vararg_format || id == diag::err_cannot_pass_non_trivial_c_struct_to_vararg) {
                add_ast_mark("vararg_type", one.loc);
            }
        }
    }

    // The ( of the C-style cast whose operand starts at `loc`, else `loc`.
    SourceLocation cast_open(SourceLocation loc) const {
        if (!loc.isFileID()) return loc;
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(loc);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(place.first, &invalid);
        if (invalid || place.second > buffer.size()) return loc;
        size_t at = place.second;
        while (at > 0 && (buffer[at - 1] == ' ' || buffer[at - 1] == '\t')) --at;
        if (at == 0 || buffer[at - 1] != ')') return loc;
        int depth = 0;
        while (at > 0) {
            --at;
            if (buffer[at] == '\n') return loc;
            if (buffer[at] == ')') ++depth;
            if (buffer[at] == '(' && --depth == 0) return sm_.getComposedLoc(place.first, static_cast<unsigned>(at));
        }
        return loc;
    }

    static bool ctype_name(llvm::StringRef name) {
        static const std::set<std::string> names = {"isalnum", "isalpha", "isblank", "iscntrl", "isdigit", "isgraph", "islower",
                                                    "isprint", "ispunct", "isspace", "isupper", "isxdigit", "tolower", "toupper"};
        return names.count(name.str()) > 0;
    }

    // The callee of `call` when it is a function declared in a system header.
    const FunctionDecl *library_callee(const CallExpr *call) const {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr) return nullptr;
        SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
        if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return nullptr;
        return callee;
    }

    // The type an argument points to as written (before the conversion to
    // void *), arrays reduced to their elements; null when unknown or void.
    // An object type whose representation has padding on the target
    // (OC-0428): gaps between or after the members of a structure, a union
    // member smaller than the union, unused bits next to bit-fields, also in
    // nested members and array elements. C++ classes with bases or virtual
    // functions, incomplete types and dependent types count as without.
    bool has_padding(QualType type, uint64_t limit, int depth) const {
        if (depth > 8 || type.isNull() || type->isDependentType() || type->isIncompleteType()) return false;
        if (const auto *array = context_.getAsConstantArrayType(type)) return has_padding(array->getElementType(), limit, depth + 1);
        const auto *tag = type->getAs<RecordType>();
        if (tag == nullptr) return false;
        const RecordDecl *record = tag->getDecl()->getDefinition();
        if (record == nullptr || record->isInvalidDecl()) return false;
        if (const auto *cxx = dyn_cast<CXXRecordDecl>(record)) {
            if (cxx->getNumBases() > 0 || cxx->isDynamicClass()) return false;
        }
        const ASTRecordLayout &layout = context_.getASTRecordLayout(record);
        uint64_t size = static_cast<uint64_t>(context_.toBits(layout.getSize()));
        uint64_t expected = 0;
        for (const FieldDecl *field : record->fields()) {
            QualType member = field->getType();
            if (member->isIncompleteArrayType()) break;
            if (member->isIncompleteType() || member->isDependentType()) return false;
            uint64_t offset = layout.getFieldOffset(field->getFieldIndex());
            uint64_t width = context_.getTypeSize(member);
            if (field->isBitField()) {
                if (field->getBitWidth()->isValueDependent()) return false;
#if CLANG_VERSION_MAJOR >= 20
                width = field->getBitWidthValue();
#else
                width = field->getBitWidthValue(context_);
#endif
            }
            if (offset >= limit) break;
            if (record->isUnion()) {
                if (width != size && width < limit) return true;
            } else if (offset != expected) {
                return true;
            }
            if (!field->isBitField() && has_padding(member, limit - offset, depth + 1)) return true;
            if (!record->isUnion()) expected = offset + width;
        }
        return record->isUnion() ? false : (expected != size && expected < limit);
    }

    QualType written_pointee(const Expr *arg) const {
        QualType type = arg->IgnoreParenImpCasts()->getType();
        QualType target;
        if (const ArrayType *array = context_.getAsArrayType(type)) target = array->getElementType();
        else if (type->isPointerType()) target = type->getPointeeType();
        else return QualType();
        while (const ArrayType *array = context_.getAsArrayType(target)) target = array->getElementType();
        if (target->isVoidType() || target->isIncompleteType()) return QualType();
        return target;
    }

    static bool pointer_to_mutable(QualType type) {
        return !type.isNull() && type->isPointerType() && !type->getPointeeType().isConstQualified();
    }

    // A char that may be negative (plain char where it is signed, signed char).
    static bool maybe_negative_char(QualType type) {
        return type->isSpecificBuiltinType(BuiltinType::Char_S) || type->isSpecificBuiltinType(BuiltinType::SChar);
    }

    // The variable an expression names (after parens and implicit casts), or of &variable.
    static const ValueDecl *named_variable(const Expr *expr, bool address) {
        const Expr *bare = expr->IgnoreParenImpCasts();
        if (address) {
            const auto *unary = dyn_cast<UnaryOperator>(bare);
            if (unary == nullptr || unary->getOpcode() != UO_AddrOf) return nullptr;
            bare = unary->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *ref = dyn_cast<DeclRefExpr>(bare);
        return ref != nullptr && isa<VarDecl>(ref->getDecl()) ? ref->getDecl() : nullptr;
    }

    // `out << std::endl`: a manipulator of the standard library handed to << or
    // >> is how the stream interface is meant to be used, not a function name
    // written by mistake without its call (OC-0195).
    bool stream_manipulator(const ImplicitCastExpr *decay, const DeclRefExpr *ref) {
        const auto *callee = cast<FunctionDecl>(ref->getDecl());
        if (!callee->isInStdNamespace()) return false;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Expr *>(decay));
        for (int depth = 0; depth < 4; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return false;
            node = parents[0];
            if (const auto *op = node.get<CXXOperatorCallExpr>()) {
                return (op->getOperator() == OO_LessLess || op->getOperator() == OO_GreaterGreater) && op->getNumArgs() == 2;
            }
            const Expr *outer = node.get<Expr>();
            if (outer == nullptr || !(isa<ImplicitCastExpr>(outer) || isa<ParenExpr>(outer) || isa<MaterializeTemporaryExpr>(outer))) return false;
        }
        return false;
    }

    // Batch 40 statement facts: function_designator, inline_asm_keyword,
    // incompatible_copy, memcmp_type, memcmp_string, const_result,
    // ctype_char, and the thread and mutex calls for finish_batch40.
    void note_batch40(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        if (const auto *decay = dyn_cast<ImplicitCastExpr>(stmt)) {
            const auto *ref = dyn_cast<DeclRefExpr>(decay->getSubExpr()->IgnoreParens());
            if (decay->getCastKind() == CK_FunctionToPointerDecay && ref != nullptr && isa<FunctionDecl>(ref->getDecl()) && !decay->isValueDependent()) {
                auto parents = context_.getParents(*decay);
                const CallExpr *call = parents.size() == 1 ? parents[0].get<CallExpr>() : nullptr;
                bool called = call != nullptr && call->getCallee() == decay;
                if (!called) decayed_functions_.insert(cast<FunctionDecl>(ref->getDecl())->getCanonicalDecl());
                if (!called && !system_spelled(ref->getBeginLoc()) && !stream_manipulator(decay, ref)) add_ast_mark("function_designator", sm_.getFileLoc(ref->getBeginLoc()));
            }
            return;
        }
        if (const auto *gcc = dyn_cast<GCCAsmStmt>(stmt)) {
            SourceLocation keyword = sm_.getSpellingLoc(gcc->getAsmLoc());
            bool invalid = false;
            const char *text = sm_.getCharacterData(keyword, &invalid);
            if (lang.CPlusPlus && !invalid && text != nullptr && std::strncmp(text, "__asm", 5) == 0) add_ast_mark("inline_asm_keyword", gcc->getBeginLoc());
            return;
        }
        if (isa<MSAsmStmt>(stmt)) {
            if (lang.CPlusPlus) add_ast_mark("inline_asm_keyword", stmt->getBeginLoc());
            return;
        }
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            if (!ctype_args_.empty() && ctype_args_.count(sm_.getSpellingLoc(expr->getBeginLoc()).getRawEncoding()) > 0) note_ctype_argument(expr);
        }
        if (const auto *assign = dyn_cast<BinaryOperator>(stmt)) {
            if (assign->getOpcode() == BO_Assign) {
                const ValueDecl *var = named_variable(assign->getLHS(), false);
                if (var != nullptr) thread_writes_.push_back({var, assign});
            }
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            const ValueDecl *var = named_variable(unary, true);
            if (var != nullptr) thread_writes_.push_back({var, unary});
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        const FunctionDecl *callee = call != nullptr ? library_callee(call) : nullptr;
        if (callee == nullptr) return;
        llvm::StringRef name = callee->getName();
        unsigned count = call->getNumArgs();
        if ((name == "memcpy" || name == "memmove" || name == "memcmp") && count == 3) {
            QualType first = written_pointee(call->getArg(0));
            QualType second = written_pointee(call->getArg(1));
            if (!first.isNull() && !second.isNull() && !first->isCharType() && !second->isCharType() && !first->isStdByteType() && !second->isStdByteType() &&
                !context_.hasSameUnqualifiedType(first, second)) {
                add_ast_mark("incompatible_copy", call->getArg(1)->getBeginLoc());
            }
        }
        bool padded = false;
        if (name == "memcmp" && count == 3) {
            // only the bytes the size argument covers, when it is a constant
            uint64_t limit = UINT64_MAX;
            Expr::EvalResult bytes;
            if (!call->getArg(2)->isValueDependent() && call->getArg(2)->EvaluateAsInt(bytes, context_)) {
                limit = bytes.Val.getInt().getZExtValue() * context_.getCharWidth();
            }
            for (unsigned at = 0; at < 2 && !padded; ++at) {
                QualType target = written_pointee(call->getArg(at));
                if (!target.isNull() && has_padding(target, limit, 0)) {
                    add_ast_mark("padding_memcmp", call->getArg(at)->getBeginLoc());
                    padded = true;
                }
            }
        }
        if (name == "memcmp" && count == 3 && !lang.CPlusPlus && !padded) {
            for (unsigned at = 0; at < 2; ++at) {
                QualType target = written_pointee(call->getArg(at));
                bool fits = target.isNull() || target->isIntegerType() || target->isPointerType() || target->isBooleanType() || target->isEnumeralType();
                if (!fits) {
                    add_ast_mark("memcmp_type", call->getArg(at)->getBeginLoc());
                    break;
                }
            }
            // A string literal compared with its terminator (a constant size
            // beyond its characters); a shorter prefix compares bytes only.
            Expr::EvalResult size;
            bool sized = !call->getArg(2)->isValueDependent() && call->getArg(2)->EvaluateAsInt(size, context_);
            for (unsigned at = 0; at < 2 && sized; ++at) {
                const auto *text = dyn_cast<StringLiteral>(call->getArg(at)->IgnoreParenImpCasts());
                if (text != nullptr && size.Val.getInt().getZExtValue() > text->getByteLength()) add_ast_mark("memcmp_string", text->getBeginLoc());
            }
        }
        if (name == "getenv" || name == "localeconv" || name == "setlocale" || name == "strerror") note_const_result(call);
        if (ctype_name(name) && count == 1) note_ctype_argument(call->getArg(0)->IgnoreParenImpCasts());
        if ((name == "thrd_join" || name == "thrd_detach" || name == "pthread_join" || name == "pthread_detach") && count >= 1) {
            const ValueDecl *var = named_variable(call->getArg(0), false);
            if (var != nullptr) thread_ops_.push_back({var, call});
        }
        if (name == "mtx_init" && count == 2) {
            const ValueDecl *var = named_variable(call->getArg(0), true);
            if (var != nullptr) {
                int kind = mutex_kind(call->getArg(1));
                int &known = mutex_kinds_[var];
                known = std::max(known, kind);
            }
        }
        if (name == "mtx_timedlock" && count == 2) {
            const ValueDecl *var = named_variable(call->getArg(0), true);
            if (var != nullptr) timed_locks_.push_back({var, call->getArg(0)});
        }
    }

    // 1 when the mtx_init type names only mtx_plain or mtx_recursive, 2 otherwise.
    int mutex_kind(const Expr *type) const {
        bool named = false;
        bool timed = false;
        std::vector<const Stmt *> work = {type};
        while (!work.empty()) {
            const Stmt *node = work.back();
            work.pop_back();
            if (node == nullptr) continue;
            if (const auto *ref = dyn_cast<DeclRefExpr>(node)) {
                const auto *value = dyn_cast<EnumConstantDecl>(ref->getDecl());
                if (value == nullptr) return 2;
                llvm::StringRef word = value->getName();
                if (word == "mtx_timed") timed = true;
                else if (word == "mtx_plain" || word == "mtx_recursive") named = true;
                else return 2;
            }
            for (const Stmt *child : node->children()) work.push_back(child);
        }
        return named && !timed ? 1 : 2;
    }

    // OC-0205: a result that must be treated as const reaching a pointer to non-const.
    void note_const_result(const CallExpr *call) {
        const Stmt *node = call;
        for (int step = 0; step < 8; ++step) {
            auto parents = context_.getParents(*node);
            if (parents.size() != 1) return;
            if (const auto *cast = parents[0].get<ImplicitCastExpr>()) {
                if (!pointer_to_mutable(cast->getType())) return;
                node = cast;
                continue;
            }
            if (const auto *paren = parents[0].get<ParenExpr>()) {
                node = paren;
                continue;
            }
            bool mutable_target = false;
            if (const auto *var = parents[0].get<VarDecl>()) mutable_target = pointer_to_mutable(var->getType());
            if (const auto *assign = parents[0].get<BinaryOperator>()) {
                mutable_target = assign->getOpcode() == BO_Assign && assign->getRHS() == node && pointer_to_mutable(assign->getLHS()->getType());
            }
            if (const auto *outer = parents[0].get<CallExpr>()) {
                const FunctionDecl *target = outer->getDirectCallee();
                for (unsigned at = 0; target != nullptr && at < outer->getNumArgs() && at < target->getNumParams(); ++at) {
                    if (outer->getArg(at) == node) mutable_target = pointer_to_mutable(target->getParamDecl(at)->getType());
                }
            }
            if (const auto *back = parents[0].get<ReturnStmt>()) {
                const auto *fn = dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(back));
                mutable_target = fn != nullptr && pointer_to_mutable(fn->getReturnType());
            }
            if (mutable_target) add_ast_mark("const_result", call->getBeginLoc());
            return;
        }
    }

    // OC-0199: the argument of a ctype function or macro that is a char that
    // may be negative (a non-negative constant is fine).  `expr` is the whole
    // argument when its parent starts elsewhere.
    void note_ctype_argument(const Expr *expr) {
        SourceLocation begin = sm_.getSpellingLoc(expr->getBeginLoc());
        auto parents = context_.getParents(*expr);
        if (parents.size() == 1) {
            const auto *above = parents[0].get<Expr>();
            if (above != nullptr && sm_.getSpellingLoc(above->getBeginLoc()) == begin && !isa<CallExpr>(above)) return;
        }
        const Expr *bare = expr->IgnoreParens();
        if (const auto *promote = dyn_cast<ImplicitCastExpr>(bare)) {
            if (promote->getCastKind() == CK_IntegralCast) bare = promote->getSubExpr()->IgnoreParens();
        }
        if (!maybe_negative_char(bare->getType()) || bare->isValueDependent()) return;
        Expr::EvalResult value;
        if (bare->EvaluateAsInt(value, context_) && value.Val.getInt().isNonNegative()) return;
        add_ast_mark("ctype_char", sm_.getFileLoc(expr->getBeginLoc()));
    }

    // Batch 40 unit facts: thread_twice (a second join or detach of a thread
    // after an unconditional first one, with no new value in between) and
    // plain_timed_lock (mtx_timedlock of a mutex every mtx_init made plain).
    void finish_batch40() {
        for (const auto &later : thread_ops_) {
            for (const auto &first : thread_ops_) {
                if (first.first != later.first || first.second == later.second) continue;
                if (!sequenced_before(first.second, later.second) || !unconditional_below(first.second, later.second)) continue;
                bool renewed = false;
                for (const auto &write : thread_writes_) {
                    if (write.first == later.first && sequenced_before(first.second, write.second) && !sequenced_before(later.second, write.second)) renewed = true;
                }
                if (!renewed) {
                    add_ast_mark("thread_twice", later.second->getArg(0)->getBeginLoc());
                    break;
                }
            }
        }
        for (const auto &lock : timed_locks_) {
            auto found = mutex_kinds_.find(lock.first);
            if (found != mutex_kinds_.end() && found->second == 1) add_ast_mark("plain_timed_lock", lock.second->getBeginLoc());
        }
    }

    // OC-0033 (C): macro_prefix_clash at a macro name that agrees with an
    // earlier, different macro name in the significant characters (31 before
    // C99, 63 after).
    void note_macro_prefix(const Token &name) {
        const IdentifierInfo *ident = name.getIdentifierInfo();
        if (ident == nullptr || context_.getLangOpts().CPlusPlus || !user_file_loc(name.getLocation())) return;
        size_t limit = context_.getLangOpts().C99 ? 63 : 31;
        std::string word = ident->getName().str();
        if (word.size() <= limit) return;
        auto found = macro_prefixes_.emplace(word.substr(0, limit), word);
        if (!found.second && found.first->second != word) add_ast_mark("macro_prefix_clash", name.getLocation());
    }

    // A call of fopen or freopen whose mode is a literal without + w a (read only).
    static bool read_only_open(const Expr *expr, const FunctionDecl *callee, const CallExpr *call) {
        if (callee == nullptr || call == nullptr || call->getNumArgs() < 2) return false;
        llvm::StringRef name = callee->getName();
        if (name != "fopen" && name != "freopen") return false;
        const auto *mode = dyn_cast<StringLiteral>(call->getArg(1)->IgnoreParenImpCasts());
        if (mode == nullptr || !mode->isOrdinary()) return false;
        llvm::StringRef text = mode->getString();
        (void)expr;
        return text.starts_with("r") && !text.contains('+');
    }

    // Batch 41 statement facts: continue_outside_for (C++), param_reference_return,
    // const_member_handle, and the stream and realloc facts for finish_batch41.
    void note_batch41(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        if (const auto *skip = dyn_cast<ContinueStmt>(stmt)) {
            if (!lang.CPlusPlus) return;
            const Stmt *loop = enclosing_loop(skip);
            if (loop != nullptr && (isa<WhileStmt>(loop) || isa<DoStmt>(loop))) add_ast_mark("continue_outside_for", skip->getBeginLoc());
            return;
        }
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) {
            if (!lang.CPlusPlus || back->getRetValue() == nullptr) return;
            const auto *fn = dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(back));
            if (fn == nullptr || fn->isDependentContext()) return;
            QualType result = fn->getReturnType();
            if (result->isReferenceType() || result->isPointerType()) {
                if (returns_reference_param(back->getRetValue(), result->isPointerType())) add_ast_mark("param_reference_return", back->getRetValue()->getBeginLoc());
            }
            const auto *method = dyn_cast<CXXMethodDecl>(fn);
            bool handle = (result->isPointerType() && !result->getPointeeType().isConstQualified()) ||
                          (result->isLValueReferenceType() && !result.getNonReferenceType().isConstQualified());
            if (method != nullptr && method->isConst() && handle && member_data(back->getRetValue(), result->isPointerType())) {
                add_ast_mark("const_member_handle", back->getRetValue()->getBeginLoc());
            }
            return;
        }
        if (const auto *var = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : var->decls()) {
                const auto *local = dyn_cast<VarDecl>(one);
                if (local == nullptr || !local->hasLocalStorage() || local->getInit() == nullptr) continue;
                note_stream_value(local, local->getInit());
                if (is_aligned_alloc(local->getInit())) aligned_writes_.push_back({local, var});
            }
            return;
        }
        if (const auto *assign = dyn_cast<BinaryOperator>(stmt)) {
            if (assign->getOpcode() != BO_Assign) return;
            const ValueDecl *target = named_variable(assign->getLHS(), false);
            if (target == nullptr) return;
            note_stream_value(target, assign->getRHS());
            note_aligned_value(target, assign->getRHS());
            if (!is_aligned_alloc(assign->getRHS())) aligned_writes_.push_back({target, nullptr});
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            const ValueDecl *target = named_variable(unary, true);
            if (target != nullptr) stream_modes_[target] = 2;
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        const FunctionDecl *callee = call != nullptr ? library_callee(call) : nullptr;
        if (callee == nullptr) return;
        llvm::StringRef name = callee->getName();
        int stream_arg = -1;
        if (name == "fputs" || name == "fputc" || name == "putc" || name == "fputws" || name == "fputwc" || name == "putwc") stream_arg = 1;
        if (name == "fprintf" || name == "vfprintf" || name == "fwprintf" || name == "vfwprintf") stream_arg = 0;
        if (name == "fwrite") stream_arg = 3;
        if (stream_arg >= 0 && static_cast<unsigned>(stream_arg) < call->getNumArgs()) {
            const ValueDecl *stream = named_variable(call->getArg(static_cast<unsigned>(stream_arg)), false);
            if (stream != nullptr) stream_puts_.push_back({stream, call->getArg(static_cast<unsigned>(stream_arg))});
        }
        if (name == "realloc" && call->getNumArgs() == 2) {
            const ValueDecl *pointer = named_variable(call->getArg(0), false);
            if (pointer != nullptr) reallocs_.push_back({pointer, call});
        }
    }

    // The innermost loop around `stmt` in its function (null at the function).
    const Stmt *enclosing_loop(const Stmt *stmt) const {
        const Stmt *node = stmt;
        for (int step = 0; step < 256; ++step) {
            auto parents = context_.getParents(*node);
            if (parents.empty()) return nullptr;
            const Stmt *above = parents[0].get<Stmt>();
            if (above == nullptr) return nullptr;
            if (isa<WhileStmt>(above) || isa<DoStmt>(above) || isa<ForStmt>(above) || isa<CXXForRangeStmt>(above)) return above;
            if (isa<LambdaExpr>(above)) return nullptr;
            node = above;
        }
        return nullptr;
    }

    // A returned parameter that a temporary may bind to: a const lvalue or an
    // rvalue reference parameter (or its address), also through ?:.
    bool returns_reference_param(const Expr *value, bool pointer) const {
        const Expr *bare = value->IgnoreParenImpCasts();
        if (const auto *choice = dyn_cast<ConditionalOperator>(bare)) {
            return returns_reference_param(choice->getTrueExpr(), pointer) || returns_reference_param(choice->getFalseExpr(), pointer);
        }
        if (pointer) {
            const auto *address = dyn_cast<UnaryOperator>(bare);
            if (address == nullptr || address->getOpcode() != UO_AddrOf) return false;
            bare = address->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *ref = dyn_cast<DeclRefExpr>(bare);
        const auto *param = ref != nullptr ? dyn_cast<ParmVarDecl>(ref->getDecl()) : nullptr;
        if (param == nullptr) return false;
        QualType type = param->getType();
        return type->isRValueReferenceType() || (type->isLValueReferenceType() && type.getNonReferenceType().isConstQualified());
    }

    // A non-static, non-mutable data member of *this (or its address, or for a
    // pointer result the member's own pointer value).
    static bool member_data(const Expr *value, bool pointer) {
        const Expr *bare = value->IgnoreParenImpCasts();
        if (const auto *address = dyn_cast<UnaryOperator>(bare)) {
            if (address->getOpcode() != UO_AddrOf || !pointer) return false;
            bare = address->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *member = dyn_cast<MemberExpr>(bare);
        if (member == nullptr || !isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts())) return false;
        const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
        return field != nullptr && !field->isMutable();
    }

    void note_stream_value(const ValueDecl *var, const Expr *value) {
        if (!file_pointer(var->getType())) return;
        const auto *call = dyn_cast<CallExpr>(value->IgnoreParenImpCasts());
        bool only_read = call != nullptr && read_only_open(value, library_callee(call), call);
        int &mode = stream_modes_[var];
        mode = std::max(mode, only_read ? 1 : 2);
    }

    bool is_aligned_alloc(const Expr *value) const {
        const auto *call = dyn_cast<CallExpr>(value->IgnoreParenImpCasts());
        const FunctionDecl *callee = call != nullptr ? library_callee(call) : nullptr;
        return callee != nullptr && callee->getName() == "aligned_alloc";
    }

    void note_aligned_value(const ValueDecl *var, const Expr *value) {
        if (is_aligned_alloc(value)) aligned_writes_.push_back({var, value->IgnoreParenImpCasts()});
    }

    // Batch 41 unit facts: read_only_write (a write to a stream variable that
    // only ever holds read-only fopen results) and aligned_realloc (realloc of a
    // pointer whose last value, unconditionally before it, came from
    // aligned_alloc).
    void finish_batch41() {
        for (const auto &put : stream_puts_) {
            auto found = stream_modes_.find(put.first);
            const auto *local = dyn_cast<VarDecl>(put.first);
            if (found != stream_modes_.end() && found->second == 1 && local != nullptr && local->hasLocalStorage() && !isa<ParmVarDecl>(local)) add_ast_mark("read_only_write", put.second->getBeginLoc());
        }
        for (const auto &grow : reallocs_) {
            for (const auto &write : aligned_writes_) {
                if (write.first != grow.first || write.second == nullptr) continue;
                if (!sequenced_before(write.second, grow.second) || !unconditional_below(write.second, grow.second)) continue;
                bool replaced = false;
                for (const auto &other : thread_writes_) {
                    if (other.first == grow.first && sequenced_before(write.second, other.second) && sequenced_before(other.second, grow.second)) replaced = true;
                }
                if (!replaced) {
                    add_ast_mark("aligned_realloc", grow.second->getArg(0)->getBeginLoc());
                    break;
                }
            }
        }
    }

    // Batch 42 declaration facts: external_prefix_clash (C: an external name
    // that agrees with an earlier different one in the significant characters,
    // 31 or 6 case-insensitive before C99), uninitialised_local (a local
    // object without an initializer), specialization_elsewhere (C++: an
    // explicit or partial specialization of a user template in a file without
    // the primary template).
    void note_batch42_decl(const Decl *decl) {
        const LangOptions &lang = context_.getLangOpts();
        if (decl->isImplicit() || !user_location(sm_, decl->getLocation())) return;
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (!lang.CPlusPlus && named != nullptr && named->getIdentifier() != nullptr && (isa<VarDecl>(decl) || isa<FunctionDecl>(decl)) &&
            decl->getCanonicalDecl() == decl && named->hasExternalFormalLinkage() && !decl->getLocation().isMacroID()) {
            size_t limit = lang.C99 ? 31 : 6;
            std::string word = named->getName().str();
            if (word.size() > limit) {
                std::string key = word.substr(0, limit);
                if (!lang.C99) key = llvm::StringRef(key).lower();
                auto found = external_prefixes_.emplace(key, word);
                if (!found.second && found.first->second != word) add_ast_mark("external_prefix_clash", decl->getLocation());
            }
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            bool plain = var->hasLocalStorage() && !isa<ParmVarDecl>(var) && !var->isExceptionVariable() && var->getInit() == nullptr &&
                         !var->getType()->isDependentType() && !var->getDeclContext()->isDependentContext() && !isa<DecompositionDecl>(var) &&
                         !var->getLocation().isMacroID();
            if (plain) {
                add_ast_mark("uninitialised_local", var->getLocation());
                note_init_fix(var);
            }
        }
        if (!lang.CPlusPlus) return;
        const NamedDecl *primary = nullptr;
        std::vector<const Decl *> versions;
        const TemplateArgumentList *arguments = nullptr;
        if (const auto *spec = dyn_cast<ClassTemplateSpecializationDecl>(decl)) {
            if (spec->getSpecializationKind() == TSK_ExplicitSpecialization) {
                primary = spec->getSpecializedTemplate();
                arguments = &spec->getTemplateArgs();
                for (const Decl *one : spec->redecls()) versions.push_back(one);
            }
        } else if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (fn->getTemplateSpecializationKind() == TSK_ExplicitSpecialization && fn->getPrimaryTemplate() != nullptr) {
                primary = fn->getPrimaryTemplate();
                arguments = fn->getTemplateSpecializationArgs();
                for (const Decl *one : fn->redecls()) versions.push_back(one);
            }
        }
        if (primary == nullptr) return;
        SourceLocation home = sm_.getExpansionLoc(primary->getCanonicalDecl()->getLocation());
        if (home.isInvalid() || sm_.isInSystemHeader(home)) return;
        // The file of the primary template, or of a class or enum the
        // specialisation is for: every user of the specialisation sees it.
        std::set<FileID> primary_files;
        for (const Decl *one : primary->redecls()) primary_files.insert(sm_.getFileID(sm_.getExpansionLoc(one->getLocation())));
        for (unsigned at = 0; arguments != nullptr && at < arguments->size(); ++at) {
            const TemplateArgument &argument = arguments->get(at);
            if (argument.getKind() != TemplateArgument::Type) continue;
            const TagDecl *tag = argument.getAsType()->getAsTagDecl();
            for (const Decl *one = tag; tag != nullptr && one != nullptr; one = nullptr) {
                for (const Decl *version : tag->redecls()) primary_files.insert(sm_.getFileID(sm_.getExpansionLoc(version->getLocation())));
            }
        }
        bool together = false;
        for (const Decl *one : versions) {
            if (primary_files.count(sm_.getFileID(sm_.getExpansionLoc(one->getLocation()))) > 0) together = true;
        }
        if (!together) add_ast_mark("specialization_elsewhere", decl->getLocation());
    }

    // Is `call` a statement of its own (its value dropped or cast to void)?
    bool statement_call(const Stmt *call) const {
        const Stmt *node = call;
        for (int step = 0; step < 8; ++step) {
            auto parents = context_.getParents(*node);
            if (parents.size() != 1) return false;
            const Stmt *above = parents[0].get<Stmt>();
            if (above == nullptr) return false;
            if (isa<CompoundStmt>(above)) return true;
            if (!isa<ImplicitCastExpr>(above) && !isa<CStyleCastExpr>(above) && !isa<ParenExpr>(above)) return false;
            node = above;
        }
        return false;
    }

    // Batch 42 statement facts: the mutex calls, returns and calls of user functions.
    void note_batch42(const Stmt *stmt) {
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) {
            returns_.push_back(back);
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const FunctionDecl *direct = call->getDirectCallee();
        const FunctionDecl *body = direct != nullptr ? direct->getDefinition() : nullptr;
        if (body != nullptr && user_location(sm_, body->getLocation())) user_calls_.push_back({body, call});
        const FunctionDecl *callee = library_callee(call);
        if (callee == nullptr || call->getNumArgs() < 1) return;
        llvm::StringRef name = callee->getName();
        int kind = 0;
        if (name == "mtx_lock" || name == "pthread_mutex_lock") kind = 1;
        if (name == "mtx_unlock" || name == "pthread_mutex_unlock") kind = 2;
        if (name == "mtx_destroy" || name == "pthread_mutex_destroy") kind = 3;
        if (name == "mtx_init" && call->getNumArgs() == 2 && mentions_recursive(call->getArg(1))) {
            if (const ValueDecl *var = named_variable(call->getArg(0), true)) recursive_mutexes_.insert(var);
        }
        if (kind == 0) return;
        MutexOp op;
        op.kind = kind;
        op.stmt = call;
        op.c11 = name.starts_with("mtx_");
        const ValueDecl *addressed = named_variable(call->getArg(0), true);
        op.key = addressed != nullptr ? std::make_pair(addressed, true) : std::make_pair(named_variable(call->getArg(0), false), false);
        if (op.key.first == nullptr) return;
        mutex_ops_.push_back(op);
        if (kind == 1 && addressed != nullptr) {
            const auto *var = dyn_cast<VarDecl>(addressed);
            const auto *fn = dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(call));
            if (var != nullptr && var->hasGlobalStorage() && fn != nullptr) function_locks_[fn->getCanonicalDecl()].insert(addressed);
        }
    }

    static bool mentions_recursive(const Expr *type) {
        std::vector<const Stmt *> work = {type};
        while (!work.empty()) {
            const Stmt *node = work.back();
            work.pop_back();
            if (node == nullptr) continue;
            if (const auto *ref = dyn_cast<DeclRefExpr>(node)) {
                if (ref->getDecl()->getName() == "mtx_recursive") return true;
            }
            for (const Stmt *child : node->children()) work.push_back(child);
        }
        return false;
    }

    // Is there an unlock of `key` sequenced after `first` and before `second`?
    bool unlocked_between(const std::pair<const ValueDecl *, bool> &key, const Stmt *first, const Stmt *second) const {
        for (const MutexOp &op : mutex_ops_) {
            if (op.kind == 2 && op.key == key && sequenced_before(first, op.stmt) && sequenced_before(op.stmt, second)) return true;
        }
        return false;
    }

    // Batch 42 unit facts: destroy_locked (OC-0404), return_locked (OC-0222,
    // only in functions that also unlock the mutex) and lock_twice (OC-0224:
    // C11 mutexes, not initialized recursive; a second lock, or a call of a
    // function of the unit that locks the same global mutex).
    void finish_batch42() {
        for (const MutexOp &lock : mutex_ops_) {
            if (lock.kind != 1 || !statement_call(lock.stmt)) continue;
            const Decl *home = enclosing_function_decl(lock.stmt);
            for (const MutexOp &later : mutex_ops_) {
                if (later.key != lock.key || later.stmt == lock.stmt) continue;
                bool ordered = sequenced_before(lock.stmt, later.stmt) && unconditional_below(lock.stmt, later.stmt) && !unlocked_between(lock.key, lock.stmt, later.stmt);
                if (!ordered) continue;
                if (later.kind == 3) add_ast_mark("destroy_locked", later.stmt->getBeginLoc());
                bool recursive = recursive_mutexes_.count(lock.key.first) > 0;
                if (later.kind == 1 && lock.c11 && later.c11 && !recursive) add_ast_mark("lock_twice", later.stmt->getBeginLoc());
            }
            bool unlocks_here = false;
            for (const MutexOp &op : mutex_ops_) {
                if (op.kind == 2 && op.key == lock.key && enclosing_function_decl(op.stmt) == home) unlocks_here = true;
            }
            for (const ReturnStmt *back : returns_) {
                if (unlocks_here && sequenced_before(lock.stmt, back) && unconditional_below(lock.stmt, back) && !unlocked_between(lock.key, lock.stmt, back)) {
                    add_ast_mark("return_locked", back->getBeginLoc());
                }
            }
            if (!lock.c11 || !lock.key.second || recursive_mutexes_.count(lock.key.first) > 0) continue;
            for (const auto &call : user_calls_) {
                auto found = function_locks_.find(call.first->getCanonicalDecl());
                if (found == function_locks_.end() || found->second.count(lock.key.first) == 0) continue;
                if (sequenced_before(lock.stmt, call.second) && unconditional_below(lock.stmt, call.second) && !unlocked_between(lock.key, lock.stmt, call.second)) {
                    add_ast_mark("lock_twice", call.second->getBeginLoc());
                }
            }
        }
    }

    // OC-0147: macro_param_bare at a use of a parameter in the body of a user
    // function-like macro that stands next to an operator without parentheses
    // (not after # or ##, not after an identifier or keyword, not `t *name`).
    void note_macro_params(const Token &name, const MacroInfo *info) {
        if (info == nullptr || !info->isFunctionLike() || !user_file_loc(name.getLocation())) return;
        llvm::ArrayRef<Token> body = info->tokens();
        if (body.size() < 2) return;
        auto is_param = [&](const Token &tok) {
            const IdentifierInfo *ident = tok.getIdentifierInfo();
            if (ident == nullptr || ident->getName() == "__VA_ARGS__") return false;
            for (const IdentifierInfo *param : info->params()) {
                if (param == ident) return true;
            }
            return false;
        };
        auto binds = [](const Token &tok) {
            return tok.isOneOf(tok::plus, tok::minus, tok::star, tok::slash, tok::percent, tok::lessless, tok::greatergreater,
                               tok::less, tok::greater, tok::lessequal, tok::greaterequal, tok::equalequal, tok::exclaimequal,
                               tok::amp, tok::caret, tok::pipe, tok::ampamp, tok::pipepipe, tok::question, tok::colon, tok::equal,
                               tok::plusequal, tok::minusequal, tok::starequal, tok::slashequal, tok::percentequal, tok::ampequal,
                               tok::pipeequal, tok::caretequal, tok::lesslessequal, tok::greatergreaterequal, tok::exclaim,
                               tok::tilde, tok::plusplus, tok::minusminus);
        };
        for (size_t at = 0; at < body.size(); ++at) {
            if (!is_param(body[at])) continue;
            const Token *before = at > 0 ? &body[at - 1] : nullptr;
            const Token *after = at + 1 < body.size() ? &body[at + 1] : nullptr;
            if (before != nullptr && (before->isOneOf(tok::hash, tok::hashhash) || before->getIdentifierInfo() != nullptr)) continue;
            if (after != nullptr && after->is(tok::hashhash)) continue;
            // `t *name`, `(t *)`, `t &`: a declarator or cast, the parameter is a type.
            const Token *next = at + 2 < body.size() ? &body[at + 2] : nullptr;
            if (after != nullptr && after->isOneOf(tok::star, tok::amp, tok::ampamp) &&
                (next == nullptr || next->getIdentifierInfo() != nullptr || next->isOneOf(tok::r_paren, tok::comma, tok::star, tok::amp))) continue;
            // The whole right side of an assignment or initializer, or the middle of ?:, binds as a whole.
            bool assigned = before != nullptr && before->isOneOf(tok::equal, tok::plusequal, tok::minusequal, tok::starequal, tok::slashequal,
                                                                 tok::percentequal, tok::ampequal, tok::pipeequal, tok::caretequal,
                                                                 tok::lesslessequal, tok::greatergreaterequal);
            if (assigned && (after == nullptr || after->isOneOf(tok::semi, tok::comma, tok::r_paren, tok::r_brace))) continue;
            if (before != nullptr && before->is(tok::question) && after != nullptr && after->is(tok::colon)) continue;
            // C++: angle brackets, references and initializer colons are ambiguous in a macro body.
            bool cxx = context_.getLangOpts().CPlusPlus;
            auto ambiguous = [&](const Token *tok) {
                return tok != nullptr && cxx && tok->isOneOf(tok::less, tok::greater, tok::amp, tok::ampamp, tok::star, tok::colon, tok::coloncolon);
            };
            bool ternary = false;
            for (size_t back = 0; back < at; ++back) ternary = ternary || body[back].is(tok::question);
            auto counts = [&](const Token *tok) {
                if (tok == nullptr || !binds(*tok) || ambiguous(tok)) return false;
                return !(tok->is(tok::colon) && !ternary);
            };
            bool bare = counts(before) || counts(after);
            if (bare) {
                add_spelled_mark("macro_param_bare", body[at].getLocation());
                break;
            }
        }
    }

    // Batch 43 statement facts: relaxed_order (OC-0211, C: an atomic operation
    // or fence with a constant order other than seq_cst) and the uses of
    // file-scope static objects (OC-0054).
    void note_batch43(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        if (const auto *atomic = dyn_cast<AtomicExpr>(stmt)) {
            bool invalid = false;
            const char *spelled = sm_.getCharacterData(sm_.getSpellingLoc(atomic->getBuiltinLoc()), &invalid);
            if (lang.CPlusPlus || invalid || spelled == nullptr || std::strncmp(spelled, "__c11_atomic", 12) != 0) return;
            if (atomic->getOp() == AtomicExpr::AO__c11_atomic_init) return;   // no order operand
            note_order(atomic->getOrder());
            if (atomic->getOp() == AtomicExpr::AO__c11_atomic_compare_exchange_strong || atomic->getOp() == AtomicExpr::AO__c11_atomic_compare_exchange_weak) {
                note_order(atomic->getOrderFail());
            }
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            unsigned builtin = call->getBuiltinCallee();
            if (!lang.CPlusPlus && (builtin == Builtin::BI__c11_atomic_thread_fence || builtin == Builtin::BI__c11_atomic_signal_fence) && call->getNumArgs() == 1) {
                note_order(call->getArg(0));
            }
            return;
        }
        if (const auto *address = dyn_cast<UnaryOperator>(stmt)) {
            if (address->getOpcode() != UO_AddrOf) return;
            const auto *ref = dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParenImpCasts());
            if (ref == nullptr) return;
            if (const auto *fn = dyn_cast<FunctionDecl>(ref->getDecl())) decayed_functions_.insert(fn->getCanonicalDecl());
            if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) static_escapes_.insert(var);
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        // A function named other than as the callee of a call can be stored as a pointer.
        if (const auto *named = ref != nullptr ? dyn_cast<FunctionDecl>(ref->getDecl()) : nullptr) {
            auto parents = context_.getParents(*ref);
            const auto *decay = parents.size() == 1 ? parents[0].get<ImplicitCastExpr>() : nullptr;
            bool callee = false;
            if (decay != nullptr) {
                auto above = context_.getParents(*decay);
                const auto *call = above.size() == 1 ? above[0].get<CallExpr>() : nullptr;
                callee = call != nullptr && call->getCallee() == decay;
            }
            if (!callee) decayed_functions_.insert(named->getCanonicalDecl());
            return;
        }
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasGlobalStorage() || !var->isFileVarDecl() || var->isExternallyVisible() || !sm_.isInMainFile(sm_.getExpansionLoc(var->getLocation()))) return;
        const Decl *home = enclosing_function_decl(ref);
        if (const auto *fn = dyn_cast_or_null<FunctionDecl>(home)) home = fn->getCanonicalDecl();
        static_users_[var->getCanonicalDecl()].insert(home);
        // An array passed on (decayed, not subscripted) lets its address escape.
        auto parents = context_.getParents(*ref);
        if (parents.size() == 1) {
            if (const auto *decay = parents[0].get<ImplicitCastExpr>()) {
                auto above = context_.getParents(*decay);
                bool subscript = above.size() == 1 && above[0].get<ArraySubscriptExpr>() != nullptr;
                if (decay->getCastKind() == CK_ArrayToPointerDecay && !subscript) static_escapes_.insert(var);
            }
        }
    }

    // Is this use only cast to void ((void)p, ARG_UNUSED)?
    bool voided(const Expr *use) const {
        const Expr *node = use;
        for (int step = 0; step < 6; ++step) {
            auto parents = context_.getParents(*node);
            if (parents.size() != 1) return false;
            const Expr *above = parents[0].get<Expr>();
            if (above == nullptr) return false;
            if (const auto *cast = dyn_cast<CStyleCastExpr>(above)) return cast->getCastKind() == CK_ToVoid;
            if (!isa<ParenExpr>(above) && !isa<ImplicitCastExpr>(above)) return false;
            node = above;
        }
        return false;
    }

    void note_order(const Expr *order) {
        if (order == nullptr || order->isValueDependent()) return;
        Expr::EvalResult value;
        if (!order->EvaluateAsInt(value, context_)) return;
        if (value.Val.getInt().getExtValue() != 5) add_ast_mark("relaxed_order", sm_.getFileLoc(order->getBeginLoc()));
    }

    // OC-0058: is this use of a pointer parameter provably read only (state
    // 0: the pointer variable, 1: the pointer value, 2: the object pointed to)?
    bool read_only_use(const Expr *expr, int state, int depth) const {
        if (depth > 16) return false;
        auto parents = context_.getParents(*expr);
        if (parents.size() != 1) return false;
        const Expr *above = parents[0].get<Expr>();
        if (above == nullptr) return state == 1 && parents[0].get<IfStmt>() != nullptr;
        if (isa<ParenExpr>(above)) return read_only_use(above, state, depth + 1);
        if (isa<UnaryExprOrTypeTraitExpr>(above)) return true;
        const auto *cast = dyn_cast<ImplicitCastExpr>(above);
        const auto *unary = dyn_cast<UnaryOperator>(above);
        const auto *binary = dyn_cast<BinaryOperator>(above);
        if (state == 0) {
            if (cast != nullptr && cast->getCastKind() == CK_LValueToRValue) return read_only_use(cast, 1, depth + 1);
            if (unary != nullptr && unary->isIncrementDecrementOp()) return true;
            if (binary != nullptr && binary->isAssignmentOp() && binary->getLHS()->IgnoreParens() == expr) return true;
            return false;
        }
        if (state == 1) {
            if (cast != nullptr) {
                if (cast->getCastKind() == CK_PointerToBoolean) return true;
                QualType target = cast->getType();
                if ((cast->getCastKind() == CK_NoOp || cast->getCastKind() == CK_BitCast) && target->isPointerType() && target->getPointeeType().isConstQualified()) return true;
                return false;
            }
            if (const auto *cstyle = dyn_cast<CStyleCastExpr>(above)) return cstyle->getCastKind() == CK_ToVoid;
            if (unary != nullptr) {
                if (unary->getOpcode() == UO_Deref) return read_only_use(unary, 2, depth + 1);
                return unary->getOpcode() == UO_LNot;
            }
            if (const auto *element = dyn_cast<ArraySubscriptExpr>(above)) {
                return element->getBase()->IgnoreParenImpCasts() == expr->IgnoreParenImpCasts() || element->getBase() == expr ? read_only_use(element, 2, depth + 1) : true;
            }
            if (const auto *member = dyn_cast<MemberExpr>(above)) return member->isArrow() && read_only_use(member, 2, depth + 1);
            if (binary != nullptr) {
                if (binary->isComparisonOp() || binary->isLogicalOp()) return true;
                if (binary->isAdditiveOp() && binary->getType()->isPointerType()) return read_only_use(binary, 1, depth + 1);
                return binary->isAdditiveOp() && binary->getType()->isIntegerType();
            }
            if (const auto *choice = dyn_cast<ConditionalOperator>(above)) {
                return choice->getCond()->IgnoreParenImpCasts() == expr->IgnoreParenImpCasts() || read_only_use(choice, 1, depth + 1);
            }
            if (const auto *call = dyn_cast<CallExpr>(above)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee == nullptr) return false;
                for (unsigned at = 0; at < call->getNumArgs() && at < callee->getNumParams(); ++at) {
                    if (call->getArg(at) == expr) {
                        QualType param = callee->getParamDecl(at)->getType();
                        return param->isPointerType() && param->getPointeeType().isConstQualified();
                    }
                }
                return false;
            }
            return false;
        }
        if (cast != nullptr) {
            if (cast->getCastKind() == CK_LValueToRValue) return true;
            if (cast->getCastKind() == CK_ArrayToPointerDecay) return read_only_use(cast, 1, depth + 1);
            return false;
        }
        if (const auto *member = dyn_cast<MemberExpr>(above)) return !member->isArrow() && read_only_use(member, 2, depth + 1);
        if (unary != nullptr && unary->getOpcode() == UO_AddrOf) return read_only_use(unary, 1, depth + 1);
        if (const auto *call = dyn_cast<CXXMemberCallExpr>(above)) {
            const CXXMethodDecl *method = call->getMethodDecl();
            return method != nullptr && method->isConst() && call->getImplicitObjectArgument() == expr;
        }
        return false;
    }

    // Batch 48 statement facts: unsigned_constant_wrap (OC-0093), enum_out_of_range
    // (OC-0261, C++: a cast of a constant to an enum that is not a value of
    // its enumerators; flag-like enums and enums without enumerators are
    // left out) and the fopen calls for read_write_same_file (OC-0174).
    void note_batch48(const Stmt *stmt) {
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            BinaryOperatorKind kind = binary->getOpcode();
            QualType type = binary->getType();
            if ((kind != BO_Add && kind != BO_Sub && kind != BO_Mul) || !type->isUnsignedIntegerType() || type->isBooleanType()) return;
            if (binary->isValueDependent() || binary->isTypeDependent()) return;
            Expr::EvalResult left;
            Expr::EvalResult right;
            if (!binary->getLHS()->EvaluateAsInt(left, context_) || !binary->getRHS()->EvaluateAsInt(right, context_)) return;
            if (!binary->getLHS()->isIntegerConstantExpr(context_) || !binary->getRHS()->isIntegerConstantExpr(context_)) return;
            unsigned width = static_cast<unsigned>(context_.getTypeSize(type));
            llvm::APInt one = left.Val.getInt().extOrTrunc(width);
            llvm::APInt two = right.Val.getInt().extOrTrunc(width);
            // -1 (0 - n) converted to unsigned is an idiom that is allowed.
            if (kind == BO_Sub && one.isZero()) return;
            bool overflow = false;
            if (kind == BO_Add) (void)one.uadd_ov(two, overflow);
            if (kind == BO_Sub) (void)one.usub_ov(two, overflow);
            if (kind == BO_Mul) (void)one.umul_ov(two, overflow);
            if (overflow) add_ast_mark("unsigned_constant_wrap", binary->getBeginLoc());
            return;
        }
        if (const auto *cast = dyn_cast<ExplicitCastExpr>(stmt)) {
            const auto *target = cast->getType()->getAs<EnumType>();
            if (!context_.getLangOpts().CPlusPlus || target == nullptr || cast->isValueDependent() || cast->getSubExpr()->getType()->isEnumeralType()) return;
            const EnumDecl *decl = target->getDecl()->getDefinition();
            Expr::EvalResult value;
            if (decl == nullptr || !cast->getSubExpr()->EvaluateAsInt(value, context_)) return;
            bool known = false;
            bool flags = true;
            int count = 0;
            for (const EnumConstantDecl *one : decl->enumerators()) {
                const llvm::APSInt &number = one->getInitVal();
                ++count;
                known = known || llvm::APSInt::isSameValue(number, value.Val.getInt());
                flags = flags && (number.isZero() || (!number.isNegative() && number.isPowerOf2()));
            }
            if (count > 0 && !known && !(flags && count > 2)) add_ast_mark("enum_out_of_range", cast->getBeginLoc());
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        const FunctionDecl *callee = call != nullptr ? library_callee(call) : nullptr;
        if (callee == nullptr || callee->getName() == "") return;
        llvm::StringRef name = callee->getName();
        const Decl *home = enclosing_function_decl(call);
        if (home == nullptr) return;
        if (name == "fclose" || name == "freopen") {
            file_events_.push_back({offset_of(call), 0, "", call, home});
            return;
        }
        if (name != "fopen" || call->getNumArgs() != 2) return;
        const auto *path = dyn_cast<StringLiteral>(call->getArg(0)->IgnoreParenImpCasts());
        const auto *mode = dyn_cast<StringLiteral>(call->getArg(1)->IgnoreParenImpCasts());
        if (path == nullptr || mode == nullptr || !path->isOrdinary() || !mode->isOrdinary()) return;
        llvm::StringRef text = mode->getString();
        if (text.empty() || text.contains('+')) return;
        int direction = text[0] == 'r' ? 1 : (text[0] == 'w' || text[0] == 'a') ? 2 : 0;
        if (direction > 0) file_events_.push_back({offset_of(call), direction, path->getString().str(), call, home});
    }

    // Batch 48 unit facts: read_write_same_file (a fopen of a literal name
    // for one direction after a fopen of the same name for the other, in one
    // function, with no fclose or freopen in between).
    std::map<std::string, std::vector<const NamedDecl *>> named_entities_;

    // Batch 50 (OC-0013): tags named in a type (other than at their own
    // declaration), and tag definitions of the main file whose type a typedef
    // of the same declaration names.
    std::map<const TagDecl *, int> tag_uses_;
    std::vector<const TagDecl *> typedef_tags_;

    // Batch 52 (OC-0012): types of the main file and the references to them.
    std::map<const Decl *, int> type_refs_;
    std::vector<const TypeDecl *> main_types_;

    void note_type_ref(const TypeDecl *type) {
        if (type != nullptr) ++type_refs_[type->getCanonicalDecl()];
    }

    void note_batch52_decl(const Decl *decl) {
        const auto *type = dyn_cast<TypeDecl>(decl);
        if (type == nullptr || decl->isImplicit() || type->getName().empty() || decl->getLocation().isMacroID()) return;
        if (!isa<TypedefNameDecl>(decl) && !isa<TagDecl>(decl)) return;
        if (const auto *tag = dyn_cast<TagDecl>(decl)) {
            if (!tag->isThisDeclarationADefinition()) return;
        }
        if (const auto *record = dyn_cast<CXXRecordDecl>(decl)) {
            if (record->isLambda() || record->isInjectedClassName() || record->getDescribedClassTemplate() != nullptr ||
                isa<ClassTemplateSpecializationDecl>(record) || record->getTemplateInstantiationPattern() != nullptr) return;
        }
        if (decl->isTemplated() || inside_instantiation(decl)) return;
        // members of a C++ class are found by templates through T::name
        if (isa<CXXRecordDecl>(decl->getDeclContext())) return;
        for (const Decl *other : decl->redecls()) {
            if (!sm_.isInMainFile(sm_.getExpansionLoc(other->getLocation()))) return;
        }
        main_types_.push_back(type);
    }

    void finish_batch52() {
        for (const TypeDecl *type : main_types_) {
            if (type_refs_.count(type->getCanonicalDecl()) == 0) add_ast_mark("unused_type", type->getLocation());
        }
    }

    // Batch 54 (OC-0235, C++): local variables of trivial type and the
    // references to them.
    std::map<const VarDecl *, int> var_refs_;
    std::map<const VarDecl *, const DeclRefExpr *> last_var_ref_;
    std::vector<const VarDecl *> single_use_candidates_;

    void note_var_ref(const VarDecl *var, const DeclRefExpr *ref) {
        ++var_refs_[var];
        last_var_ref_[var] = ref;
        if (moved_vars_.count(var) > 0 || context_.getLangOpts().CPlusPlus) var_ref_list_[var].push_back(ref);
    }

    // Batch 55 (OC-0379, C++): std::move of a local or parameter that is not
    // inside a condition or loop of its statement, and the uses after it.
    struct MoveSite {
        const VarDecl *var;
        const CallExpr *call;
        const Stmt *statement;   // the statement of the enclosing block that holds it
        const CompoundStmt *block;
    };
    std::vector<MoveSite> move_sites_;
    std::set<const VarDecl *> moved_vars_;
    std::map<const VarDecl *, std::vector<const DeclRefExpr *>> var_ref_list_;

    void note_batch55(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || !context_.getLangOpts().CPlusPlus || call->getNumArgs() != 1) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr || callee->getName() != "move" || !callee->isInStdNamespace()) return;
        if (call->isTypeDependent() || call->getBeginLoc().isMacroID() || !user_location(sm_, call->getBeginLoc())) return;
        const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(0)->IgnoreParenImpCasts());
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || var->getType()->isReferenceType() || var->getType().isConstQualified()) return;
        // up to the statement of a block; no branch or loop on the way
        const Stmt *child = call;
        while (true) {
            auto parents = context_.getParents(*child);
            if (parents.size() != 1) return;
            const Stmt *parent = parents[0].get<Stmt>();
            if (parent == nullptr) return;
            if (const auto *block = dyn_cast<CompoundStmt>(parent)) {
                move_sites_.push_back({var, call, child, block});
                moved_vars_.insert(var);
                return;
            }
            if (isa<IfStmt>(parent) || isa<ForStmt>(parent) || isa<WhileStmt>(parent) || isa<DoStmt>(parent) ||
                isa<CXXForRangeStmt>(parent) || isa<SwitchStmt>(parent) || isa<ConditionalOperator>(parent) ||
                isa<BinaryConditionalOperator>(parent) || isa<LambdaExpr>(parent) || isa<CXXTryStmt>(parent)) return;
            if (const auto *logic = dyn_cast<BinaryOperator>(parent)) {
                if (logic->isLogicalOp()) return;
            }
            child = parent;
        }
    }

    // The use that ends the moved-from state without reading it: a plain
    // assignment, a member call that resets (clear, reset, assign), or any
    // use of a smart pointer that is not a dereference.
    bool resets_moved(const DeclRefExpr *ref, const VarDecl *var) {
        bool smart = std_class(var->getType(), "unique_ptr") || std_class(var->getType(), "shared_ptr");
        const Stmt *child = ref;
        auto parents = context_.getParents(*child);
        while (parents.size() == 1 && (parents[0].get<ImplicitCastExpr>() != nullptr || parents[0].get<ParenExpr>() != nullptr)) {
            child = parents[0].get<Stmt>();
            parents = context_.getParents(*child);
        }
        if (parents.size() != 1) return true;
        if (const auto *assign = parents[0].get<BinaryOperator>()) return assign->getOpcode() == BO_Assign && assign->getLHS()->IgnoreParens() == child;
        if (const auto *op = parents[0].get<CXXOperatorCallExpr>()) {
            OverloadedOperatorKind kind = op->getOperator();
            if (kind == OO_Equal && op->getNumArgs() > 0 && op->getArg(0)->IgnoreParenImpCasts() == ref) return true;
            if (smart) return !(kind == OO_Star || kind == OO_Arrow);
            return false;
        }
        if (const auto *member = parents[0].get<MemberExpr>()) {
            llvm::StringRef name = member->getMemberDecl()->getIdentifier() != nullptr ? member->getMemberDecl()->getName() : "";
            if (name == "clear" || name == "reset" || name == "assign") return true;
            return smart && name != "get";
        }
        return smart;
    }

    void finish_batch55() {
        for (const MoveSite &site : move_sites_) {
            auto found = var_ref_list_.find(site.var);
            if (found == var_ref_list_.end()) continue;
            unsigned after = sm_.getFileOffset(sm_.getExpansionLoc(site.statement->getEndLoc()));
            unsigned block_end = sm_.getFileOffset(sm_.getExpansionLoc(site.block->getRBracLoc()));
            FileID file = sm_.getFileID(sm_.getExpansionLoc(site.statement->getEndLoc()));
            const DeclRefExpr *next = nullptr;
            unsigned next_offset = 0;
            for (const DeclRefExpr *ref : found->second) {
                SourceLocation at = sm_.getExpansionLoc(ref->getBeginLoc());
                if (sm_.getFileID(at) != file) continue;
                unsigned offset = sm_.getFileOffset(at);
                if (offset <= after || offset >= block_end) continue;
                if (next == nullptr || offset < next_offset) {
                    next = ref;
                    next_offset = offset;
                }
            }
            if (next != nullptr && !resets_moved(next, site.var)) add_ast_mark("use_after_move", next->getBeginLoc());
        }
    }

    // The reference is a plain read (an lvalue-to-rvalue conversion) or the
    // left side of a plain assignment; not an address, a reference binding
    // or an output argument.
    bool plain_access(const DeclRefExpr *ref) {
        const Stmt *child = ref;
        auto parents = context_.getParents(*child);
        while (parents.size() == 1 && parents[0].get<ParenExpr>() != nullptr) {
            child = parents[0].get<ParenExpr>();
            parents = context_.getParents(*child);
        }
        if (parents.size() != 1) return false;
        if (const auto *cast = parents[0].get<ImplicitCastExpr>()) return cast->getCastKind() == CK_LValueToRValue;
        if (const auto *assign = parents[0].get<BinaryOperator>()) return assign->getOpcode() == BO_Assign && assign->getLHS()->IgnoreParens() == ref;
        return false;
    }

    void note_batch54_decl(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || !context_.getLangOpts().CPlusPlus || isa<ParmVarDecl>(var) || isa<DecompositionDecl>(var) ||
            !var->isLocalVarDecl() || var->isStaticLocal() || var->hasExternalStorage() || var->isImplicit()) return;
        if (var->getLocation().isMacroID() || !user_location(sm_, var->getLocation()) || inside_instantiation(var)) return;
        if (var->hasAttr<UnusedAttr>() || var->getName().empty() || var->isCXXForRangeDecl()) return;
        QualType type = var->getType();
        if (type->isDependentType() || type.isVolatileQualified() || type->isReferenceType() || !type.isTrivialType(context_)) return;
        single_use_candidates_.push_back(var);
    }

    void finish_batch54() {
        for (const VarDecl *var : single_use_candidates_) {
            auto found = var_refs_.find(var);
            int refs = found == var_refs_.end() ? 0 : found->second;
            int uses = refs + (var->hasInit() ? 1 : 0);
            if (uses != 1) continue;
            if (refs == 1 && !plain_access(last_var_ref_[var])) continue;
            // a loop counter of a for statement, and code the preprocessor
            // skipped in the function (the other use may be there)
            const auto *fn = dyn_cast_or_null<FunctionDecl>(var->getParentFunctionOrMethod());
            if (fn == nullptr || fn->getBody() == nullptr || skips_inside(fn->getBody()->getSourceRange())) continue;
            bool loop_counter = false;
            for (const auto &parent : context_.getParents(*var)) {
                const auto *group = parent.get<DeclStmt>();
                if (group == nullptr) continue;
                for (const auto &outer : context_.getParents(*group)) {
                    const auto *loop = outer.get<ForStmt>();
                    loop_counter = loop_counter || (loop != nullptr && loop->getInit() == group);
                }
            }
            if (!loop_counter) add_ast_mark("single_use_variable", var->getLocation());
        }
    }

    // Batch 56 (OC-0275): a non-const, non-virtual member function whose body
    // only reads the object. Any use of `this` other than reading a member,
    // calling a const member or a static one ends the check (not reported).
    bool reads_object_only(const Stmt *stmt) {
        if (stmt == nullptr) return true;
        if (isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return false;
        if (const auto *self = dyn_cast<CXXThisExpr>(stmt)) {
            if (!this_use_reads(self)) return false;
            reads_this_ = true;
        }
        for (const Stmt *child : stmt->children()) {
            if (!reads_object_only(child)) return false;
        }
        return true;
    }

    bool reads_this_ = false;

    static bool const_method(const Decl *decl) {
        const auto *method = dyn_cast_or_null<CXXMethodDecl>(decl);
        return method != nullptr && (method->isStatic() || method->isConst());
    }

    // `this` (explicit or implicit) used to read a member or call a const one.
    bool this_use_reads(const CXXThisExpr *self) {
        const Stmt *child = self;
        auto parents = context_.getParents(*child);
        if (parents.size() != 1) return false;
        const auto *member = parents[0].get<MemberExpr>();
        if (member == nullptr || member->getBase()->IgnoreParenImpCasts() != self) return false;
        if (!isa<FieldDecl>(member->getMemberDecl())) {
            const auto *call = context_.getParents(*member).size() == 1 ? context_.getParents(*member)[0].get<CXXMemberCallExpr>() : nullptr;
            return call != nullptr && const_method(member->getMemberDecl());
        }
        // a member that points to mutable data: writing through it changes
        // the state the object stands for, so the function is not judged
        QualType field_type = member->getType();
        const auto *field = cast<FieldDecl>(member->getMemberDecl());
        if (field->getType()->isReferenceType() && !field->getType()->getPointeeType().isConstQualified()) return false;
        if (field_type->isPointerType() && !field_type->getPointeeType().isConstQualified()) return false;
        child = member;
        while (true) {
            parents = context_.getParents(*child);
            if (parents.size() != 1) return false;
            if (const auto *cast = parents[0].get<ImplicitCastExpr>()) {
                if (cast->getCastKind() == CK_LValueToRValue) return true;
                // a const call on the member that hands out a handle to
                // mutable data (unique_ptr's operator-> and get()) lets the
                // function change what the object owns
                if (cast->getCastKind() == CK_NoOp && cast->getType().isConstQualified()) return !mutable_handle_call(cast);
                if (cast->getCastKind() != CK_ArrayToPointerDecay) return false;
                // a decayed array member: only reading an element
                child = cast;
                parents = context_.getParents(*child);
                if (parents.size() != 1) return false;
                const auto *index = parents[0].get<ArraySubscriptExpr>();
                if (index == nullptr || index->getBase()->IgnoreParenImpCasts() != member) return false;
                child = index;
                continue;
            }
            if (const auto *paren = parents[0].get<ParenExpr>()) {
                child = paren;
                continue;
            }
            if (const auto *next = parents[0].get<MemberExpr>()) {
                if (next->getBase()->IgnoreParens() != child || next->isArrow()) return false;
                if (!isa<FieldDecl>(next->getMemberDecl())) {
                    auto calls = context_.getParents(*next);
                    return calls.size() == 1 && calls[0].get<CXXMemberCallExpr>() != nullptr && const_method(next->getMemberDecl());
                }
                QualType nested = next->getMemberDecl()->getType();
                if ((nested->isPointerType() || nested->isReferenceType()) && !nested->getPointeeType().isConstQualified()) return false;
                child = next;
                continue;
            }
            if (const auto *op = parents[0].get<CXXOperatorCallExpr>()) {
                if (op->getOperator() == OO_Arrow || op->getOperator() == OO_Star) return false;
                return op->getNumArgs() > 0 && op->getArg(0)->IgnoreParens() == child && const_method(op->getCalleeDecl());
            }
            return false;
        }
    }

    // The object `object` (a member seen as const) is the object of a call
    // that returns a pointer or reference to non-const data: operator-> or
    // operator* of a smart pointer, get(), or such a const member function.
    bool mutable_handle_call(const Expr *object) {
        auto parents = context_.getParents(*object);
        if (parents.size() != 1) return false;
        const CallExpr *call = parents[0].get<CXXOperatorCallExpr>();
        const FunctionDecl *callee = nullptr;
        if (call != nullptr) {
            if (call->getNumArgs() == 0 || call->getArg(0)->IgnoreParens() != object) return false;
            callee = call->getDirectCallee();
        } else if (const auto *member = parents[0].get<MemberExpr>()) {
            if (member->getBase()->IgnoreParens() != object) return false;
            auto calls = context_.getParents(*member);
            const auto *member_call = calls.size() == 1 ? calls[0].get<CXXMemberCallExpr>() : nullptr;
            if (member_call == nullptr) return false;
            callee = member_call->getDirectCallee();
        }
        if (callee == nullptr) return false;
        QualType result = callee->getReturnType();
        return (result->isPointerType() || result->isReferenceType()) && !result->getPointeeType().isConstQualified() &&
               !result->getPointeeType()->isFunctionType();
    }

    // Two declarations of one method that differ only in const.
    static bool has_const_overload(const CXXMethodDecl *method) {
        const CXXRecordDecl *record = method->getParent();
        for (const Decl *member : record->decls()) {
            const auto *other = dyn_cast<CXXMethodDecl>(member);
            if (const auto *tmpl = dyn_cast<FunctionTemplateDecl>(member)) other = dyn_cast<CXXMethodDecl>(tmpl->getTemplatedDecl());
            if (other == nullptr || other == method || !other->isConst() || other->getDeclName() != method->getDeclName()) continue;
            if (other->getNumParams() == method->getNumParams()) return true;
        }
        return false;
    }

    // Batch 57: persistent side effects in initializer lists (OC-0094) and
    // in the right operand of && and || (OC-0098).
    //
    // A library function without a visible body that only reads its
    // arguments, beyond those glibc marks pure or const.
    static bool library_pure(llvm::StringRef name) {
        static const std::set<std::string> names = {
            "strlen", "strnlen", "strcmp", "strncmp", "strcasecmp", "strncasecmp", "strcoll", "memcmp", "strchr", "strrchr",
            "strstr", "strspn", "strcspn", "strpbrk", "memchr", "wcslen", "wcscmp", "wcsncmp", "wcschr", "wcsrchr", "wcsstr",
            "isalnum", "isalpha", "isblank", "iscntrl", "isdigit", "isgraph", "islower", "isprint", "ispunct", "isspace",
            "isupper", "isxdigit", "tolower", "toupper", "iswalnum", "iswalpha", "iswdigit", "iswspace", "iswupper", "iswlower",
            "abs", "labs", "llabs", "fabs", "fabsf", "fabsl", "sqrt", "sqrtf", "sqrtl", "pow", "powf", "powl", "exp", "expf",
            "log", "logf", "log10", "log2", "sin", "sinf", "cos", "cosf", "tan", "tanf", "atan", "atan2", "atan2f", "asin",
            "acos", "floor", "floorf", "ceil", "ceilf", "round", "roundf", "trunc", "truncf", "fmod", "fmodf", "fmin", "fmax",
            "fminf", "fmaxf", "hypot", "hypotf", "lround", "lrint", "nearbyint", "copysign", "frexp", "ldexp", "modf",
            "getenv", "secure_getenv", "access", "isatty", "sysconf", "getpid", "getppid", "getuid", "geteuid", "getgid", "getegid"};
        return names.count(name.str()) != 0;
    }

    // A function whose body is not in the unit: a const member function, or
    // an accessor without parameters that returns a reference or a pointer (a
    // singleton, a shared empty value: yaml-cpp's empty_scalar()).  Other
    // functions without a body count as effects unless library_pure knows
    // them.
    bool unseen_pure(const FunctionDecl *callee) const {
        const auto *method = dyn_cast<CXXMethodDecl>(callee);
        if (method != nullptr && method->isConst()) return true;
        QualType result = callee->getReturnType();
        return callee->getNumParams() == 0 && (method == nullptr || method->isStatic()) && (result->isReferenceType() || result->isPointerType());
    }

    // A function whose call has no persistent side effect: marked pure or
    // const, a known library reader, a const member function without a
    // visible body, or a visible body that writes only its own locals and
    // calls only such functions.
    bool pure_function(const FunctionDecl *callee, int depth) {
        if (callee == nullptr) return false;
        callee = callee->getCanonicalDecl();
        if (callee->hasAttr<PureAttr>() || callee->hasAttr<ConstAttr>()) return true;
        // a call that ends the program (assertion failures) leaves nothing behind
        if (callee->isNoReturn()) return true;
        if (unsigned builtin = callee->getBuiltinID()) {
            if (context_.BuiltinInfo.isPure(builtin) || context_.BuiltinInfo.isConst(builtin)) return true;
            llvm::StringRef base = callee->getName();
            base.consume_front("__builtin_");
            return library_pure(base) || base == "is_constant_evaluated" || base == "constant_p" || base == "expect" || base == "assume" ||
                   base == "addressof" || base == "launder";
        }
        if (callee->getIdentifier() != nullptr && library_pure(callee->getName()) && (callee->isExternC() || callee->isInStdNamespace() || !context_.getLangOpts().CPlusPlus)) return true;
        auto memo = pure_memo_.find(callee);
        if (memo != pure_memo_.end()) return memo->second;
        const FunctionDecl *definition = nullptr;
        bool has_body = callee->hasBody(definition) && definition != nullptr;
        const auto *method = dyn_cast<CXXMethodDecl>(callee);
        if (!has_body) return unseen_pure(callee);
        if (depth > 6) return true;  // too deep to judge: not reported
        pure_memo_[callee] = true;   // a recursive call does not decide
        // strict: no parameter of the callee counts as own (own_params_ only
        // ever holds parameters of the functions being judged by
        // pure_with_arguments, never of this callee's own definition unless
        // it is one of them, as in a recursion)
        bool pure = body_pure(definition->getBody(), definition, depth + 1);
        pure_memo_[callee] = pure;
        return pure;
    }

    // An lvalue that names an object of the function itself (a local or a
    // parameter that is no reference), so that writing it leaves no trace.
    // A type that holds its elements itself, so that an element of an own object
    // of it is own too: a built-in array, std::array, a string or a container
    // of the standard library (not a view or a smart pointer).
    static bool owning_storage(QualType type) {
        type = type.getNonReferenceType();
        if (type->isArrayType()) return true;
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        if (record == nullptr || !record->isInStdNamespace() || record->getIdentifier() == nullptr) return false;
        static const std::set<std::string> names = {"array", "basic_string", "vector", "deque", "map", "multimap", "unordered_map",
                                                    "unordered_multimap", "set", "multiset", "unordered_set", "unordered_multiset", "list",
                                                    "forward_list"};
        return names.count(record->getName().str()) != 0;
    }

    // A local reference of the function bound to an own object: `auto &chr =
    // low[idx]`, or the variable of `for (auto &chr : low)` over an own array or
    // container (its __begin comes from __range, which names `low`).
    static bool own_reference(const VarDecl *var, const FunctionDecl *owner, int depth) {
        if (depth > 4 || isa<ParmVarDecl>(var) || var->getParentFunctionOrMethod() != owner || var->getInit() == nullptr) return false;
        const Expr *init = var->getInit()->IgnoreParenImpCasts();
        if (!var->isCXXForRangeDecl()) return own_object(init, owner, depth + 1);
        const Expr *iter = nullptr;
        if (const auto *deref = dyn_cast<UnaryOperator>(init); deref != nullptr && deref->getOpcode() == UO_Deref) iter = deref->getSubExpr();
        if (const auto *star = dyn_cast<CXXOperatorCallExpr>(init); star != nullptr && star->getOperator() == OO_Star && star->getNumArgs() == 1) iter = star->getArg(0);
        const auto *iter_ref = iter == nullptr ? nullptr : dyn_cast<DeclRefExpr>(iter->IgnoreParenImpCasts());
        const auto *begin = iter_ref == nullptr ? nullptr : dyn_cast<VarDecl>(iter_ref->getDecl());
        if (begin == nullptr || begin->getInit() == nullptr) return false;
        const Expr *start = begin->getInit()->IgnoreParenImpCasts();
        if (const auto *member = dyn_cast<CXXMemberCallExpr>(start)) {
            start = member->getImplicitObjectArgument();
        } else if (const auto *free = dyn_cast<CallExpr>(start); free != nullptr && free->getNumArgs() == 1) {
            start = free->getArg(0);
        }
        const auto *range_ref = start == nullptr ? nullptr : dyn_cast<DeclRefExpr>(start->IgnoreParenImpCasts());
        const auto *range = range_ref == nullptr ? nullptr : dyn_cast<VarDecl>(range_ref->getDecl());
        if (range == nullptr || range->getInit() == nullptr || !owning_storage(range->getInit()->getType())) return false;
        return own_object(range->getInit(), owner, depth + 1);
    }

    // A mutable member of the object, named in a const member function.
    static bool cache_member(const Expr *expr, const FunctionDecl *owner) {
        const auto *member = dyn_cast<MemberExpr>(expr->IgnoreParenImpCasts());
        const auto *method = dyn_cast_or_null<CXXMethodDecl>(owner);
        const auto *field = member != nullptr ? dyn_cast<FieldDecl>(member->getMemberDecl()) : nullptr;
        return field != nullptr && field->isMutable() && method != nullptr && method->isConst() &&
               isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts());
    }

    static bool own_object(const Expr *target, const FunctionDecl *owner, int depth = 0) {
        // a member or an element of an own object is the object's own too
        target = target->IgnoreParenImpCasts();
        // std::move(x) and std::forward<T>(x) name x
        if (const auto *call = dyn_cast<CallExpr>(target); call != nullptr && call->getNumArgs() == 1 && call->getDirectCallee() != nullptr &&
            call->getDirectCallee()->getIdentifier() != nullptr && call->getDirectCallee()->isInStdNamespace() &&
            (call->getDirectCallee()->getName() == "move" || call->getDirectCallee()->getName() == "forward"))
            target = call->getArg(0)->IgnoreParenImpCasts();
        const auto *builder = dyn_cast_or_null<CXXConstructorDecl>(owner);
        for (int guard = 0; guard < 32; ++guard) {
            if (const auto *member = dyn_cast<MemberExpr>(target)) {
                // a cache in a mutable member, written by a const member function
                // (yaml-cpp's Node::size()): the object stays logically the same
                const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
                const auto *method = dyn_cast_or_null<CXXMethodDecl>(owner);
                if (field != nullptr && field->isMutable() && method != nullptr && method->isConst() &&
                    isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts()))
                    return true;
                if (member->isArrow() && builder == nullptr) return own_parameter(member->getBase(), owner);
                target = member->getBase()->IgnoreParenImpCasts();
            } else if (builder != nullptr && isa<CXXThisExpr>(target)) {
                // a constructor builds its own object, also what its members
                // point to
                return true;
            } else if (const auto *deref = dyn_cast<UnaryOperator>(target); builder != nullptr && deref != nullptr && deref->getOpcode() == UO_Deref) {
                target = deref->getSubExpr()->IgnoreParenImpCasts();
            } else if (const auto *op = dyn_cast<CXXOperatorCallExpr>(target);
                       op != nullptr && (op->getOperator() == OO_Star || op->getOperator() == OO_Arrow) && op->getNumArgs() > 0 &&
                       (builder != nullptr || cache_member(op->getArg(0), owner))) {
                // through a smart pointer: in a constructor, or held in a
                // mutable member of a const member function (a lazily built
                // cache, yaml-cpp's m_pMemory)
                target = op->getArg(0)->IgnoreParenImpCasts();
            } else if (const auto *deref = dyn_cast<UnaryOperator>(target);
                       deref != nullptr && deref->getOpcode() == UO_Deref && own_parameter(deref->getSubExpr(), owner)) {
                return true;
            } else if (const auto *shift = dyn_cast<CXXOperatorCallExpr>(target);
                       shift != nullptr && (shift->getOperator() == OO_LessLess || shift->getOperator() == OO_GreaterGreater) &&
                       shift->getNumArgs() > 0 && shift->getDirectCallee() != nullptr && in_std(shift->getDirectCallee()) && shift->isLValue()) {
                // `stream >> a >> b`: the stream again
                target = shift->getArg(0)->IgnoreParenImpCasts();
            } else if (const auto *element = dyn_cast<ArraySubscriptExpr>(target)) {
                const Expr *base = element->getBase()->IgnoreParenImpCasts();
                if (own_parameter(base, owner)) return true;
                if (!base->getType()->isArrayType()) return false;
                target = base;
            } else if (const auto *index = dyn_cast<CXXOperatorCallExpr>(target);
                       index != nullptr && index->getOperator() == OO_Subscript && index->getNumArgs() > 0 && owning_storage(index->getArg(0)->getType())) {
                // an element of an own string or container
                target = index->getArg(0)->IgnoreParenImpCasts();
            } else {
                break;
            }
        }
        const auto *ref = dyn_cast<DeclRefExpr>(target);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage()) return false;
        // a move constructor may leave its source empty
        if (builder != nullptr && builder->isMoveConstructor() && isa<ParmVarDecl>(var) && var->getType()->isRValueReferenceType())
            return var->getParentFunctionOrMethod() == owner;
        if (own_param_var(var) && var->getType()->isReferenceType()) return var->getParentFunctionOrMethod() == owner;
        if (var->getType()->isReferenceType()) return own_reference(var, owner, depth);
        return var->getParentFunctionOrMethod() == owner;
    }

    // While a body is judged for pure_with_arguments: the reference and
    // pointer parameters whose arguments the caller owns; what they refer to
    // counts as the function's own.
    static inline thread_local std::set<const ParmVarDecl *> own_params_;

    static bool own_param_var(const VarDecl *var) {
        const auto *param = dyn_cast<ParmVarDecl>(var);
        return param != nullptr && own_params_.count(param) != 0;
    }

    static bool own_parameter(const Expr *expr, const FunctionDecl *owner) {
        const auto *ref = dyn_cast<DeclRefExpr>(expr->IgnoreParenImpCasts());
        const auto *param = ref != nullptr ? dyn_cast<ParmVarDecl>(ref->getDecl()) : nullptr;
        return param != nullptr && param->getType()->isPointerType() && own_param_var(param) && param->getParentFunctionOrMethod() == owner;
    }

    // An argument the caller owns: a temporary, or (with an owner) an own
    // object of the caller, also behind &.
    static bool own_argument(const Expr *arg, const FunctionDecl *owner) {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (isa<MaterializeTemporaryExpr>(plain) || isa<CXXBindTemporaryExpr>(plain) || plain->isPRValue()) {
            const auto *address = dyn_cast<UnaryOperator>(plain);
            if (address == nullptr || address->getOpcode() != UO_AddrOf) return !plain->getType()->isPointerType();
        }
        if (owner == nullptr) return false;
        if (const auto *address = dyn_cast<UnaryOperator>(plain); address != nullptr && address->getOpcode() == UO_AddrOf)
            plain = address->getSubExpr()->IgnoreParenImpCasts();
        return own_object(plain, owner);
    }

    // A call of a function that writes nothing but what the arguments the
    // caller owns refer to (yaml-cpp's convert<T>::decode(node, rhs) into a
    // local).  `owner` is the calling function; null in a condition, where
    // only temporaries count as owned.
    bool pure_with_arguments(const CallExpr *call, const FunctionDecl *callee, const FunctionDecl *owner, int depth) {
        if (callee == nullptr) return false;
        const FunctionDecl *definition = nullptr;
        if (!callee->hasBody(definition) || definition == nullptr || depth > 6) return false;
        unsigned first = isa<CXXOperatorCallExpr>(call) && isa<CXXMethodDecl>(callee) ? 1 : 0;
        if (call->getNumArgs() - first > definition->getNumParams()) return false;  // variadic
        std::vector<const ParmVarDecl *> owned;
        unsigned mask = 0;
        for (unsigned idx = first; idx < call->getNumArgs(); ++idx) {
            unsigned param = idx - first;
            if (param >= 32 || !own_argument(call->getArg(idx), owner)) continue;
            owned.push_back(definition->getParamDecl(param));
            mask |= 1u << param;
        }
        if (owned.empty()) return false;
        auto key = std::make_pair(definition, mask);
        auto memo = param_memo_.find(key);
        if (memo != param_memo_.end()) return memo->second;
        param_memo_[key] = true;  // a recursive call does not decide
        std::vector<const ParmVarDecl *> added;
        for (const ParmVarDecl *param : owned) {
            if (own_params_.insert(param).second) added.push_back(param);
        }
        bool pure = body_pure(definition->getBody(), definition, depth + 1);
        for (const ParmVarDecl *param : added) own_params_.erase(param);
        param_memo_[key] = pure;
        return pure;
    }

    // A declaration of the standard library (std, also its inline and detail
    // namespaces, and libstdc++'s __gnu_cxx).
    static bool in_std(const Decl *decl) {
        for (const DeclContext *context = decl->getDeclContext(); context != nullptr; context = context->getParent()) {
            const auto *space = dyn_cast<NamespaceDecl>(context);
            if (space == nullptr || !space->getParent()->isTranslationUnit()) continue;
            return space->isStdNamespace() || space->getName() == "__gnu_cxx";
        }
        return false;
    }

    // Functions of the standard library that act outside the objects they are
    // given: the file system, the random state, signals, threads, the locale.
    static bool std_outside_effect(const FunctionDecl *callee) {
        if (callee->getIdentifier() == nullptr) return false;
        static const std::set<std::string> names = {
            "rand", "srand", "system", "setlocale", "signal", "raise", "atexit", "at_quick_exit", "set_terminate", "set_new_handler",
            "sleep_for", "sleep_until", "yield", "global"};
        // in std::filesystem only (std::copy and std::remove are algorithms)
        static const std::set<std::string> file_names = {
            "remove", "remove_all", "rename", "copy", "copy_file", "copy_symlink", "create_directory", "create_directories",
            "create_hard_link", "create_symlink", "create_directory_symlink", "resize_file", "permissions"};
        llvm::StringRef name = callee->getName();
        if (names.count(name.str()) != 0) return true;
        bool file_system = false;
        for (const DeclContext *context = callee->getDeclContext(); context != nullptr; context = context->getParent()) {
            const auto *space = dyn_cast<NamespaceDecl>(context);
            if (space != nullptr && space->getIdentifier() != nullptr && space->getName() == "filesystem") file_system = true;
        }
        if (!file_system) return false;
        if (file_names.count(name.str()) != 0) return true;
        // the setters: last_write_time(path, time), current_path(path)
        if (name == "last_write_time") return callee->getNumParams() >= 2 && !callee->getParamDecl(1)->getType()->isReferenceType();
        if (name == "current_path") {
            for (const ParmVarDecl *param : callee->parameters()) {
                const CXXRecordDecl *record = param->getType().getNonReferenceType()->getAsCXXRecordDecl();
                if (record != nullptr && record->getName() == "path") return true;
            }
        }
        return false;
    }

    // A member function of the standard library that changes its object: not
    // const, and not one of the accessors that only have a non-const overload
    // to hand out a mutable element or iterator (operator[], at, begin, find).
    static bool std_changes_object(const CXXMethodDecl *method) {
        if (method->isConst() || method->isStatic()) return false;
        if (method->isOverloadedOperator()) {
            // std::map's operator[] inserts a missing key, but mostly it reads
            // one checked before (`m.count(k) && m[k].ok`): taken as a read
            switch (method->getOverloadedOperator()) {
            case OO_Subscript: case OO_Star: case OO_Arrow: case OO_Call: case OO_EqualEqual: case OO_ExclaimEqual:
            case OO_Less: case OO_Greater: case OO_LessEqual: case OO_GreaterEqual: case OO_Spaceship: case OO_Exclaim:
            case OO_Plus: case OO_Minus: case OO_AmpAmp: case OO_PipePipe:
                return false;
            default:
                return true;
            }
        }
        if (method->getIdentifier() == nullptr) return !isa<CXXConversionDecl>(method);
        static const std::set<std::string> accessors = {
            "at", "front", "back", "begin", "end", "rbegin", "rend", "data", "find", "lower_bound", "upper_bound", "equal_range",
            "value", "top", "base"};
        return accessors.count(method->getName().str()) == 0;
    }

    // A value the call may change through a parameter: a non-const lvalue
    // reference or a pointer to non-const, or an rvalue reference bound to a
    // named object (std::move(x)).
    static bool written_argument(const Expr *arg, QualType param) {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (isa<MaterializeTemporaryExpr>(plain) || isa<CXXBindTemporaryExpr>(plain) || plain->isPRValue()) {
            if (!param->isPointerType()) return false;
        }
        if (param->isLValueReferenceType()) {
            // the std::error_code of a query only reports how the call went
            // (std::filesystem::exists(path, ec))
            const CXXRecordDecl *record = param->getPointeeType()->getAsCXXRecordDecl();
            if (record != nullptr && record->getIdentifier() != nullptr && record->getName() == "error_code") return false;
            return !param->getPointeeType().isConstQualified();
        }
        if (param->isRValueReferenceType()) return !plain->isPRValue() && !isa<MaterializeTemporaryExpr>(plain);
        if (param->isPointerType()) return !param->getPointeeType().isConstQualified() && !param->getPointeeType()->isFunctionType();
        return false;
    }

    // A call of the standard library judged by its contract, not by its body:
    // it changes only its object (a non-const member function) and what its
    // arguments refer to, apart from the functions of std_outside_effect.  The
    // first argument or object it changes that is not own to `owner` (null
    // owner: every named object counts, as in a condition), or null.
    static const Expr *std_call_effect(const CallExpr *call, const FunctionDecl *owner) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr) return nullptr;
        if (std_outside_effect(callee)) return call;
        auto foreign = [&](const Expr *target) {
            const Expr *plain = target->IgnoreParenImpCasts();
            if (isa<MaterializeTemporaryExpr>(plain) || isa<CXXBindTemporaryExpr>(plain) || plain->isPRValue()) return false;
            if (owner == nullptr) return true;
            return !own_object(plain, owner);
        };
        const auto *method = dyn_cast<CXXMethodDecl>(callee);
        unsigned first = 0;
        if (const auto *member_call = dyn_cast<CXXMemberCallExpr>(call)) {
            const Expr *object = member_call->getImplicitObjectArgument();
            // through a pointer (`keys->insert(key)`, also a smart pointer's
            // operator->) the object is the one pointed to, never a temporary
            bool pointed = object != nullptr && object->getType()->isPointerType();
            bool changed = pointed ? (owner == nullptr || !own_object(object->IgnoreParenImpCasts(), owner)) : (object != nullptr && foreign(object));
            if (method != nullptr && std_changes_object(method) && changed) return object;
        } else if (isa<CXXOperatorCallExpr>(call) && method != nullptr && !method->isStatic()) {
            // the object is the first argument
            if (call->getNumArgs() > 0 && std_changes_object(method) && foreign(call->getArg(0))) return call->getArg(0);
            first = 1;
        }
        for (unsigned idx = first; idx < call->getNumArgs(); ++idx) {
            unsigned param = idx - first;
            if (param >= callee->getNumParams()) break;
            const Expr *arg = call->getArg(idx);
            if (written_argument(arg, callee->getParamDecl(param)->getType()) && foreign(arg)) return arg;
        }
        return nullptr;
    }

    // The same for a constructor of the standard library: std::thread starts
    // a thread, the others change only what they are given.
    static const Expr *std_construct_effect(const CXXConstructExpr *make, const FunctionDecl *owner) {
        const CXXConstructorDecl *ctor = make->getConstructor();
        const CXXRecordDecl *record = ctor->getParent();
        if (record->getIdentifier() != nullptr && (record->getName() == "thread" || record->getName() == "jthread")) return make;
        for (unsigned idx = 0; idx < make->getNumArgs() && idx < ctor->getNumParams(); ++idx) {
            const Expr *arg = make->getArg(idx);
            if (!written_argument(arg, ctor->getParamDecl(idx)->getType())) continue;
            const Expr *plain = arg->IgnoreParenImpCasts();
            if (owner == nullptr || !own_object(plain, owner)) return arg;
        }
        return nullptr;
    }

    // __atomic_load_n or __c11_atomic_load of an object that is not volatile:
    // a read (the order operand is a constant).
    static bool atomic_plain_load(const AtomicExpr *atomic) {
        AtomicExpr::AtomicOp op = atomic->getOp();
        if (op != AtomicExpr::AO__atomic_load_n && op != AtomicExpr::AO__c11_atomic_load) return false;
        QualType pointer = atomic->getPtr()->getType();
        if (!pointer->isPointerType()) return false;
        QualType target = pointer->getPointeeType();
        if (target.isVolatileQualified()) return false;
        if (const auto *wrapped = target->getAs<AtomicType>()) return !wrapped->getValueType().isVolatileQualified();
        return true;
    }

    bool body_pure(const Stmt *stmt, const FunctionDecl *owner, int depth) { return body_effect(stmt, owner, depth) == nullptr; }

    // The first statement of a body that has a persistent side effect, or
    // null.
    const Stmt *body_effect(const Stmt *stmt, const FunctionDecl *owner, int depth) {
        if (stmt == nullptr) return nullptr;
        // an atomic operation (__atomic_exchange_n behind a library's atomic
        // macros) writes or orders memory others see; an atomic load of an
        // object that is not volatile only reads it (miniaudio's state queries)
        if (const auto *atomic = dyn_cast<AtomicExpr>(stmt); atomic != nullptr && atomic_plain_load(atomic)) {
            return body_effect(atomic->getPtr(), owner, depth);
        }
        if (isa<AsmStmt>(stmt) || isa<CXXDeleteExpr>(stmt) || isa<AtomicExpr>(stmt)) return stmt;
        // new alone changes no object: where the pointer goes is judged by
        // the assignment or call that takes it (a lazily built member in a
        // const function, yaml-cpp's EnsureNodeExists, is no effect)
        // throw modifies no object the caller sees (a check that throws on bad
        // input, like yaml-cpp's Node::Type()), and building the exception is
        // no effect either
        if (isa<CXXThrowExpr>(stmt)) return nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isAssignmentOp() && !own_object(binary->getLHS(), owner)) return stmt;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp() && !own_object(unary->getSubExpr(), owner)) return stmt;
        }
        if (const auto *cast = dyn_cast<ImplicitCastExpr>(stmt)) {
            if (cast->getCastKind() == CK_LValueToRValue && cast->getSubExpr()->getType().isVolatileQualified()) return stmt;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(call)) {
                if (op->isAssignmentOp() && op->getNumArgs() > 0 && !own_object(op->getArg(0), owner)) return stmt;
            }
            const FunctionDecl *callee = call->getDirectCallee();
            // a copy into an own object writes nothing that persists
            bool local_copy = false;
            if (callee != nullptr && callee->getIdentifier() != nullptr && call->getNumArgs() > 0) {
                llvm::StringRef name = callee->getName();
                name.consume_front("__builtin_");
                if (name == "memcpy" || name == "memmove" || name == "memset") {
                    const Expr *dest = call->getArg(0)->IgnoreParenImpCasts();
                    if (const auto *address = dyn_cast<UnaryOperator>(dest)) {
                        if (address->getOpcode() == UO_AddrOf) dest = address->getSubExpr();
                    }
                    local_copy = own_object(dest, owner);
                }
            }
            // a member function called on an own object changes only that
            // object
            if (const auto *member_call = dyn_cast<CXXMemberCallExpr>(call)) {
                const Expr *object = member_call->getImplicitObjectArgument();
                if (object != nullptr) {
                    const Expr *plain = object->IgnoreParenImpCasts();
                    if (isa<CXXThisExpr>(plain) ? isa_and_nonnull<CXXConstructorDecl>(owner) : own_object(plain, owner)) local_copy = true;
                }
            }
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(call)) {
                if (op->getNumArgs() > 0 && own_object(op->getArg(0), owner)) local_copy = true;
            }
            // calls through pointers or function objects inside a body are
            // not judged (taken as pure, so that nothing is reported)
            if (callee != nullptr && in_std(callee)) {
                if (std_call_effect(call, owner) != nullptr) return stmt;
            } else if (!local_copy && callee != nullptr && !pure_function(callee, depth) &&
                       !pure_with_arguments(call, callee, owner, depth)) {
                return stmt;
            }
        }
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (in_std(make->getConstructor())) {
                if (std_construct_effect(make, owner) != nullptr) return stmt;
            } else if (!make->getConstructor()->isTrivial() && !pure_function(make->getConstructor(), depth)) {
                return stmt;
            }
        }
        for (const Stmt *child : stmt->children()) {
            if (const Stmt *found = body_effect(child, owner, depth)) return found;
        }
        return nullptr;
    }

    // The first subexpression of `expr` with a persistent side effect: an
    // assignment, an increment or decrement, a read of a volatile object, a
    // throw, new or delete, or a call of a function that is not pure.  Null
    // when there is none (or Clang sees none).
    // A function of the project whose body is in another unit (phase 2 sees
    // it): declared outside system headers, no body here.
    bool unseen_project_function(const FunctionDecl *callee) const {
        const FunctionDecl *definition = nullptr;
        if (callee == nullptr || (callee->hasBody(definition) && definition != nullptr) || callee->getBuiltinID() != 0) return false;
        SourceLocation declared = sm_.getExpansionLoc(callee->getFirstDecl()->getLocation());
        return declared.isValid() && user_location(sm_, declared);
    }

    // A call that changes something its caller can see without knowing the
    // callee's body: a non-const member function of a named object, or an
    // argument passed for writing.
    static bool visible_call_change(const CallExpr *call, const FunctionDecl *callee) {
        unsigned first = 0;
        if (const auto *member_call = dyn_cast<CXXMemberCallExpr>(call)) {
            const auto *method = dyn_cast<CXXMethodDecl>(callee);
            const Expr *object = member_call->getImplicitObjectArgument();
            // the object is a temporary only when it is a class prvalue;
            // `this` and other pointers lead to a named object
            bool temporary = object != nullptr && !object->getType()->isPointerType() && object->IgnoreParenImpCasts()->isPRValue();
            if (method != nullptr && !method->isConst() && !method->isStatic() && object != nullptr && !temporary) return true;
        } else if (isa<CXXOperatorCallExpr>(call) && isa<CXXMethodDecl>(callee) && !cast<CXXMethodDecl>(callee)->isStatic()) {
            const auto *method = cast<CXXMethodDecl>(callee);
            if (!method->isConst() && call->getNumArgs() > 0 && !call->getArg(0)->IgnoreParenImpCasts()->isPRValue()) return true;  // a class object, never a pointer
            first = 1;
        }
        for (unsigned idx = first; idx < call->getNumArgs(); ++idx) {
            unsigned param = idx - first;
            if (param >= callee->getNumParams()) return callee->isVariadic();
            if (written_argument(call->getArg(idx), callee->getParamDecl(param)->getType())) return true;
        }
        return false;
    }

    // `logic`: the right operand of && or || (OC-0098).  A call of a project
    // function defined in another unit counts there only when it visibly
    // changes something; its body is judged with the facts of phase 2.
    const Expr *persistent_effect(const Expr *expr, bool logic = false) {
        if (expr == nullptr || expr->isValueDependent() || expr->isTypeDependent()) return nullptr;
        if (!expr->HasSideEffects(context_, true)) return nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
            if (binary->isAssignmentOp()) return binary;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(expr)) {
            if (unary->isIncrementDecrementOp()) return unary;
        }
        if (isa<CXXThrowExpr>(expr) || isa<CXXNewExpr>(expr) || isa<CXXDeleteExpr>(expr)) return expr;
        if (const auto *cast = dyn_cast<ImplicitCastExpr>(expr)) {
            if (cast->getCastKind() == CK_LValueToRValue && cast->getSubExpr()->getType().isVolatileQualified()) return expr;
        }
        if (const auto *call = dyn_cast<CallExpr>(expr)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(call)) {
                if (op->isAssignmentOp()) return expr;
            }
            if (callee != nullptr && in_std(callee)) {
                if (std_call_effect(call, nullptr) != nullptr) return expr;
            } else if (logic && unseen_project_function(callee)) {
                if (visible_call_change(call, callee)) return expr;
            } else if (!pure_function(callee, 0) && !pure_with_arguments(call, callee, nullptr, 0)) {
                return expr;
            }
        }
        if (isa<LambdaExpr>(expr) || isa<StmtExpr>(expr)) return nullptr;
        for (const Stmt *child : expr->children()) {
            const auto *sub = dyn_cast_or_null<Expr>(child);
            if (sub == nullptr) continue;
            if (const Expr *found = persistent_effect(sub, logic)) return found;
        }
        return nullptr;
    }

    void note_batch57(const Stmt *stmt) {
        if (!user_location(sm_, sm_.getExpansionLoc(stmt->getBeginLoc()))) return;
        if (const auto *logic = dyn_cast<BinaryOperator>(stmt)) {
            if (!logic->isLogicalOp()) return;
            if (const Expr *effect = persistent_effect(logic->getRHS(), true)) add_ast_mark("logic_side_effect", effect->getBeginLoc());
            return;
        }
        const auto *list = dyn_cast<InitListExpr>(stmt);
        if (list == nullptr || context_.getLangOpts().CPlusPlus) return;
        if (list->isSemanticForm() && list->getSyntacticForm() != nullptr) list = list->getSyntacticForm();
        if (!init_lists_seen_.insert(list).second) return;
        // nested lists belong to the outermost one
        for (const Stmt *child : list->children()) mark_nested_lists(child);
        for (const Expr *init : list->inits()) {
            if (const Expr *effect = persistent_effect(init)) {
                add_ast_mark("init_list_side_effect", effect->getBeginLoc());
                return;
            }
        }
    }

    void mark_nested_lists(const Stmt *stmt) {
        if (stmt == nullptr) return;
        if (const auto *inner = dyn_cast<InitListExpr>(stmt)) {
            init_lists_seen_.insert(inner);
            if (inner->getSyntacticForm() != nullptr) init_lists_seen_.insert(inner->getSyntacticForm());
            if (inner->getSemanticForm() != nullptr) init_lists_seen_.insert(inner->getSemanticForm());
        }
        for (const Stmt *child : stmt->children()) mark_nested_lists(child);
    }

    // Batch 58: predicates with persistent side effects (OC-0376) and
    // identifiers that are also macro names (OC-0034).
    //
    // Standard algorithms whose function arguments are predicates,
    // comparators or equalities (not for_each, generate or transform, which
    // are meant to have effects).
    static bool predicate_algorithm(llvm::StringRef name) {
        static const std::set<std::string> names = {
            "count_if", "find_if", "find_if_not", "all_of", "any_of", "none_of", "remove_if", "remove_copy_if", "replace_if",
            "replace_copy_if", "copy_if", "partition", "stable_partition", "partition_copy", "partition_point", "is_partitioned",
            "sort", "stable_sort", "partial_sort", "partial_sort_copy", "nth_element", "is_sorted", "is_sorted_until",
            "lower_bound", "upper_bound", "equal_range", "binary_search", "merge", "inplace_merge", "includes", "set_union",
            "set_intersection", "set_difference", "set_symmetric_difference", "min_element", "max_element", "minmax_element",
            "lexicographical_compare", "adjacent_find", "unique", "unique_copy", "equal", "mismatch", "search", "search_n",
            "find_first_of", "find_end", "is_permutation", "next_permutation", "prev_permutation", "make_heap", "push_heap",
            "pop_heap", "sort_heap", "is_heap", "is_heap_until", "erase_if"};
        return names.count(name.str()) != 0;
    }

    void note_batch58(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || !context_.getLangOpts().CPlusPlus) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr || !callee->isInStdNamespace() || !predicate_algorithm(callee->getName())) return;
        if (!user_location(sm_, sm_.getExpansionLoc(call->getBeginLoc()))) return;
        for (const Expr *arg : call->arguments()) {
            const Expr *plain = arg->IgnoreParenImpCasts();
            if (const auto *temp = dyn_cast<MaterializeTemporaryExpr>(plain)) plain = temp->getSubExpr()->IgnoreParenImpCasts();
            if (const auto *bind = dyn_cast<CXXBindTemporaryExpr>(plain)) plain = bind->getSubExpr()->IgnoreParenImpCasts();
            if (const auto *make = dyn_cast<CXXConstructExpr>(plain)) {
                if (make->getNumArgs() == 1) plain = make->getArg(0)->IgnoreParenImpCasts();
            }
            if (const auto *lambda = dyn_cast<LambdaExpr>(plain)) {
                const CXXMethodDecl *op = lambda->getCallOperator();
                if (op == nullptr || op->isDependentContext() || !op->hasBody()) continue;
                if (const Stmt *effect = body_effect(op->getBody(), op, 1)) add_ast_mark("predicate_side_effect", effect->getBeginLoc());
                continue;
            }
            const FunctionDecl *function = nullptr;
            if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) function = dyn_cast<FunctionDecl>(ref->getDecl());
            if (const auto *address = dyn_cast<UnaryOperator>(plain)) {
                if (address->getOpcode() == UO_AddrOf) {
                    if (const auto *ref = dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParenImpCasts())) function = dyn_cast<FunctionDecl>(ref->getDecl());
                }
            }
            if (function == nullptr) {
                // a function object of a user class with one call operator
                const CXXRecordDecl *record = plain->getType()->getAsCXXRecordDecl();
                if (record == nullptr || !record->hasDefinition() || !user_location(sm_, sm_.getExpansionLoc(record->getLocation()))) continue;
                const CXXMethodDecl *only = nullptr;
                int count = 0;
                for (const CXXMethodDecl *method : record->methods()) {
                    if (method->getOverloadedOperator() == OO_Call) {
                        only = method;
                        ++count;
                    }
                }
                if (count != 1) continue;
                function = only;
            }
            if (function == nullptr || !function->hasBody() || !user_location(sm_, sm_.getExpansionLoc(function->getLocation()))) continue;
            const FunctionDecl *definition = nullptr;
            function->hasBody(definition);
            if (definition != nullptr && body_effect(definition->getBody(), definition, 1) != nullptr) add_ast_mark("predicate_side_effect", arg->getBeginLoc());
        }
    }

    void note_macro_name(const Token &name, const MacroInfo *info) {
        const IdentifierInfo *ident = name.getIdentifierInfo();
        if (ident == nullptr || info == nullptr) return;
        // `#define name name` keeps the identifier on purpose
        if (info->getNumTokens() == 1 && info->getReplacementToken(0).getIdentifierInfo() == ident) return;
        if (ident->getName().starts_with("__")) return;
        if (sm_.isInSystemHeader(name.getLocation())) {
            system_macro_names_.insert(ident->getName().str());
        } else {
            macro_names_.insert(ident->getName().str());
        }
    }

    // A library macro that the library itself removes again (C++ <cmath>
    // undefines the <math.h> macros isnan, signbit ... to declare functions
    // of these names) is not a macro name of the unit for OC-0034.
    void note_macro_name_undef(const Token &name) {
        const IdentifierInfo *ident = name.getIdentifierInfo();
        if (ident != nullptr && sm_.isInSystemHeader(name.getLocation())) system_undefined_.insert(ident->getName().str());
    }

    bool unit_macro_name(const std::string &name) const {
        if (macro_names_.count(name) != 0) return true;
        return system_macro_names_.count(name) != 0 && system_undefined_.count(name) == 0;
    }

    void note_batch58_decl(const Decl *decl) {
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || decl->isImplicit() || !named->getDeclName().isIdentifier() || named->getName().empty()) return;
        if (!user_location(sm_, named->getLocation()) || named->getLocation().isMacroID()) return;
        if (inside_instantiation(decl)) return;
        if (const auto *record = dyn_cast<CXXRecordDecl>(decl)) {
            if (record->isInjectedClassName()) return;
        }
        if (isa<CXXConstructorDecl>(decl) || isa<CXXDestructorDecl>(decl)) return;
        if (!unit_macro_name(named->getName().str())) return;
        add_ast_mark("macro_name_reused", named->getLocation());
    }

    // Batch 59: well-formed for loops (OC-0101).
    //
    // The variable a statement writes by assignment, compound assignment,
    // increment or decrement, or null.
    static const VarDecl *written_var(const Stmt *stmt) {
        const Expr *target = nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isAssignmentOp()) target = binary->getLHS();
        } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
        }
        if (target == nullptr) return nullptr;
        const auto *ref = dyn_cast<DeclRefExpr>(target->IgnoreParenImpCasts());
        return ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
    }

    // The first write (assignment, increment, decrement) of `var` in `stmt`.
    static const Stmt *first_write(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr) return nullptr;
        if (isa<LambdaExpr>(stmt)) return nullptr;
        if (written_var(stmt) == var) return stmt;
        for (const Stmt *child : stmt->children()) {
            if (const Stmt *found = first_write(child, var)) return found;
        }
        return nullptr;
    }

    static bool uses_var(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr) return false;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (ref->getDecl() == var) return true;
        }
        for (const Stmt *child : stmt->children()) {
            if (uses_var(child, var)) return true;
        }
        return false;
    }

    static void cond_vars(const Stmt *stmt, std::vector<const VarDecl *> &out) {
        if (stmt == nullptr) return;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) out.push_back(var);
        }
        for (const Stmt *child : stmt->children()) cond_vars(child, out);
    }

    // The first clause or statement that breaks the well-formed shape of a
    // for loop, or an invalid location.
    SourceLocation for_break(const ForStmt *loop) {
        const Stmt *init = loop->getInit();
        const Expr *cond = loop->getCond();
        const Expr *step = loop->getInc();
        if (init == nullptr && cond == nullptr && step == nullptr) return {};
        const VarDecl *counter = nullptr;
        if (const auto *decls = dyn_cast_or_null<DeclStmt>(init)) {
            if (!decls->isSingleDecl()) {
                auto it = decls->decl_begin();
                ++it;
                return (*it)->getLocation();
            }
            counter = dyn_cast<VarDecl>(decls->getSingleDecl());
        } else if (const auto *expr = dyn_cast_or_null<Expr>(init)) {
            const Expr *plain = expr->IgnoreParenImpCasts();
            if (const auto *comma = dyn_cast<BinaryOperator>(plain)) {
                if (comma->getOpcode() == BO_Comma) return comma->getRHS()->getBeginLoc();
            }
            counter = written_var(plain);
            if (counter == nullptr) return {};  // not judged: the counter is unknown
        }
        if (counter == nullptr && step != nullptr) counter = written_var(step->IgnoreParenImpCasts());
        if (counter == nullptr) return {};
        QualType type = counter->getType();
        if (!type->isIntegerType() && !type->isPointerType()) return {};  // iterators and floats: other rules
        if (cond != nullptr) {
            if (const Expr *effect = persistent_effect(cond)) return effect->getBeginLoc();
            if (!uses_var(cond, counter)) return cond->getBeginLoc();
        }
        if (step != nullptr) {
            const Expr *plain = step->IgnoreParenImpCasts();
            if (const auto *comma = dyn_cast<BinaryOperator>(plain)) {
                if (comma->getOpcode() == BO_Comma) return comma->getRHS()->getBeginLoc();
            }
            bool fitting = false;
            const Expr *amount = nullptr;
            if (const auto *unary = dyn_cast<UnaryOperator>(plain)) fitting = unary->isIncrementDecrementOp() && written_var(unary) == counter;
            if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
                fitting = (binary->getOpcode() == BO_AddAssign || binary->getOpcode() == BO_SubAssign) && written_var(binary) == counter;
                amount = binary->getRHS();
            }
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(plain)) {
                (void)op;
                return {};
            }
            if (!fitting) return step->getBeginLoc();
            if (amount != nullptr && persistent_effect(amount) != nullptr) return amount->getBeginLoc();
            if (amount != nullptr) {
                std::vector<const VarDecl *> used;
                cond_vars(amount, used);
                for (const VarDecl *var : used) {
                    if (const Stmt *write = first_write(loop->getBody(), var)) return write->getBeginLoc();
                }
            }
        }
        if (const Stmt *write = first_write(loop->getBody(), counter)) return write->getBeginLoc();
        if (cond != nullptr) {
            std::vector<const VarDecl *> used;
            cond_vars(cond, used);
            for (const VarDecl *var : used) {
                if (var == counter || var->getType()->isBooleanType()) continue;
                if (const Stmt *write = first_write(loop->getBody(), var)) return write->getBeginLoc();
            }
        }
        return {};
    }

    void note_batch59(const Stmt *stmt) {
        const auto *loop = dyn_cast<ForStmt>(stmt);
        if (loop == nullptr || !user_location(sm_, sm_.getExpansionLoc(loop->getBeginLoc()))) return;
        if (loop->getCond() != nullptr && (loop->getCond()->isValueDependent() || loop->getCond()->isTypeDependent())) return;
        SourceLocation at = for_break(loop);
        if (at.isValid()) add_ast_mark("for_not_well_formed", at);
    }

    // Batch 60: copy and move constructors with effects (OC-0288) and
    // unqualified names that a dependent base declares (OC-0293).
    void note_batch60_decl(const Decl *decl) {
        if (const auto *make = dyn_cast<CXXConstructorDecl>(decl)) {
            if (!make->isCopyOrMoveConstructor() || !make->doesThisDeclarationHaveABody() || make->isDependentContext()) return;
            if (make->isDefaulted() || !user_location(sm_, sm_.getExpansionLoc(make->getLocation()))) return;
            if (const Stmt *effect = body_effect(make->getBody(), make, 1)) add_ast_mark("copy_ctor_effect", effect->getBeginLoc());
            return;
        }
        const auto *special = dyn_cast<ClassTemplateSpecializationDecl>(decl);
        if (special == nullptr || !special->hasDefinition()) return;
        if (special->getTemplateSpecializationKind() != TSK_ImplicitInstantiation &&
            special->getTemplateSpecializationKind() != TSK_ExplicitInstantiationDefinition) return;
        const CXXRecordDecl *pattern = special->getTemplateInstantiationPattern();
        if (pattern == nullptr || !pattern->hasDefinition() || !user_location(sm_, sm_.getExpansionLoc(pattern->getLocation()))) return;
        bool dependent = false;
        for (const CXXBaseSpecifier &base : pattern->bases()) dependent = dependent || base.getType()->isDependentType();
        if (!dependent) return;
        std::set<std::string> names;
        std::vector<const CXXRecordDecl *> todo;
        for (const CXXBaseSpecifier &base : special->bases()) {
            if (const CXXRecordDecl *record = base.getType()->getAsCXXRecordDecl()) todo.push_back(record);
        }
        for (size_t at = 0; at < todo.size() && at < 64; ++at) {
            const CXXRecordDecl *record = todo[at];
            if (!record->hasDefinition()) continue;
            for (const Decl *member : record->decls()) {
                const auto *named = dyn_cast<NamedDecl>(member);
                if (named != nullptr && named->getDeclName().isIdentifier() && !named->getName().empty()) names.insert(named->getName().str());
            }
            for (const CXXBaseSpecifier &base : record->bases()) {
                if (const CXXRecordDecl *next = base.getType()->getAsCXXRecordDecl()) todo.push_back(next);
            }
        }
        if (names.empty()) return;
        for (const Decl *member : pattern->decls()) {
            const FunctionDecl *function = dyn_cast<FunctionDecl>(member);
            if (const auto *generic = dyn_cast<FunctionTemplateDecl>(member)) function = generic->getTemplatedDecl();
            if (function == nullptr) continue;
            const FunctionDecl *definition = nullptr;
            if (!function->hasBody(definition) || definition == nullptr) continue;
            global_name_uses(definition->getBody(), names);
        }
    }

    // Unqualified uses of non-member names that a base also declares.
    void global_name_uses(const Stmt *stmt, const std::set<std::string> &names) {
        if (stmt == nullptr) return;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            const ValueDecl *target = ref->getDecl();
            if (!ref->hasQualifier() && target->getDeclName().isIdentifier() && target->getDeclContext()->isFileContext() &&
                names.count(target->getName().str()) != 0) add_ast_mark("dependent_base_name", ref->getLocation());
        } else if (const auto *lookup = dyn_cast<UnresolvedLookupExpr>(stmt)) {
            if (!lookup->getQualifier() && lookup->getName().isIdentifier() && names.count(lookup->getName().getAsString()) != 0) {
                bool global = false;
                for (const NamedDecl *found : lookup->decls()) global = global || found->getDeclContext()->isFileContext();
                if (global) add_ast_mark("dependent_base_name", lookup->getNameLoc());
            }
        }
        for (const Stmt *child : stmt->children()) global_name_uses(child, names);
    }

    // Batch 61: function-like macros that a function could replace
    // (OC-0316, decided 2026-11-29).
    struct FnMacro {
        const MacroInfo *info;
        SourceLocation at;
        std::string name;
    };
    std::vector<FnMacro> fn_macros_;
    std::set<const MacroInfo *> macro_param_seen_;   // a parameter got a macro name at a use
    std::set<const MacroInfo *> macro_param_plain_;  // a called parameter got something else at a use
    std::set<const MacroInfo *> macro_in_directive_; // expanded in #if or #elif
    // each use written in the file, and the source ranges that statements
    // and expressions cover: a use that no expression or statement covers
    // exactly expands to something a call cannot stand for
    std::map<const MacroInfo *, std::vector<std::pair<unsigned, unsigned>>> fn_uses_;
    std::set<std::pair<unsigned, unsigned>> stmt_ranges_;
    std::set<std::pair<unsigned, unsigned>> constant_ranges_;  // C: uses that are constant expressions
    std::map<std::string, const MacroInfo *> fn_by_name_;

    // C: places that need a constant expression (case labels, array sizes, static
    // initializers, enumerators, bit-field widths, static assertions), as file ranges
    std::vector<std::tuple<FileID, unsigned, unsigned>> required_constant_;

    void note_required_constant(const Expr *expr) {
        if (expr == nullptr) return;
        SourceLocation begin = sm_.getFileLoc(expr->getBeginLoc()), end = sm_.getFileLoc(expr->getEndLoc());
        if (begin.isInvalid() || end.isInvalid()) return;
        std::pair<FileID, unsigned> first = sm_.getDecomposedLoc(begin), last = sm_.getDecomposedLoc(end);
        if (first.first != last.first) return;
        required_constant_.emplace_back(first.first, first.second, last.second);
    }

    void note_batch61_decl(const Decl *decl) {
        note_macro_escape(decl->getBeginLoc(), decl->getEndLoc());
        if (const auto *named = dyn_cast<NamedDecl>(decl)) note_macro_escape(named->getLocation(), decl->getEndLoc());
        if (context_.getLangOpts().CPlusPlus) return;
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            if (const TypeSourceInfo *written = declarator->getTypeSourceInfo()) {
                for (TypeLoc loc = written->getTypeLoc(); !loc.isNull(); loc = loc.getNextTypeLoc())
                    if (auto array = loc.getAs<ArrayTypeLoc>()) note_required_constant(array.getSizeExpr());
            }
        }
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            if (var->hasGlobalStorage() && var->hasInit()) note_required_constant(var->getInit());
        }
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            if (field->isBitField()) note_required_constant(field->getBitWidth());
        }
        if (const auto *enumerator = dyn_cast<EnumConstantDecl>(decl)) note_required_constant(enumerator->getInitExpr());
        if (const auto *assertion = dyn_cast<StaticAssertDecl>(decl)) note_required_constant(assertion->getAssertExpr());
    }

    // A use (raw expansion range) inside a place that needs a constant.
    bool needs_constant(const std::pair<unsigned, unsigned> &use) const {
        SourceLocation begin = sm_.getFileLoc(SourceLocation::getFromRawEncoding(use.first));
        if (begin.isInvalid()) return false;
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(begin);
        for (const auto &place : required_constant_)
            if (std::get<0>(place) == at.first && std::get<1>(place) <= at.second && at.second <= std::get<2>(place)) return true;
        return false;
    }

    // Statements that begin in a macro expansion but end outside it (`M(x) + y`):
    // a mark at their begin is not about the macro body.
    struct MacroPlace {
        std::pair<FileID, unsigned> place;
        std::string name;
        SourceLocation spelled;
    };
    std::vector<MacroPlace> macro_places_;
    std::set<std::pair<FileID, unsigned>> escaping_place_;
    void note_macro_escape(SourceLocation begin, SourceLocation end) {
        if (!begin.isMacroID()) return;
        SourceLocation from = sm_.getExpansionLoc(begin);
        if (end.isMacroID() && sm_.getExpansionLoc(end) == from) return;
        if (from.isValid()) escaping_place_.insert(sm_.getDecomposedLoc(from));
    }

    void note_batch61(const Stmt *stmt) {
        note_macro_escape(stmt->getBeginLoc(), stmt->getEndLoc());
        if (const auto *label = dyn_cast<CaseStmt>(stmt)) {
            if (!context_.getLangOpts().CPlusPlus) {
                note_required_constant(label->getLHS());
                note_required_constant(label->getRHS());
            }
        }
        SourceLocation begin = stmt->getBeginLoc(), end = stmt->getEndLoc();
        const LangOptions &lang = context_.getLangOpts();
        if (!begin.isMacroID()) return;
        bool constant = false;
        if (!lang.CPlusPlus) {
            if (const auto *expr = dyn_cast<Expr>(stmt)) constant = !expr->isValueDependent() && expr->isEvaluatable(context_);
            if (const auto *list = dyn_cast<InitListExpr>(stmt)) constant = constant || list->isConstantInitializer(context_, false);
        }
        for (int level = 0; level < 12 && begin.isMacroID() && end.isMacroID(); ++level) {
            SourceLocation first, last;
            if (!Lexer::isAtStartOfMacroExpansion(begin, sm_, lang, &first) || !Lexer::isAtEndOfMacroExpansion(end, sm_, lang, &last)) {
                // inside a macro argument: go to where the argument was written
                if (!sm_.isMacroArgExpansion(begin) || !sm_.isMacroArgExpansion(end)) return;
                begin = sm_.getImmediateSpellingLoc(begin);
                end = sm_.getImmediateSpellingLoc(end);
                continue;
            }
            begin = first;
            end = last;
            stmt_ranges_.insert({begin.getRawEncoding(), end.getRawEncoding()});
            // in C a call is never a constant expression: a constant use may
            // sit where C needs one (case label, static initializer)
            if (constant) constant_ranges_.insert({begin.getRawEncoding(), end.getRawEncoding()});
        }
    }

    std::map<std::string, std::vector<std::string>> macro_words_;  // identifiers of each macro body
    std::set<std::string> paste_macros_;                            // function-like macros with # or ##
    std::map<std::string, const MacroInfo *> any_fn_macros_;        // every function-like macro, system headers too

    void note_fn_macro(const Token &name, const MacroInfo *info) {
        const IdentifierInfo *macro_name = name.getIdentifierInfo();
        if (info == nullptr || macro_name == nullptr) return;
        std::vector<std::string> &list = macro_words_[macro_name->getName().str()];
        list.clear();
        for (const Token &token : info->tokens()) {
            if (info->isFunctionLike() && token.isOneOf(tok::hash, tok::hashhash, tok::hashat)) paste_macros_.insert(macro_name->getName().str());
            if (token.getIdentifierInfo() != nullptr) list.push_back(token.getIdentifierInfo()->getName().str());
        }
        if (info->isFunctionLike()) any_fn_macros_[macro_name->getName().str()] = info;
        if (!info->isFunctionLike() || !user_location(sm_, name.getLocation())) return;
        if (const IdentifierInfo *ident = name.getIdentifierInfo()) fn_macros_.push_back({info, name.getLocation(), ident->getName().str()});
    }

    // At a use: a parameter that the body calls received the name of a
    // macro, so the macro passes macros around.
    void note_fn_macro_use(Preprocessor &pp, const MacroDefinition &definition, SourceRange range, const MacroArgs *args) {
        const MacroInfo *info = definition.getMacroInfo();
        if (info != nullptr && pp.isParsingIfOrElifDirective()) macro_in_directive_.insert(info);
        if (info != nullptr && info->isFunctionLike())
            fn_uses_[info].push_back({range.getBegin().getRawEncoding(), range.getEnd().getRawEncoding()});
        if (info == nullptr || args == nullptr || !info->isFunctionLike() || macro_param_seen_.count(info) != 0) return;
        llvm::ArrayRef<Token> body = info->tokens();
        unsigned index = 0;
        for (const IdentifierInfo *param : info->params()) {
            bool called = false;
            for (size_t at = 0; at + 1 < body.size(); ++at) called = called || (body[at].getIdentifierInfo() == param && body[at + 1].is(tok::l_paren));
            if (called && index < args->getNumMacroArguments()) {
                const Token *arg = args->getUnexpArgument(index);
                if (arg != nullptr && arg->getIdentifierInfo() != nullptr && arg->getIdentifierInfo()->hasMacroDefinition()) {
                    macro_param_seen_.insert(info);
                    return;
                }
                macro_param_plain_.insert(info);
            }
            ++index;
        }
    }

    bool free_name_in(const MacroInfo *info, llvm::ArrayRef<Token> body) const {
        TranslationUnitDecl *unit = context_.getTranslationUnitDecl();
        for (size_t at = 0; at < body.size(); ++at) {
            const IdentifierInfo *ident = body[at].getIdentifierInfo();
            if (ident == nullptr || !body[at].is(tok::identifier)) continue;
            llvm::StringRef word = ident->getName();
            if (word.starts_with("__") || word == "__VA_ARGS__") continue;
            bool param = false;
            for (const IdentifierInfo *name : info->params()) param = param || name == ident;
            if (param || macro_words_.count(word.str()) != 0) continue;
            if (at > 0 && body[at - 1].isOneOf(tok::period, tok::arrow, tok::coloncolon)) continue;
            if (at + 1 < body.size() && body[at + 1].is(tok::coloncolon)) continue;
            if (unit->lookup(DeclarationName(const_cast<IdentifierInfo *>(ident))).empty()) return true;
        }
        return false;
    }

    // 0: a function could replace the macro (reported), 1: it cannot in C or
    // C++ (never reported), 2: only C cannot do without it (a parameter used
    // as a type, as an array for sizeof, or called as a function).
    // a macro that calls a macro no function can replace cannot be one either
    int macro_need(const MacroInfo *info, const std::set<std::string> &pp_names, int depth = 0) const {
        int need = macro_need_own(info, pp_names);
        if (need == 1 || depth > 6) return need;
        llvm::ArrayRef<Token> body = info->tokens();
        for (size_t at = 0; at + 1 < body.size(); ++at) {
            const IdentifierInfo *ident = body[at].getIdentifierInfo();
            if (ident == nullptr || !body[at + 1].is(tok::l_paren)) continue;
            auto callee = fn_by_name_.find(ident->getName().str());
            if (callee == fn_by_name_.end()) {
                // a macro of a system header that drops an argument (assert
                // with NDEBUG): the argument is never evaluated
                auto other = any_fn_macros_.find(ident->getName().str());
                if (other != any_fn_macros_.end() && other->second != info && drops_argument(other->second)) return 1;
                continue;
            }
            if (callee->second != info) {
                int inner = macro_need(callee->second, pp_names, depth + 1);
                if (inner == 1) return 1;
                need = std::max(need, inner);
            }
        }
        return need;
    }

    static bool drops_argument(const MacroInfo *info) {
        for (const IdentifierInfo *param : info->params()) {
            if (param->getName() == "__VA_ARGS__") continue;
            bool used = false;
            for (const Token &token : info->tokens()) used = used || token.getIdentifierInfo() == param;
            if (!used) return true;
        }
        return false;
    }

    int macro_need_own(const MacroInfo *info, const std::set<std::string> &pp_names) const {
        llvm::ArrayRef<Token> body = info->tokens();
        bool has_word = false;
        for (const Token &token : body) has_word = has_word || token.getIdentifierInfo() != nullptr || token.isLiteral();
        if (!has_word) return 1;  // empty, or punctuation for preprocessor tables
        if (macro_in_directive_.count(info) != 0) return 1;  // used in #if or #elif
        auto uses = fn_uses_.find(info);
        if (uses != fn_uses_.end()) {
            for (const auto &use : uses->second) if (stmt_ranges_.count(use) == 0) return 1;  // a use is no expression or statement
        }
        // (void)0 or ((void)0): a placeholder that expands to nothing
        {
            size_t first = 0, last = body.size();
            while (first < last && body[first].is(tok::l_paren) && body[last - 1].is(tok::r_paren) && last - first > 4) { ++first; --last; }
            if (last - first == 4 && body[first].is(tok::l_paren) && body[first + 1].is(tok::kw_void) && body[first + 2].is(tok::r_paren) &&
                body[first + 3].is(tok::numeric_constant)) return 1;
        }
        // a for, while, if or switch header whose statement follows the macro
        for (size_t at = 0; at + 1 < body.size(); ++at) {
            if (!body[at].isOneOf(tok::kw_for, tok::kw_while, tok::kw_if, tok::kw_switch) || !body[at + 1].is(tok::l_paren)) continue;
            int depth = 0;
            size_t close = at + 1;
            for (; close < body.size(); ++close) {
                if (body[close].is(tok::l_paren)) ++depth;
                if (body[close].is(tok::r_paren) && --depth == 0) break;
            }
            if (close + 1 >= body.size()) return 1;
        }
        // a name that is neither a parameter, nor a macro, nor declared at
        // file scope refers to the caller's locals
        if (free_name_in(info, body)) return 1;
        auto is_param = [&](const Token &token) {
            const IdentifierInfo *ident = token.getIdentifierInfo();
            if (ident == nullptr) return false;
            if (ident->getName() == "__VA_ARGS__") return true;
            for (const IdentifierInfo *param : info->params()) if (param == ident) return true;
            return false;
        };
        // only a parameter, perhaps in parentheses, or no parameter used at
        // all: a hook a configuration fills in (debug and release variants)
        {
            size_t first = 0, last = body.size();
            while (last - first > 1 && body[first].is(tok::l_paren) && body[last - 1].is(tok::r_paren)) { ++first; --last; }
            if (last - first == 1 && is_param(body[first])) return 1;
            // a parameter the body leaves out is never evaluated, a function
            // argument always is (and may not even exist in this configuration)
            for (const IdentifierInfo *param : info->params()) {
                bool used = false;
                for (const Token &token : body) used = used || token.getIdentifierInfo() == param;
                if (!used) return 1;
            }
            // `f P`: the argument is a parenthesized argument list
            for (size_t at = 1; at < body.size(); ++at)
                if (is_param(body[at]) && body[at - 1].is(tok::identifier) && !is_param(body[at - 1])) return 1;
        }
        // in C a braced initializer cannot come from a function
        if (!context_.getLangOpts().CPlusPlus && body.front().is(tok::l_brace)) return 1;
        if (!context_.getLangOpts().CPlusPlus) {
            auto uses = fn_uses_.find(info);
            if (uses != fn_uses_.end()) {
                for (const auto &use : uses->second) if (constant_ranges_.count(use) != 0 && needs_constant(use)) return 1;
            }
        }
        // the macro writes to an argument (`a = b`, `A++`, `&A`): a function
        // gets copies
        for (size_t at = 0; at < body.size(); ++at) {
            if (!is_param(body[at])) continue;
            size_t after = at + 1;
            while (after < body.size() && body[after].is(tok::r_paren)) ++after;
            size_t before = at;
            while (before > 0 && body[before - 1].is(tok::l_paren)) --before;
            if (after < body.size() && (body[after].isOneOf(tok::plusplus, tok::minusminus, tok::equal, tok::plusequal, tok::minusequal,
                    tok::starequal, tok::slashequal, tok::percentequal, tok::ampequal, tok::pipeequal, tok::caretequal, tok::lesslessequal,
                    tok::greatergreaterequal))) return 1;
            if (before > 0 && body[before - 1].isOneOf(tok::plusplus, tok::minusminus)) return 1;
            if (before > 0 && body[before - 1].is(tok::amp) && (before == 1 || body[before - 2].isOneOf(tok::l_paren, tok::comma, tok::equal)))
                return 1;
        }
        // a parameter evaluated only on one branch (after ?, && or ||): a
        // function would evaluate the argument always
        {
            size_t lazy = body.size();
            for (size_t at = 0; at < body.size() && lazy == body.size(); ++at)
                if (body[at].isOneOf(tok::question, tok::ampamp, tok::pipepipe)) lazy = at;
            for (const IdentifierInfo *param : info->params()) {
                bool early = false, late = false;
                for (size_t at = 0; at < body.size(); ++at) {
                    if (body[at].getIdentifierInfo() != param) continue;
                    if (at < lazy) early = true; else late = true;
                }
                if (late && !early) return 1;
            }
        }
        for (size_t at = 0; at < body.size(); ++at) {
            bool scoped = (at > 0 && body[at - 1].is(tok::coloncolon)) || (at + 1 < body.size() && body[at + 1].is(tok::coloncolon));
            if (scoped && is_param(body[at])) return 1;  // ::call builds a qualified name
        }
        // markers for unused names: (void)(x), (void)x, (void)x; and (void)sizeof(x)
        {
            auto wraps = [&](size_t first, size_t last) {  // body[first] is a '(' matched by body[last - 1]
                if (last - first < 2 || !body[first].is(tok::l_paren) || !body[last - 1].is(tok::r_paren)) return false;
                int depth = 0;
                for (size_t at = first; at < last; ++at) {
                    if (body[at].is(tok::l_paren)) ++depth;
                    if (body[at].is(tok::r_paren) && --depth == 0) return at == last - 1;
                }
                return false;
            };
            size_t first = 0, last = body.size();
            if (last > first && body[last - 1].is(tok::semi)) --last;
            while (wraps(first, last)) { ++first; --last; }
            if (last - first >= 4 && body[first].is(tok::l_paren) && body[first + 1].is(tok::kw_void) && body[first + 2].is(tok::r_paren)) {
                size_t at = first + 3;
                if (body[at].is(tok::kw_sizeof)) ++at;
                size_t end = last;
                while (wraps(at, end)) { ++at; --end; }
                if (end - at == 1 && is_param(body[at])) return 1;
            }
        }
        // only __VA_ARGS__, perhaps in parentheses
        {
            size_t first = 0, last = body.size();
            while (first < last && body[first].is(tok::l_paren) && body[last - 1].is(tok::r_paren)) { ++first; --last; }
            if (last == first + 1 && body[first].getIdentifierInfo() != nullptr && body[first].getIdentifierInfo()->getName() == "__VA_ARGS__") return 1;
        }
        bool loop = false;
        for (const Token &token : body) loop = loop || token.isOneOf(tok::kw_for, tok::kw_while, tok::kw_do, tok::kw_switch);
        int need = 0;
        for (size_t at = 0; at < body.size(); ++at) {
            const Token &token = body[at];
            if (token.isOneOf(tok::hash, tok::hashhash, tok::hashat)) return 1;
            if (token.isOneOf(tok::kw_return, tok::kw_goto, tok::kw_case, tok::kw_default)) return 1;  // control flow of the caller
            if (token.isOneOf(tok::kw_try, tok::kw_catch, tok::kw_throw, tok::kw_alignas, tok::kw__Alignas, tok::kw___declspec,
                              tok::kw___attribute, tok::kw_asm)) return 1;  // statements, attributes, pragmas
            if (token.is(tok::l_square) && at + 1 < body.size() && body[at + 1].is(tok::l_square)) return 1;  // [[attribute]]
            if (!loop && token.isOneOf(tok::kw_break, tok::kw_continue)) return 1;
            if (token.isOneOf(tok::kw_static, tok::kw_extern, tok::kw_typedef, tok::kw_struct, tok::kw_union, tok::kw_enum, tok::kw_class,
                              tok::kw_namespace, tok::kw_template, tok::kw__Static_assert, tok::kw_static_assert, tok::kw__Generic)) return 1;
            if (const IdentifierInfo *ident = token.getIdentifierInfo()) {
                llvm::StringRef word = ident->getName();
                if (word == "__FILE__" || word == "__LINE__" || word == "__func__" || word == "__FUNCTION__" || word == "__PRETTY_FUNCTION__") return 1;
                if (pp_names.count(word.str()) != 0) return 1;  // builds tokens through another macro
                if (word == "defined" || word == "__has_include" || word == "__has_include_next" || word == "__has_attribute" ||
                    word == "__has_cpp_attribute" || word == "__has_c_attribute" || word == "__has_builtin" || word == "__has_feature" ||
                    word == "__has_extension" || word == "__has_declspec_attribute" || word == "__attribute__" || word == "__declspec" ||
                    word == "_Pragma" || word == "__pragma" || word == "__asm__" || word == "__builtin_constant_p") return 1;  // preprocessor tests and compiler extensions
                // type-generic builtins: C has no templates
                if (word.starts_with("__atomic_") || word.starts_with("__sync_") || word.starts_with("__c11_atomic_") || word == "__typeof__" ||
                    word == "typeof" || word == "__typeof" || word == "__auto_type" || word == "__builtin_types_compatible_p" ||
                    word == "__builtin_choose_expr" || word == "__builtin_offsetof" || word == "offsetof")
                    need = std::max(need, 2);
            }
            // a declaration: a type keyword at the start followed by a name
            if (at == 0 && at + 1 < body.size() && token.isOneOf(tok::kw_int, tok::kw_char, tok::kw_short, tok::kw_long, tok::kw_unsigned,
                    tok::kw_signed, tok::kw_float, tok::kw_double, tok::kw_void, tok::kw_bool, tok::kw__Bool, tok::kw_const, tok::kw_volatile) &&
                body[at + 1].getIdentifierInfo() != nullptr) return 1;
            if (is_param(token) && token.getIdentifierInfo()->getName() != "__VA_ARGS__") {
                bool called = at + 1 < body.size() && body[at + 1].is(tok::l_paren);
                bool declares = at + 1 < body.size() && body[at + 1].getIdentifierInfo() != nullptr;
                if (declares) return 1;  // `T name`: a parameter is a type of a declaration
                // a C++ use must have passed something a function can take
                if (called) need = (macro_param_seen_.count(info) != 0 || macro_param_plain_.count(info) == 0) ? std::max(need, 1) : std::max(need, 2);
                if (need == 1) return 1;
                // a parameter as the type of a cast or given to sizeof is reported in C too
                // (decided 2026-12-02): a function with a fixed type or an explicit length replaces it
            }
        }
        return need;
    }

    void finish_batch61() {
        // macros that use # or ## (or a macro that does)
        std::map<std::string, std::vector<std::string>> &words = macro_words_;
        std::set<std::string> pp_names = paste_macros_;
        std::map<std::string, std::vector<std::string>> users;
        for (const auto &entry : words) for (const std::string &word : entry.second) users[word].push_back(entry.first);
        std::vector<std::string> todo(pp_names.begin(), pp_names.end());
        while (!todo.empty()) {
            std::string name = todo.back();
            todo.pop_back();
            for (const std::string &user : users[name]) if (pp_names.insert(user).second) todo.push_back(user);
        }
        bool cxx = context_.getLangOpts().CPlusPlus;
        for (const FnMacro &macro : fn_macros_) fn_by_name_[macro.name] = macro.info;
        for (const FnMacro &macro : fn_macros_) {
            // a header macro this unit does not use is left to the units that use it
            if (fn_uses_.count(macro.info) == 0 && !sm_.isInMainFile(macro.at)) continue;
            int need = macro_need(macro.info, pp_names);
            if (need == 1 || (need == 2 && !cxx)) continue;
            add_ast_mark("replaceable_macro", macro.at);
        }
    }

    // Batch 63: identifiers that a reader can confuse (OC-0242). Names are
    // compared within one scope group: a namespace or the file, one record's
    // members, and for a local the scopes it can see (its blocks, the
    // parameters, the file and the enclosing namespaces).
    struct NameEntry {
        const NamedDecl *decl;
        std::string name;
        std::vector<const Stmt *> scopes;  // innermost first (locals only)
    };
    std::map<const DeclContext *, std::vector<NameEntry>> name_groups_;  // file, namespaces, records
    std::map<const DeclContext *, std::vector<NameEntry>> local_names_;  // per function

    static std::string coarse_name(llvm::StringRef name) {
        std::string lower;
        for (char letter : name) {
            if (letter == '_') continue;
            lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(letter))));
        }
        std::string key;
        for (size_t at = 0; at < lower.size(); ++at) {
            char letter = lower[at];
            if (letter == 'r' && at + 1 < lower.size() && lower[at + 1] == 'n') { key.push_back('m'); ++at; continue; }
            if (letter == 'l' || letter == 'i' || letter == '1') letter = '1';
            else if (letter == 'o' || letter == '0') letter = '0';
            else if (letter == 's' || letter == '5') letter = '5';
            else if (letter == 'z' || letter == '2') letter = '2';
            else if (letter == 'n' || letter == 'h') letter = 'h';
            else if (letter == 'b' || letter == '8') letter = '8';
            key.push_back(letter);
        }
        return key;
    }

    static bool lookalike(char first, char second) {
        if (first == second) return true;
        if (std::tolower(static_cast<unsigned char>(first)) == std::tolower(static_cast<unsigned char>(second))) return true;
        static const char *pairs[] = {"l1", "1I", "lI", "O0", "S5", "Z2", "nh", "B8"};
        for (const char *pair : pairs) {
            if ((first == pair[0] && second == pair[1]) || (first == pair[1] && second == pair[0])) return true;
        }
        return false;
    }

    static bool same_letters(const std::string &first, const std::string &second) {
        if (first.size() != second.size()) return false;
        for (size_t at = 0; at < first.size(); ++at) {
            if (!lookalike(first[at], second[at])) return false;
        }
        return true;
    }

    // Differ only by case, underscores, look-alike characters or rn/m.
    static bool confusable(const std::string &first, const std::string &second) {
        if (first == second) return false;
        auto strip = [](const std::string &name) {
            std::string out;
            for (char letter : name) if (letter != '_') out.push_back(letter);
            return out;
        };
        std::string left = strip(first), right = strip(second);
        if (left.empty() || right.empty()) return false;
        if (same_letters(left, right)) return true;
        auto merge = [](std::string name) {
            std::string out;
            for (size_t at = 0; at < name.size(); ++at) {
                if (name[at] == 'r' && at + 1 < name.size() && name[at + 1] == 'n') { out.push_back('m'); ++at; } else out.push_back(name[at]);
            }
            return out;
        };
        return same_letters(merge(left), merge(right));
    }

    void note_batch63_decl(const Decl *decl) {
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || named->isImplicit() || named->getIdentifier() == nullptr || named->getName().empty()) return;
        if (isa<TemplateTypeParmDecl>(named) || isa<NonTypeTemplateParmDecl>(named) || isa<TemplateTemplateParmDecl>(named) ||
            isa<UsingDecl>(named) || isa<UsingShadowDecl>(named) || isa<NamespaceDecl>(named) || isa<LabelDecl>(named) ||
            isa<CXXMethodDecl>(named) || isa<IndirectFieldDecl>(named)) return;
        SourceLocation at = sm_.getExpansionLoc(named->getLocation());
        if (!user_location(sm_, at) || inside_instantiation(named)) return;
        if (const auto *function = dyn_cast<FunctionDecl>(named)) {
            if (function->isTemplateInstantiation() || function->getTemplateSpecializationKind() != TSK_Undeclared) return;
        }
        std::string name = named->getName().str();
        const DeclContext *context = named->getDeclContext();
        if (const auto *param = dyn_cast<ParmVarDecl>(named)) {
            const auto *function = dyn_cast<FunctionDecl>(context);
            if (function == nullptr || !function->doesThisDeclarationHaveABody()) return;
            local_names_[function].push_back({named, name, {}});
            (void)param;
            return;
        }
        if (context->isFunctionOrMethod()) {
            // the blocks around the declaration, innermost first
            std::vector<const Stmt *> scopes;
            DynTypedNode node = DynTypedNode::create(*named);
            for (int level = 0; level < 400; ++level) {
                auto parents = context_.getParents(node);
                if (parents.size() != 1) break;
                node = parents[0];
                if (node.get<Decl>() != nullptr) break;
                const Stmt *stmt = node.get<Stmt>();
                if (stmt == nullptr) break;
                if (isa<CompoundStmt>(stmt) || isa<ForStmt>(stmt) || isa<IfStmt>(stmt) || isa<WhileStmt>(stmt) || isa<SwitchStmt>(stmt) ||
                    isa<CXXForRangeStmt>(stmt) || isa<CXXCatchStmt>(stmt)) scopes.push_back(stmt);
            }
            local_names_[context].push_back({named, name, scopes});
            return;
        }
        if (isa<FieldDecl>(named) || context->isFileContext() || isa<LinkageSpecDecl>(context)) {
            while (isa<LinkageSpecDecl>(context) || (isa<NamespaceDecl>(context) && cast<NamespaceDecl>(context)->isInline()))
                context = context->getParent();
            if (isa<EnumDecl>(context)) return;
            if (isa<TagDecl>(named) && isa<RecordDecl>(context)) return;
            name_groups_[context->getPrimaryContext()].push_back({named, name, {}});
            return;
        }
        if (isa<EnumConstantDecl>(named)) {
            const DeclContext *outer = context;
            while (outer != nullptr && (isa<EnumDecl>(outer) || isa<LinkageSpecDecl>(outer))) {
                if (const auto *scoped = dyn_cast<EnumDecl>(outer)) { if (scoped->isScoped()) return; }
                outer = outer->getParent();
            }
            if (outer != nullptr && (outer->isFileContext() || isa<RecordDecl>(outer))) name_groups_[outer->getPrimaryContext()].push_back({named, name, {}});
        }
    }

    void finish_batch63() {
        std::set<const NamedDecl *> reported;
        auto later = [&](const NamedDecl *first, const NamedDecl *second) {
            SourceLocation one = sm_.getExpansionLoc(first->getLocation()), two = sm_.getExpansionLoc(second->getLocation());
            return sm_.isBeforeInTranslationUnit(one, two) ? second : first;
        };
        auto report = [&](const NamedDecl *decl) {
            if (reported.insert(decl).second) add_ast_mark("confusable_name", decl->getLocation());
        };
        std::map<const DeclContext *, std::map<std::string, std::vector<const NameEntry *>>> buckets;
        for (const auto &group : name_groups_) {
            auto &bucket = buckets[group.first];
            for (const NameEntry &entry : group.second) bucket[coarse_name(entry.name)].push_back(&entry);
            for (const auto &item : bucket) {
                const auto &list = item.second;
                for (size_t one = 0; one < list.size(); ++one)
                    for (size_t two = one + 1; two < list.size(); ++two) {
                        if (list[one]->decl->getCanonicalDecl() == list[two]->decl->getCanonicalDecl() || same_entity(list[one]->decl, list[two]->decl) || !confusable(list[one]->name, list[two]->name)) continue;
                        report(later(list[one]->decl, list[two]->decl));
                    }
            }
        }
        for (const auto &function : local_names_) {
            const auto &list = function.second;
            // the file and namespace groups this function can see
            std::vector<const DeclContext *> outer;
            for (const DeclContext *context = function.first->getParent(); context != nullptr; context = context->getParent()) {
                if (context->isFileContext() || isa<RecordDecl>(context)) outer.push_back(context->getPrimaryContext());
            }
            for (size_t one = 0; one < list.size(); ++one) {
                const NameEntry &local = list[one];
                std::string key = coarse_name(local.name);
                for (const DeclContext *context : outer) {
                    auto bucket = buckets.find(context);
                    if (bucket == buckets.end()) continue;
                    auto found = bucket->second.find(key);
                    if (found == bucket->second.end()) continue;
                    for (const NameEntry *global : found->second) {
                        if (confusable(local.name, global->name)) {
                            report(local.decl);
                        }
                    }
                }
                for (size_t two = 0; two < list.size(); ++two) {
                    if (two == one) continue;
                    const NameEntry &other = list[two];
                    if (coarse_name(other.name) != key || !confusable(local.name, other.name)) continue;
                    // `other` is visible where `local` is declared: a parameter,
                    // or declared before in the same or an enclosing block
                    bool visible = other.scopes.empty();
                    if (!visible && !local.scopes.empty()) {
                        for (const Stmt *scope : local.scopes) visible = visible || scope == other.scopes.front();
                    }
                    SourceLocation here = sm_.getExpansionLoc(local.decl->getLocation()), there = sm_.getExpansionLoc(other.decl->getLocation());
                    if (visible && sm_.isBeforeInTranslationUnit(there, here)) {
                        report(local.decl);
                    }
                }
            }
        }
    }

    // Batch 64: basic numeric types written without a typedef that states
    // size and signedness (OC-0248).
    std::set<const FunctionDecl *> fixed_signatures_;  // address taken: the signature may serve an interface

    // The first basic numeric type reached through pointers, arrays,
    // references and qualifiers, or null when a typedef, a template
    // parameter, auto or decltype stands in between.
    static const BuiltinType *bare_numeric(QualType type) {
        for (int level = 0; level < 16 && !type.isNull(); ++level) {
            const Type *plain = type.getTypePtr();
            if (isa<TypedefType>(plain) || isa<SubstTemplateTypeParmType>(plain) || isa<TemplateTypeParmType>(plain) || isa<AutoType>(plain) ||
                isa<DecltypeType>(plain) || isa<TypeOfType>(plain) || isa<TypeOfExprType>(plain) || isa<UsingType>(plain) ||
                isa<DeducedTemplateSpecializationType>(plain)) return nullptr;
#if CLANG_VERSION_MAJOR < 22
            if (const auto *elaborated = dyn_cast<ElaboratedType>(plain)) { type = elaborated->getNamedType(); continue; }
#endif
            if (const auto *paren = dyn_cast<ParenType>(plain)) { type = paren->getInnerType(); continue; }
            if (const auto *attributed = dyn_cast<AttributedType>(plain)) { type = attributed->getModifiedType(); continue; }
            if (const auto *pointer = dyn_cast<PointerType>(plain)) { type = pointer->getPointeeType(); continue; }
            if (const auto *reference = dyn_cast<ReferenceType>(plain)) { type = reference->getPointeeTypeAsWritten(); continue; }
            if (const auto *array = dyn_cast<ArrayType>(plain)) { type = array->getElementType(); continue; }
            if (const auto *adjusted = dyn_cast<AdjustedType>(plain)) { type = adjusted->getOriginalType(); continue; }
            const auto *builtin = dyn_cast<BuiltinType>(plain);
            if (builtin == nullptr) return nullptr;
            switch (builtin->getKind()) {
            case BuiltinType::Short: case BuiltinType::UShort: case BuiltinType::Int: case BuiltinType::UInt: case BuiltinType::Long:
            case BuiltinType::ULong: case BuiltinType::LongLong: case BuiltinType::ULongLong: case BuiltinType::Float: case BuiltinType::Double:
            case BuiltinType::LongDouble:
                return builtin;
            default:
                return nullptr;
            }
        }
        return nullptr;
    }

    void note_batch64_stmt(const Stmt *stmt) {
        // a function named other than as the callee: a callback whose
        // signature an interface may fix
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        if (ref == nullptr) return;
        const auto *function = dyn_cast<FunctionDecl>(ref->getDecl());
        if (function == nullptr) return;
        auto parents = context_.getParents(*ref);
        while (parents.size() == 1 && parents[0].get<ImplicitCastExpr>() != nullptr) parents = context_.getParents(parents[0]);
        if (parents.size() == 1) {
            if (const auto *call = parents[0].get<CallExpr>()) {
                if (call->getCallee()->IgnoreParenImpCasts() == ref) return;
            }
        }
        fixed_signatures_.insert(function->getCanonicalDecl());
    }

    bool interface_signature(const FunctionDecl *function) const {
        if (function->isMain() || fixed_signatures_.count(function->getCanonicalDecl()) != 0 || function->isOverloadedOperator()) return true;
        if (const auto *method = dyn_cast<CXXMethodDecl>(function)) {
            if (method->size_overridden_methods() > 0 || isa<CXXConversionDecl>(method)) return true;
        }
        for (const FunctionDecl *other : function->redecls()) {
            if (sm_.isInSystemHeader(sm_.getExpansionLoc(other->getLocation()))) return true;
        }
        return function->isExternC() && function->getBuiltinID() != 0;
    }

    void note_batch64_decl(const Decl *decl) {
        if (decl->isImplicit() || !user_location(sm_, sm_.getExpansionLoc(decl->getLocation())) || inside_instantiation(decl)) return;
        if (isa<TypedefNameDecl>(decl)) return;
        if (const auto *function = dyn_cast<FunctionDecl>(decl)) {
            if (function->isTemplateInstantiation() || function->getTemplateSpecializationKind() == TSK_ImplicitInstantiation) return;
            if (isa<CXXConstructorDecl>(function) || isa<CXXDestructorDecl>(function) || function->isDefaulted()) return;
            pending_signatures_.push_back(function);
            return;
        }
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            if (field->isBitField()) return;
            const TypeSourceInfo *written = field->getTypeSourceInfo();
            if (written != nullptr && bare_numeric(written->getType()) != nullptr) add_ast_mark("unsized_numeric", field->getLocation());
            return;
        }
        if (isa<ParmVarDecl>(decl)) return;  // judged with the function
        const auto *variable = dyn_cast<VarDecl>(decl);
        if (variable == nullptr || isa<DecompositionDecl>(variable)) return;
        const TypeSourceInfo *written = variable->getTypeSourceInfo();
        if (written != nullptr && bare_numeric(written->getType()) != nullptr) add_ast_mark("unsized_numeric", variable->getLocation());
    }

    std::vector<const FunctionDecl *> pending_signatures_;

    void finish_batch64() {
        for (const FunctionDecl *function : pending_signatures_) {
            if (interface_signature(function)) continue;
            QualType result = function->getDeclaredReturnType();
            if (!isa<CXXConversionDecl>(function) && bare_numeric(result) != nullptr) {
                SourceLocation begin = function->getReturnTypeSourceRange().getBegin();
                if (begin.isValid()) add_ast_mark("unsized_numeric", begin);
            }
            for (const ParmVarDecl *param : function->parameters()) {
                if (param->isImplicit() || param->getLocation().isInvalid()) continue;
                const TypeSourceInfo *written = param->getTypeSourceInfo();
                if (written == nullptr || bare_numeric(written->getType()) == nullptr) continue;
                add_ast_mark("unsized_numeric", param->getIdentifier() != nullptr ? param->getLocation() : param->getTypeSpecStartLoc());
            }
        }
    }

    // Batch 65: redeclarations that spell the type or the parameter names
    // differently (OC-0048, within one unit).
    std::vector<const DeclaratorDecl *> redeclared_;

    // The type as written: aliases by their qualified name, the rest by the
    // canonical type; qualifiers of the outermost level only if `top`.
    std::string written_spelling(QualType type, bool top) const {
        std::string out;
        bool outermost = true;
        for (int level = 0; level < 32 && !type.isNull(); ++level) {
            std::string quals = (top || !outermost) ? type.getLocalQualifiers().getAsString() : "";
            const Type *plain = type.getTypePtr();
#if CLANG_VERSION_MAJOR < 22
            if (const auto *elaborated = dyn_cast<ElaboratedType>(plain)) { type = context_.getQualifiedType(elaborated->getNamedType(), type.getLocalQualifiers()); continue; }
#endif
            if (const auto *paren = dyn_cast<ParenType>(plain)) { type = context_.getQualifiedType(paren->getInnerType(), type.getLocalQualifiers()); continue; }
            if (const auto *attributed = dyn_cast<AttributedType>(plain)) { type = context_.getQualifiedType(attributed->getModifiedType(), type.getLocalQualifiers()); continue; }
            if (const auto *adjusted = dyn_cast<AdjustedType>(plain)) { type = context_.getQualifiedType(adjusted->getOriginalType(), type.getLocalQualifiers()); continue; }
            if (const auto *alias = dyn_cast<TypedefType>(plain)) return out + quals + " " + alias->getDecl()->getQualifiedNameAsString();
            if (const auto *alias = dyn_cast<UsingType>(plain)) {
                // `std::FILE` brought in by a using-declaration is the alias `FILE`
#if CLANG_VERSION_MAJOR >= 22
                const NamedDecl *target = alias->getDecl()->getTargetDecl();
                QualType underlying = alias->desugar();
#else
                const NamedDecl *target = alias->getFoundDecl()->getTargetDecl();
                QualType underlying = alias->getUnderlyingType();
#endif
                if (const auto *typedef_decl = dyn_cast<TypedefNameDecl>(target)) return out + quals + " " + typedef_decl->getQualifiedNameAsString();
                type = context_.getQualifiedType(underlying, type.getLocalQualifiers());
                continue;
            }
            outermost = false;
            if (const auto *pointer = dyn_cast<PointerType>(plain)) { out += quals + "*"; type = pointer->getPointeeType(); continue; }
            if (const auto *reference = dyn_cast<LValueReferenceType>(plain)) { out += "&"; type = reference->getPointeeTypeAsWritten(); continue; }
            if (const auto *reference = dyn_cast<RValueReferenceType>(plain)) { out += "&&"; type = reference->getPointeeTypeAsWritten(); continue; }
            if (const auto *array = dyn_cast<ConstantArrayType>(plain)) { out += "[" + std::to_string(array->getSize().getZExtValue()) + "]"; type = array->getElementType(); continue; }
            if (const auto *array = dyn_cast<IncompleteArrayType>(plain)) { out += "[]"; type = array->getElementType(); continue; }
            if (const auto *function = dyn_cast<FunctionProtoType>(plain)) {
                out += "(";
                for (QualType param : function->getParamTypes()) out += written_spelling(param, false) + ",";
                out += ")";
                type = function->getReturnType();
                continue;
            }
            return out + quals + " " + type.getLocalUnqualifiedType().getCanonicalType().getAsString();
        }
        return out;
    }

    void note_batch65_decl(const Decl *decl) {
        const auto *declarator = dyn_cast<DeclaratorDecl>(decl);
        if (declarator == nullptr || decl->isImplicit() || inside_instantiation(decl) || decl->isTemplated()) return;
        if (!isa<FunctionDecl>(decl) && !isa<VarDecl>(decl)) return;
        if (isa<ParmVarDecl>(decl)) return;
        if (const auto *function = dyn_cast<FunctionDecl>(decl)) {
            if (function->isTemplateInstantiation() || function->getTemplateSpecializationKind() != TSK_Undeclared || function->getBuiltinID() != 0) return;
        }
        if (decl->getPreviousDecl() == nullptr || !user_location(sm_, sm_.getExpansionLoc(decl->getLocation()))) return;
        redeclared_.push_back(declarator);
    }

    void finish_batch65() {
        for (const DeclaratorDecl *later : redeclared_) {
            const auto *earlier = dyn_cast_or_null<DeclaratorDecl>(later->getPreviousDecl());
            if (earlier == nullptr || earlier->isImplicit() || !user_location(sm_, sm_.getExpansionLoc(earlier->getLocation()))) continue;
            const TypeSourceInfo *late_info = later->getTypeSourceInfo(), *early_info = earlier->getTypeSourceInfo();
            if (late_info == nullptr || early_info == nullptr) continue;
            const auto *late_fn = dyn_cast<FunctionDecl>(later);
            const auto *early_fn = dyn_cast<FunctionDecl>(earlier);
            if (late_fn == nullptr) {
                QualType late = late_info->getType(), early = early_info->getType();
                // completing an array type is no other spelling
                const auto *late_array = context_.getAsArrayType(late);
                const auto *early_array = context_.getAsArrayType(early);
                if (late_array != nullptr && early_array != nullptr && (isa<IncompleteArrayType>(late_array) || isa<IncompleteArrayType>(early_array))) {
                    if (written_spelling(late_array->getElementType(), true) == written_spelling(early_array->getElementType(), true)) continue;
                }
                if (written_spelling(late, true) != written_spelling(early, true)) add_ast_mark("redeclared_differently", later->getLocation());
                continue;
            }
            if (early_fn == nullptr || late_fn->hasWrittenPrototype() != early_fn->hasWrittenPrototype()) continue;
            if (late_fn->getDeclaredReturnType().isNull() || early_fn->getDeclaredReturnType().isNull()) continue;
            if (isa<AutoType>(late_fn->getDeclaredReturnType().getTypePtr()) || isa<AutoType>(early_fn->getDeclaredReturnType().getTypePtr())) continue;
            if (written_spelling(late_fn->getDeclaredReturnType(), true) != written_spelling(early_fn->getDeclaredReturnType(), true)) {
                SourceLocation begin = late_fn->getReturnTypeSourceRange().getBegin();
                add_ast_mark("redeclared_differently", begin.isValid() ? begin : later->getLocation());
                continue;
            }
            if (late_fn->getNumParams() != early_fn->getNumParams()) continue;
            for (unsigned index = 0; index < late_fn->getNumParams(); ++index) {
                const ParmVarDecl *late_param = late_fn->getParamDecl(index), *early_param = early_fn->getParamDecl(index);
                const TypeSourceInfo *late_type = late_param->getTypeSourceInfo(), *early_type = early_param->getTypeSourceInfo();
                bool type_differs = late_type != nullptr && early_type != nullptr &&
                                    written_spelling(late_type->getType(), false) != written_spelling(early_type->getType(), false);
                bool name_differs = late_param->getIdentifier() != nullptr && early_param->getIdentifier() != nullptr &&
                                    late_param->getName() != early_param->getName();
                if (type_differs || name_differs) {
                    add_ast_mark("redeclared_differently", late_param->getLocation());
                    break;
                }
            }
        }
    }

    // Batch 66: side effects in arguments of macros that use the parameter
    // more than once or not at all (OC-0467).
    std::map<FileID, std::vector<std::pair<unsigned, unsigned>>> unsafe_args_;  // spelling offsets of such arguments
    std::set<unsigned> unsafe_marked_;
    // effects written in such an argument, by spelling and by the outermost
    // expansion (a macro body expanded twice holds two separate copies)
    std::map<std::pair<unsigned, unsigned>, std::set<const Stmt *>> effect_copies_;
    std::vector<std::pair<SourceLocation, SourceLocation>> unused_args_;  // first effect token, start of the argument
    std::set<unsigned> spelled_exprs_;                                // spelling of every expression from a macro

    void note_unsafe_macro_args(const MacroDefinition &definition, const MacroArgs *args) {
        const MacroInfo *info = definition.getMacroInfo();
        if (info == nullptr || args == nullptr || !info->isFunctionLike()) return;
        llvm::ArrayRef<Token> body = info->tokens();
        unsigned index = 0;
        for (const IdentifierInfo *param : info->params()) {
            if (index >= args->getNumMacroArguments()) break;
            int uses = 0, pasted_uses = 0;
            for (size_t at = 0; at < body.size(); ++at) {
                if (body[at].getIdentifierInfo() != param) continue;
                bool pasted = (at > 0 && body[at - 1].isOneOf(tok::hash, tok::hashhash, tok::hashat)) ||
                              (at + 1 < body.size() && body[at + 1].is(tok::hashhash));
                if (pasted) ++pasted_uses; else ++uses;
            }
            const Token *arg = args->getUnexpArgument(index);
            ++index;
            // a parameter only turned into a string or pasted is text, which
            // an enclosing macro may evaluate once
            if (uses == 1 || (uses == 0 && pasted_uses > 0) || arg == nullptr || arg->is(tok::eof)) continue;
            const Token *last = arg;
            while (!last[1].is(tok::eof)) ++last;
            SourceLocation begin = sm_.getSpellingLoc(arg->getLocation()), end = sm_.getSpellingLoc(last->getLocation());
            if (!begin.isFileID() || !user_location(sm_, begin) || sm_.getFileID(begin) != sm_.getFileID(end)) continue;
            unsigned from = sm_.getFileOffset(begin), to = sm_.getFileOffset(end);
            if (uses == 0) {
                // never evaluated: an increment or an assignment in the tokens
                for (const Token *token = arg; !token->is(tok::eof); ++token) {
                    if (token->isOneOf(tok::plusplus, tok::minusminus, tok::equal, tok::plusequal, tok::minusequal, tok::starequal,
                                       tok::slashequal, tok::percentequal, tok::ampequal, tok::pipeequal, tok::caretequal,
                                       tok::lesslessequal, tok::greatergreaterequal)) {
                        unused_args_.push_back({sm_.getSpellingLoc(token->getLocation()), begin});
                        break;
                    }
                }
                continue;
            }
            unsafe_args_[sm_.getFileID(begin)].push_back({from, to});
        }
    }

    void finish_batch66() {
        // more than one copy of the effect in the program: evaluated more than once
        for (const auto &entry : effect_copies_) {
            if (entry.second.size() >= 2 && unsafe_marked_.insert(entry.first.first).second)
                add_ast_mark("unsafe_macro_argument", SourceLocation::getFromRawEncoding(entry.first.first));
        }
        // an argument the macro drops, unless another expansion evaluates its text
        for (const auto &unused : unused_args_) {
            if (spelled_exprs_.count(unused.second.getRawEncoding()) != 0) continue;
            if (unsafe_marked_.insert(unused.first.getRawEncoding()).second) add_ast_mark("unsafe_macro_argument", unused.first);
        }
    }

    bool own_effect(const Stmt *stmt) {
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) return unary->isIncrementDecrementOp();
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) return binary->isAssignmentOp();
        if (isa<CXXThrowExpr>(stmt) || isa<CXXNewExpr>(stmt) || isa<CXXDeleteExpr>(stmt)) return true;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(call)) {
                if (op->isAssignmentOp() || op->getOperator() == OO_PlusPlus || op->getOperator() == OO_MinusMinus) return true;
            }
            const FunctionDecl *callee = call->getDirectCallee();
            const FunctionDecl *definition = nullptr;
            bool known = callee != nullptr && ((callee->hasBody(definition) && definition != nullptr) || callee->getBuiltinID() != 0 ||
                                               sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation())));
            return known && !callee->isDependentContext() && !pure_function(callee, 0);
        }
        return false;
    }

    // OC-0449: the result of malloc, realloc or aligned_alloc converted to a
    // pointer to a complete type larger than the constant size requested.
    void note_batch72(const Stmt *stmt) {
        const auto *cast = dyn_cast<CastExpr>(stmt);
        if (cast == nullptr || cast->getCastKind() != CK_BitCast || !cast->getType()->isPointerType()) return;
        const auto *call = dyn_cast<CallExpr>(cast->getSubExpr()->IgnoreParenImpCasts());
        if (call == nullptr) return;
        const FunctionDecl *callee = call->getDirectCallee();
        int size_arg = -1;
        if (system_function(callee, "malloc") && call->getNumArgs() == 1) size_arg = 0;
        if ((system_function(callee, "realloc") || system_function(callee, "aligned_alloc")) && call->getNumArgs() == 2) size_arg = 1;
        if (size_arg < 0) return;
        QualType target = cast->getType()->getPointeeType();
        if (target.isNull() || target->isVoidType() || target->isIncompleteType() || target->isDependentType() || target->isCharType() ||
            target->isFunctionType()) return;
        const Expr *size = call->getArg(static_cast<unsigned>(size_arg));
        Expr::EvalResult result;
        if (size->isValueDependent() || !size->EvaluateAsInt(result, context_)) return;
        llvm::APSInt value = result.Val.getInt();
        CharUnits need = context_.getTypeSizeInChars(target);
        if (value.isSigned() && value.isNegative()) return;
        if (value.getZExtValue() == 0 || value.getZExtValue() >= static_cast<uint64_t>(need.getQuantity())) return;
        SourceLocation at = sm_.getExpansionLoc(size->getBeginLoc());
        if (!user_location(sm_, at)) return;
        add_ast_mark("short_allocation", at);
    }

    // A type written through a macro or typedef named as a Boolean type
    // (`#define bool unsigned char` of C89 code).
    static bool boolean_name(llvm::StringRef name) {
        return name.equals_insensitive("bool") || name.equals_insensitive("boolean") || name.equals_insensitive("bool_t") ||
               name.equals_insensitive("boolean_t");
    }

    // A typedef named as a Boolean type: bool_t, boolean, and the Boolean
    // types of libraries (cgltf_bool, ma_bool32, GLboolean, gboolean).
    static bool boolean_typedef(llvm::StringRef name) { return name.lower().find("bool") != std::string::npos; }

    bool spelled_boolean(SourceLocation loc) const {
        if (loc.isInvalid() || !loc.isMacroID()) return false;
        return boolean_name(Lexer::getImmediateMacroName(loc, sm_, context_.getLangOpts()));
    }

    bool declared_boolean(const ValueDecl *decl) const {
        if (decl == nullptr) return false;
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) return spelled_boolean(fn->getReturnTypeSourceRange().getBegin());
        if (const auto *declarator = dyn_cast<DeclaratorDecl>(decl)) {
            if (const TypeSourceInfo *info = declarator->getTypeSourceInfo()) return spelled_boolean(info->getTypeLoc().getBeginLoc());
        }
        return false;
    }

    // OC-0103: an essentially Boolean value: a bool, a comparison, a logical
    // operator, a value of a typedef named as the project's Boolean type, or
    // true and false from a macro.
    bool boolean_value(const Expr *expr) const {
        if (expr == nullptr) return true;
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (plain->isTypeDependent() || plain->isValueDependent() || plain->getType()->isBooleanType()) return true;
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            if (binary->isComparisonOp() || binary->isLogicalOp()) return true;
            if (binary->getOpcode() == BO_Comma) return boolean_value(binary->getRHS());
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_LNot) return true;
        }
        if (const auto *choice = dyn_cast<ConditionalOperator>(plain)) return boolean_value(choice->getTrueExpr()) && boolean_value(choice->getFalseExpr());
        for (QualType start : {expr->IgnoreParens()->getType(), plain->getType()}) {
            for (QualType type = start; !type.isNull();) {
                const auto *alias = type->getAs<TypedefType>();
                if (alias == nullptr) break;
                if (alias->isIntegerType() && boolean_typedef(alias->getDecl()->getName())) return true;
                type = alias->getDecl()->getUnderlyingType();
            }
        }
        for (const Expr *inner : {plain, expr->IgnoreParens()}) {
            if (const auto *ref = dyn_cast<DeclRefExpr>(inner)) {
                QualType declared = ref->getDecl()->getType();
                while (const auto *alias = declared->getAs<TypedefType>()) {
                    if (alias->isIntegerType() && boolean_typedef(alias->getDecl()->getName())) return true;
                    declared = alias->getDecl()->getUnderlyingType();
                }
            }
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            if (declared_boolean(ref->getDecl())) return true;
        }
        if (const auto *member = dyn_cast<MemberExpr>(plain)) {
            if (declared_boolean(member->getMemberDecl())) return true;
        }
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            if (declared_boolean(call->getDirectCallee())) return true;
            // likely(x) and unlikely(x): __builtin_expect(!!(x), 1)
            unsigned builtin = call->getBuiltinCallee();
            // C++: isfinite, isnan and the other classifications are bool
            // (std::isfinite), also where <math.h> gives the C macro
            if (context_.getLangOpts().CPlusPlus &&
                (builtin == Builtin::BI__builtin_isfinite || builtin == Builtin::BI__builtin_isinf || builtin == Builtin::BI__builtin_isnan ||
                 builtin == Builtin::BI__builtin_isnormal || builtin == Builtin::BI__builtin_signbit || builtin == Builtin::BI__builtin_isgreater ||
                 builtin == Builtin::BI__builtin_isgreaterequal || builtin == Builtin::BI__builtin_isless || builtin == Builtin::BI__builtin_islessequal ||
                 builtin == Builtin::BI__builtin_islessgreater || builtin == Builtin::BI__builtin_isunordered))
                return true;
            if ((builtin == Builtin::BI__builtin_expect || builtin == Builtin::BI__builtin_expect_with_probability) && call->getNumArgs() >= 1)
                return boolean_value(call->getArg(0));
        }
        if (isa<IntegerLiteral>(plain) && plain->getBeginLoc().isMacroID()) {
            std::string name = Lexer::getImmediateMacroName(plain->getBeginLoc(), sm_, context_.getLangOpts()).str();
            if (name == "true" || name == "false" || name == "TRUE" || name == "FALSE") return true;
        }
        return false;
    }

    void check_boolean(const Expr *condition, SourceLocation owner, const UnaryOperator *negation = nullptr) {
        (void)owner;
        if (condition == nullptr || boolean_value(condition)) return;
        SourceLocation at = used_at(condition->IgnoreParenImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("non_boolean_condition", at);
        note_condition_fix(condition, negation);
    }

    void note_batch73(const Stmt *stmt) {
        if (stmt == nullptr) return;
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            if (!branch->isConsteval()) check_boolean(branch->getCond(), branch->getIfLoc());
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            check_boolean(loop->getCond(), loop->getWhileLoc());
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) {
            check_boolean(loop->getCond(), loop->getDoLoc());
        } else if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            check_boolean(loop->getCond(), loop->getForLoc());
        } else if (const auto *choice = dyn_cast<ConditionalOperator>(stmt)) {
            check_boolean(choice->getCond(), choice->getQuestionLoc());
        } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_LNot) check_boolean(unary->getSubExpr(), unary->getOperatorLoc(), unary);
        } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isLogicalOp()) {
                check_boolean(binary->getLHS(), binary->getOperatorLoc());
                check_boolean(binary->getRHS(), binary->getOperatorLoc());
            }
        }
    }

    // Where a finding about a written token goes when it is reported at every
    // use: a token of a macro body at the macro's use in the file, a token of
    // an argument where the argument is written.  An invalid location when the
    // token was written in a system header (library code).
    SourceLocation used_at(SourceLocation begin) const {
        if (!begin.isMacroID()) return begin;
        SourceLocation spelled = sm_.getSpellingLoc(begin);
        if (spelled.isValid() && sm_.isInSystemHeader(spelled)) return SourceLocation();
        SourceLocation at = sm_.getFileLoc(begin);
        if (at.isValid()) macro_origin_.emplace(at.getRawEncoding(), begin);
        return at;
    }

    // OC-0074: the essential type category of a C expression (CONCEPTS.md):
    // 'b' Boolean, 'c' character, 's' signed, 'u' unsigned, 'e' enum, 'f'
    // floating, 0 none (pointers, records).
    char essential_category(const Expr *expr, const EnumDecl **which) const {
        if (expr == nullptr) return 0;
        const Expr *plain = expr->IgnoreParenImpCasts();
        // __builtin_expect (likely) is a long here, only conditions look through it
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            unsigned builtin = call->getBuiltinCallee();
            if (builtin == Builtin::BI__builtin_expect || builtin == Builtin::BI__builtin_expect_with_probability) return type_category(plain->getType(), which);
        }
        if (boolean_value(expr)) return 'b';
        if (isa<CharacterLiteral>(plain)) return 'c';
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            if (const auto *constant = dyn_cast<EnumConstantDecl>(ref->getDecl())) {
                const auto *owner = dyn_cast<EnumDecl>(constant->getDeclContext());
                if (owner != nullptr && owner->getIdentifier() != nullptr && owner->getTypedefNameForAnonDecl() == nullptr) {
                    *which = owner->getCanonicalDecl();
                    return 'e';
                }
                if (owner != nullptr && owner->getTypedefNameForAnonDecl() != nullptr) {
                    *which = owner->getCanonicalDecl();
                    return 'e';
                }
                return 's';
            }
        }
        if (composite_value(plain)) return composite_type(plain).first;
        return type_category(plain->getType(), which);
    }

    // A composite expression (CONCEPTS.md): a binary arithmetic or bitwise
    // operator, or a conditional operator, that is not an integer constant.
    bool composite_value(const Expr *expr) const {
        const Expr *plain = expr->IgnoreParens();
        bool shaped = false;
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            BinaryOperatorKind kind = binary->getOpcode();
            shaped = kind == BO_Add || kind == BO_Sub || kind == BO_Mul || kind == BO_Div || kind == BO_Rem ||
                     kind == BO_And || kind == BO_Or || kind == BO_Xor || kind == BO_Shl || kind == BO_Shr;
        } else if (const auto *choice = dyn_cast<ConditionalOperator>(plain)) {
            // only with a composite second or third operand
            shaped = composite_value(choice->getTrueExpr()) || composite_value(choice->getFalseExpr());
        }
        if (!shaped || plain->isValueDependent() || plain->isTypeDependent()) return false;
        if (plain->getType()->isIntegerType() && plain->getIntegerConstantExpr(context_).has_value()) return false;
        return true;
    }

    // The essential type of an operand as (category, width in bits); category 0
    // when it has none we can judge: operands of different categories, a
    // character or enum operand of arithmetic, a shift of a signed value.
    // A non-negative integer constant takes the category of its partner.
    std::pair<char, uint64_t> operand_type(const Expr *expr, char partner) const {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (composite_value(plain) || isa<ConditionalOperator>(plain)) return composite_type(plain);
        if (const auto *pair = dyn_cast<BinaryOperator>(plain)) {
            if (pair->getOpcode() == BO_Comma) return operand_type(pair->getRHS(), partner);
        }
        // ~ on unsigned, unary - and + on signed or floating keep the operand's type
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            UnaryOperatorKind kind = unary->getOpcode();
            if (kind == UO_Not || kind == UO_Minus || kind == UO_Plus) {
                std::pair<char, uint64_t> inner = operand_type(unary->getSubExpr(), 0);
                if (kind == UO_Not && inner.first == 'u') return inner;
                if (kind != UO_Not && (inner.first == 's' || inner.first == 'f')) return inner;
            }
        }
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            unsigned builtin = call->getBuiltinCallee();
            if (builtin == Builtin::BI__builtin_expect || builtin == Builtin::BI__builtin_expect_with_probability) {
                const EnumDecl *ignored = nullptr;
                return {type_category(plain->getType(), &ignored), context_.getTypeSize(plain->getType())};
            }
        }
        if (boolean_value(expr)) return {'b', 1};
        if (isa<CharacterLiteral>(plain)) return {'c', 8};
        // a constant cast to a type has the essential type of the cast
        if (!plain->isValueDependent() && plain->getType()->isIntegerType() && !isa<ExplicitCastExpr>(plain)) {
            if (std::optional<llvm::APSInt> value = plain->getIntegerConstantExpr(context_)) {
                const EnumDecl *ignored = nullptr;
                if (isa<DeclRefExpr>(plain) && essential_category(plain, &ignored) == 'e') return {'e', context_.getTypeSize(plain->getType())};
                bool negative = value->isSigned() && value->isNegative();
                char category = plain->getType()->isUnsignedIntegerType() ? 'u' : 's';
                if (!negative && (partner == 's' || partner == 'u')) category = partner;
                unsigned bits = category == 'u' ? value->getActiveBits() : value->getSignificantBits();
                if (negative) bits = value->getSignificantBits();
                uint64_t width = bits <= 8 ? 8 : bits <= 16 ? 16 : bits <= 32 ? 32 : 64;
                // a constant written with a long suffix (60LL) asks for that width
                uint64_t written = context_.getTypeSize(plain->getType());
                if (isa<IntegerLiteral>(plain) && written > context_.getTypeSize(context_.IntTy)) width = std::max(width, written);
                return {category, width};
            }
        }
        const EnumDecl *ignored = nullptr;
        char category = type_category(plain->getType(), &ignored);
        if (category == 0) return {0, 0};
        return {category, context_.getTypeSize(plain->getType())};
    }

    bool constant_operand(const Expr *expr) const {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (isa<CharacterLiteral>(plain) || plain->isValueDependent() || !plain->getType()->isIntegerType()) return false;
        return plain->getIntegerConstantExpr(context_).has_value();
    }

    std::pair<char, uint64_t> composite_type(const Expr *expr) const {
        const Expr *plain = expr->IgnoreParens();
        const Expr *left = nullptr;
        const Expr *right = nullptr;
        bool shift = false;
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            left = binary->getLHS();
            right = binary->getRHS();
            shift = binary->getOpcode() == BO_Shl || binary->getOpcode() == BO_Shr;
        } else if (const auto *choice = dyn_cast<ConditionalOperator>(plain)) {
            left = choice->getTrueExpr();
            right = choice->getFalseExpr();
        }
        if (left == nullptr || right == nullptr) return {0, 0};
        // a choice between two constants (c ? 1 : 0) has its written type
        if (isa<ConditionalOperator>(plain) && constant_operand(left) && constant_operand(right)) {
            const EnumDecl *ignored = nullptr;
            return {type_category(plain->getType(), &ignored), context_.getTypeSize(plain->getType())};
        }
        std::pair<char, uint64_t> first = operand_type(left, 0);
        // a constant shifted by a value has the width of its written type (1UL << n)
        if (shift && constant_operand(left) && !constant_operand(right)) {
            const EnumDecl *ignored = nullptr;
            QualType written = left->IgnoreParenImpCasts()->getType();
            first = {type_category(written, &ignored), context_.getTypeSize(written)};
        }
        if (shift) {
            if (first.first == 'u') return first;
            return {0, 0};
        }
        std::pair<char, uint64_t> second = operand_type(right, 0);
        // a constant fits the category of the other operand
        if (constant_operand(left) && !constant_operand(right)) first = operand_type(left, second.first);
        if (constant_operand(right) && !constant_operand(left)) second = operand_type(right, first.first);
        if (first.first != second.first) return {0, 0};
        char category = first.first;
        bool arithmetic = category == 's' || category == 'u' || category == 'f';
        if (isa<ConditionalOperator>(plain)) arithmetic = arithmetic || category == 'b' || category == 'c';
        if (!arithmetic) return {0, 0};
        return {category, std::max(first.second, second.second)};
    }

    // OC-0077: the value of a composite expression cast to a wider essential
    // type or to another category (C).
    void note_batch75(const Stmt *stmt) {
        const auto *cast = dyn_cast<CStyleCastExpr>(stmt);
        if (cast == nullptr || context_.getLangOpts().CPlusPlus || cast->getType()->isVoidType()) return;
        const Expr *operand = cast->getSubExpr();
        if (operand == nullptr || operand->isTypeDependent() || !composite_value(operand)) return;
        std::pair<char, uint64_t> from = composite_type(operand);
        if (from.first == 0) return;
        QualType written = cast->getTypeAsWritten();
        const EnumDecl *ignored = nullptr;
        char to = type_category(written, &ignored);
        for (QualType step = written; !step.isNull();) {
            const auto *alias = step->getAs<TypedefType>();
            if (alias == nullptr) break;
            if (boolean_name(alias->getDecl()->getName())) to = 'b';
            step = alias->getDecl()->getUnderlyingType();
        }
        if (to == 0) return;
        bool bad = to != from.first || context_.getTypeSize(written) > from.second;
        if (!bad) return;
        SourceLocation at = used_at(cast->getLParenLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("widening_composite_cast", at);
    }

    // The category of a target type as written: a Boolean typedef name counts
    // as Boolean.
    char target_category(QualType written) const {
        const EnumDecl *ignored = nullptr;
        char to = type_category(written, &ignored);
        for (QualType step = written; !step.isNull();) {
            const auto *alias = step->getAs<TypedefType>();
            if (alias == nullptr) break;
            if (boolean_name(alias->getDecl()->getName())) to = 'b';
            step = alias->getDecl()->getUnderlyingType();
        }
        return to;
    }

    // OC-0075: a composite value assigned, initialised, passed or returned to
    // an object of a wider essential type or another category (C).
    // OC-0072: a value stored into a narrower essential type or another
    // category (C). Constants that fit are not reported.
    // The object that receives a stored value (for a Boolean spelled by a macro).
    const ValueDecl *receiver_ = nullptr;

    char receiver_category(QualType target) const {
        if (receiver_ != nullptr && declared_boolean(receiver_)) return 'b';
        return target_category(target);
    }

    void check_narrowing_store(const Expr *value, QualType target, SourceLocation where) {
        if (!narrows(value, target)) return;
        SourceLocation at = used_at(where.isValid() ? where : value->IgnoreImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("narrowing_store", at);
    }

    bool narrows(const Expr *value, QualType target) const {
        const Expr *plain = value->IgnoreParenImpCasts();
        if (plain->isTypeDependent() || plain->isValueDependent()) return false;
        char to = receiver_category(target);
        if (to == 0) return false;
        // each branch of a choice is stored on its own
        if (const auto *choice = dyn_cast<ConditionalOperator>(plain)) {
            if (!composite_value(plain)) return narrows(choice->getTrueExpr(), target) || narrows(choice->getFalseExpr(), target);
        }
        uint64_t width = context_.getTypeSize(target);
        std::optional<llvm::APSInt> constant;
        if (constant_operand(plain) && !isa<ExplicitCastExpr>(plain)) constant = plain->getIntegerConstantExpr(context_);
        if (constant.has_value()) {
            const EnumDecl *ignored = nullptr;
            char from = essential_category(plain, &ignored);
            bool negative = constant->isSigned() && constant->isNegative();
            bool fits = to == 'u' ? (!negative && constant->getActiveBits() <= width)
                                  : (constant->isUnsigned() ? constant->getActiveBits() < width : constant->getSignificantBits() <= width);
            if (to == 'e') return !(from == 'e' && same_enum(plain, target));
            return !(fits && (to == 'u' || to == from));
        }
        std::pair<char, uint64_t> from = operand_type(value, 0);
        if (from.first == 0) return false;
        if (to == 'e') return !(from.first == 'e' && same_enum(plain, target));
        return !(from.first == to && from.second <= width);
    }

    bool same_enum(const Expr *value, QualType target) const {
        const EnumDecl *from_enum = nullptr;
        const EnumDecl *to_enum = nullptr;
        essential_category(value, &from_enum);
        type_category(target, &to_enum);
        return from_enum != nullptr && from_enum == to_enum;
    }

    void check_composite_store(const Expr *value, QualType target, SourceLocation where) {
        if (value == nullptr || target.isNull() || context_.getLangOpts().CPlusPlus) return;
        check_narrowing_store(value, target, where);
        const Expr *plain = value->IgnoreParenImpCasts();
        if (plain->isTypeDependent() || !composite_value(plain)) return;
        std::pair<char, uint64_t> from = composite_type(plain);
        char to = receiver_category(target);
        if (from.first == 0 || to == 0) return;
        if (to == from.first && context_.getTypeSize(target) <= from.second) return;
        SourceLocation at = used_at(where.isValid() ? where : value->IgnoreImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("widening_composite_store", at);
    }

    void note_batch76(const Stmt *stmt) {
        if (context_.getLangOpts().CPlusPlus) return;
        receiver_ = nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() == BO_Assign) {
                const Expr *object = binary->getLHS()->IgnoreParenImpCasts();
                if (const auto *ref = dyn_cast<DeclRefExpr>(object)) receiver_ = ref->getDecl();
                if (const auto *member = dyn_cast<MemberExpr>(object)) receiver_ = member->getMemberDecl();
                check_composite_store(binary->getRHS(), binary->getLHS()->getType(), binary->getOperatorLoc());
            }
        } else if (const auto *ret = dyn_cast<ReturnStmt>(stmt)) {
            if (ret->getRetValue() != nullptr) {
                const auto *fn = dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(ret));
                QualType target = fn != nullptr ? fn->getReturnType() : ret->getRetValue()->getType();
                receiver_ = fn;
                check_composite_store(ret->getRetValue(), target, SourceLocation());
            }
        } else if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            QualType callee = call->getCallee()->getType();
            if (const auto *pointer = callee->getAs<PointerType>()) callee = pointer->getPointeeType();
            const auto *proto = callee->getAs<FunctionProtoType>();
            if (proto == nullptr || call->getBuiltinCallee() != 0) return;
            unsigned count = std::min<unsigned>(proto->getNumParams(), call->getNumArgs());
            const FunctionDecl *direct = call->getDirectCallee();
            for (unsigned index = 0; index < count; ++index) {
                receiver_ = direct != nullptr && index < direct->getNumParams() ? direct->getParamDecl(index) : nullptr;
                check_composite_store(call->getArg(index), proto->getParamType(index), SourceLocation());
            }
        } else if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || var->getInit() == nullptr) continue;
                receiver_ = var;
                check_composite_store(var->getInit(), var->getType(), var->getLocation());
            }
        }
    }

    // OC-0076: a composite operand of an operator with the usual arithmetic
    // conversions whose partner has the same category and a wider type (C).
    // Integer constant partners are not judged.
    void check_composite_partner(const Expr *composite, const Expr *partner, SourceLocation where) {
        const Expr *plain = composite->IgnoreParenImpCasts();
        if (plain->isTypeDependent() || !composite_value(plain) || constant_operand(partner)) return;
        std::pair<char, uint64_t> from = composite_type(plain);
        if (from.first == 0) return;
        std::pair<char, uint64_t> other = operand_type(partner, 0);
        if (other.first != from.first || other.second <= from.second) return;
        (void)where;
        SourceLocation at = used_at(composite->IgnoreImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("wider_composite_partner", at);
    }

    void note_batch77(const Stmt *stmt) {
        if (context_.getLangOpts().CPlusPlus) return;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            BinaryOperatorKind kind = binary->getOpcode();
            if (kind == BO_Shl || kind == BO_Shr || kind == BO_ShlAssign || kind == BO_ShrAssign || kind == BO_Assign) return;
            if (binary->isLogicalOp() || kind == BO_Comma || binary->getType()->isPointerType()) return;
            if (binary->getLHS()->getType()->isPointerType() || binary->getRHS()->getType()->isPointerType()) return;
            if (binary->isCompoundAssignmentOp()) {
                check_composite_partner(binary->getRHS(), binary->getLHS(), binary->getOperatorLoc());
                return;
            }
            check_composite_partner(binary->getLHS(), binary->getRHS(), binary->getOperatorLoc());
            check_composite_partner(binary->getRHS(), binary->getLHS(), binary->getOperatorLoc());
        } else if (const auto *choice = dyn_cast<ConditionalOperator>(stmt)) {
            check_composite_partner(choice->getTrueExpr(), choice->getFalseExpr(), choice->getColonLoc());
            check_composite_partner(choice->getFalseExpr(), choice->getTrueExpr(), choice->getColonLoc());
        }
    }

    // OC-0073: both operands of an operator with the usual arithmetic
    // conversions have one essential type category (C).
    char operand_category(const Expr *expr, const EnumDecl **which) const {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (composite_value(plain)) return composite_type(plain).first;
        return essential_category(expr, which);
    }

    bool unsigned_fit(const Expr *constant, char other) const {
        if (other != 'u' || !constant_operand(constant)) return false;
        std::optional<llvm::APSInt> value = constant->IgnoreParenImpCasts()->getIntegerConstantExpr(context_);
        return value.has_value() && !(value->isSigned() && value->isNegative());
    }

    void note_batch78(const Stmt *stmt) {
        if (context_.getLangOpts().CPlusPlus) return;
        const Expr *left = nullptr;
        const Expr *right = nullptr;
        BinaryOperatorKind kind = BO_Comma;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            kind = binary->getOpcode();
            if (binary->isCompoundAssignmentOp()) kind = BinaryOperator::getOpForCompoundAssignment(kind);
            bool converting = kind == BO_Add || kind == BO_Sub || kind == BO_Mul || kind == BO_Div || kind == BO_Rem ||
                              kind == BO_And || kind == BO_Or || kind == BO_Xor || binary->isComparisonOp();
            if (!converting) return;
            left = binary->getLHS();
            right = binary->getRHS();
        } else if (const auto *choice = dyn_cast<ConditionalOperator>(stmt)) {
            left = choice->getTrueExpr();
            right = choice->getFalseExpr();
        }
        if (left == nullptr || right == nullptr) return;
        if (left->isTypeDependent() || right->isTypeDependent() || left->isValueDependent() || right->isValueDependent()) return;
        if (left->getType()->isPointerType() || right->getType()->isPointerType()) return;
        const EnumDecl *left_enum = nullptr;
        const EnumDecl *right_enum = nullptr;
        char first = operand_category(left, &left_enum);
        char second = operand_category(right, &right_enum);
        if (first == 0 || second == 0) return;
        if (first == second && (first != 'e' || left_enum == right_enum)) return;
        if (unsigned_fit(left, second) || unsigned_fit(right, first)) return;
        // character arithmetic that OC-0071 allows
        bool number_first = first == 's' || first == 'u';
        bool number_second = second == 's' || second == 'u';
        if (kind == BO_Add && ((first == 'c' && number_second) || (number_first && second == 'c'))) return;
        if (kind == BO_Sub && first == 'c' && number_second) return;
        SourceLocation at = used_at(cast<Expr>(stmt)->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("mixed_category_operands", at);
    }

    void mark_operand(const char *mark, const Expr *operand) {
        SourceLocation at = used_at(operand->IgnoreImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark(mark, at);
    }

    bool fixed_operands(const Expr *left, const Expr *right) const {
        if (left->isTypeDependent() || left->isValueDependent()) return false;
        return right == nullptr || !(right->isTypeDependent() || right->isValueDependent());
    }

    // OC-0071: character values only in char + int, int + char, char - char
    // and char - int.
    void note_batch80(const Stmt *stmt) {
        const EnumDecl *ignored = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if ((unary->getOpcode() == UO_Minus || unary->getOpcode() == UO_Plus) && fixed_operands(unary->getSubExpr(), nullptr) &&
                operand_category(unary->getSubExpr(), &ignored) == 'c')
                mark_operand("character_arithmetic", unary);
            return;
        }
        const auto *binary = dyn_cast<BinaryOperator>(stmt);
        if (binary == nullptr) return;
        BinaryOperatorKind kind = binary->getOpcode();
        if (binary->isCompoundAssignmentOp()) kind = BinaryOperator::getOpForCompoundAssignment(kind);
        bool arithmetic = kind == BO_Add || kind == BO_Sub || kind == BO_Mul || kind == BO_Div || kind == BO_Rem;
        if (!arithmetic || !fixed_operands(binary->getLHS(), binary->getRHS())) return;
        if (binary->getLHS()->getType()->isPointerType() || binary->getRHS()->getType()->isPointerType()) return;
        char first = operand_category(binary->getLHS(), &ignored);
        char second = operand_category(binary->getRHS(), &ignored);
        if (first != 'c' && second != 'c') return;
        bool number_first = first == 's' || first == 'u';
        bool number_second = second == 's' || second == 'u';
        bool allowed = false;
        if (kind == BO_Add) allowed = (first == 'c' && number_second) || (number_first && second == 'c');
        if (kind == BO_Sub) allowed = first == 'c' && (second == 'c' || number_second);
        if (allowed || first == 0 || second == 0) return;
        mark_operand("character_arithmetic", first == 'c' ? binary->getLHS() : binary->getRHS());
    }

    // OC-0070: operands whose essential type category does not fit the
    // operator (the logical operators and conditions are OC-0103).
    bool signed_constant_fits(const Expr *operand) const {
        if (!constant_operand(operand)) return false;
        std::optional<llvm::APSInt> value = operand->IgnoreParenImpCasts()->getIntegerConstantExpr(context_);
        return value.has_value() && !(value->isSigned() && value->isNegative());
    }

    void check_operand_fit(const Expr *operand, BinaryOperatorKind kind, bool right) {
        const EnumDecl *ignored = nullptr;
        char category = operand_category(operand, &ignored);
        if (category == 0) return;
        bool shift = kind == BO_Shl || kind == BO_Shr;
        bool bitwise = kind == BO_And || kind == BO_Or || kind == BO_Xor;
        bool bad = false;
        if (shift || bitwise) {
            bad = category != 'u';
            if (bad && category == 's' && bitwise && signed_constant_fits(operand)) bad = false;
            if (bad && category == 's' && shift && right && signed_constant_fits(operand)) bad = false;
        } else {
            bad = category == 'b' || category == 'e';
        }
        if (bad) mark_operand("unfitting_operand", operand);
    }

    void note_batch81(const Stmt *stmt) {
        const EnumDecl *ignored = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            UnaryOperatorKind kind = unary->getOpcode();
            if ((kind != UO_Minus && kind != UO_Not) || !fixed_operands(unary->getSubExpr(), nullptr)) return;
            if (unary->getSubExpr()->getType()->isPointerType()) return;
            char category = operand_category(unary->getSubExpr(), &ignored);
            bool bad = kind == UO_Minus ? (category == 'b' || category == 'e' || category == 'u') : (category != 0 && category != 'u');
            if (bad) mark_operand("unfitting_operand", unary);
            return;
        }
        const auto *binary = dyn_cast<BinaryOperator>(stmt);
        if (binary == nullptr || !fixed_operands(binary->getLHS(), binary->getRHS())) return;
        BinaryOperatorKind kind = binary->getOpcode();
        if (binary->isCompoundAssignmentOp()) kind = BinaryOperator::getOpForCompoundAssignment(kind);
        bool fitted = kind == BO_Add || kind == BO_Sub || kind == BO_Mul || kind == BO_Div || kind == BO_Rem ||
                      kind == BO_And || kind == BO_Or || kind == BO_Xor || kind == BO_Shl || kind == BO_Shr;
        if (!fitted) return;
        if (binary->getLHS()->getType()->isPointerType() || binary->getRHS()->getType()->isPointerType()) return;
        if (!binary->getLHS()->getType()->isArithmeticType() || !binary->getRHS()->getType()->isArithmeticType()) return;
        check_operand_fit(binary->getLHS(), kind, false);
        check_operand_fit(binary->getRHS(), kind, true);
    }

    // OC-0440: an implicit conversion of an integer to a floating type whose
    // mantissa cannot hold all values of the integer's essential type.
    void note_batch82(const ImplicitCastExpr *implicit) {
        if (implicit->getCastKind() != CK_IntegralToFloating || implicit->isPartOfExplicitCast()) return;
        const Expr *operand = implicit->getSubExpr();
        if (operand == nullptr || operand->isTypeDependent() || operand->isValueDependent()) return;
        QualType target = implicit->getType();
        if (!target->isRealFloatingType()) return;
        unsigned mantissa = llvm::APFloat::semanticsPrecision(context_.getFloatTypeSemantics(target));
        uint64_t bits = 0;
        if (std::optional<llvm::APSInt> value = operand->IgnoreParenImpCasts()->getIntegerConstantExpr(context_)) {
            bits = value->isSigned() && value->isNegative() ? value->getSignificantBits() - 1 : value->getActiveBits();
        } else {
            std::pair<char, uint64_t> from = operand_type(operand, 0);
            if (from.first == 'b') return;
            if (from.first == 0) {
                const Expr *plain = operand->IgnoreParenImpCasts();
                if (!plain->getType()->isIntegerType()) return;
                from = {plain->getType()->isUnsignedIntegerType() ? 'u' : 's', context_.getTypeSize(plain->getType())};
            }
            bits = from.first == 'u' ? from.second : from.second - 1;
            // a bit-field holds only its width
            const FieldDecl *field = operand->IgnoreParenImpCasts()->getSourceBitField();
            if (field != nullptr && !field->getBitWidth()->isValueDependent()) {
#if CLANG_VERSION_MAJOR >= 20
                uint64_t width = field->getBitWidthValue();
#else
                uint64_t width = field->getBitWidthValue(context_);
#endif
                bits = std::min<uint64_t>(bits, operand->IgnoreParenImpCasts()->getType()->isUnsignedIntegerType() ? width : width - 1);
            }
            bits = std::min(bits, masked_bits(operand->IgnoreParenImpCasts(), 0));
        }
        if (bits <= mantissa) return;
        SourceLocation at = used_at(operand->IgnoreImpCasts()->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("imprecise_float_conversion", at);
    }

    // OC-0440: the bits a value can use at most when a mask or a shift bounds it:
    // `x & 0xFF` (a non-negative constant), and `x >> n` of an unsigned value;
    // UINT64_MAX when nothing bounds it.
    uint64_t masked_bits(const Expr *expr, int depth) const {
        const auto *binary = dyn_cast<BinaryOperator>(expr);
        if (binary == nullptr || depth > 8) return UINT64_MAX;
        const Expr *left = binary->getLHS()->IgnoreParenImpCasts();
        const Expr *right = binary->getRHS()->IgnoreParenImpCasts();
        if (binary->getOpcode() == BO_And) {
            uint64_t best = std::min(masked_bits(left, depth + 1), masked_bits(right, depth + 1));
            for (const Expr *side : {left, right}) {
                std::optional<llvm::APSInt> mask = side->getIntegerConstantExpr(context_);
                if (mask && !(mask->isSigned() && mask->isNegative())) best = std::min<uint64_t>(best, mask->getActiveBits());
            }
            return best;
        }
        if (binary->getOpcode() == BO_Shr && left->getType()->isUnsignedIntegerType()) {
            std::optional<llvm::APSInt> shift = right->getIntegerConstantExpr(context_);
            if (!shift || shift->isNegative()) return UINT64_MAX;
            uint64_t width = std::min<uint64_t>(context_.getTypeSize(left->getType()), masked_bits(left, depth + 1));
            uint64_t by = shift->getLimitedValue();
            return by >= width ? 0 : width - by;
        }
        return UINT64_MAX;
    }

    // OC-0232: the controlling expression of _Generic has an essential type
    // that differs from its standard type (C). Integer constants are left out.
    void note_batch83(const Stmt *stmt) {
        const auto *generic = dyn_cast<GenericSelectionExpr>(stmt);
        if (generic == nullptr || context_.getLangOpts().CPlusPlus || generic->isResultDependent()) return;
#if CLANG_VERSION_MAJOR >= 18
        if (generic->isTypePredicate()) return;
#endif
        const Expr *control = generic->getControllingExpr();
        if (control == nullptr || control->isTypeDependent() || control->isValueDependent()) return;
        const Expr *plain = control->IgnoreParenImpCasts();
        const EnumDecl *ignored = nullptr;
        char constant_kind = essential_category(plain, &ignored);
        if (constant_operand(plain) && !isa<ExplicitCastExpr>(plain) && (constant_kind == 's' || constant_kind == 'u')) return;
        QualType standard = control->getType().getUnqualifiedType();
        if (!standard->isIntegerType() && !standard->isRealFloatingType()) return;
        char kind = type_category(standard, &ignored);
        std::pair<char, uint64_t> essential = operand_type(control, 0);
        if (essential.first == 0) return;
        bool sized = kind == 's' || kind == 'u' || kind == 'f';
        if (essential.first == kind && (!sized || essential.second == context_.getTypeSize(standard))) return;
        SourceLocation at = used_at(plain->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("generic_essential_mismatch", at);
    }

    // OC-0218 / OC-0219: the C11 thread library object types, found through
    // their typedef names; "" when the type is none of them.
    std::string thread_object_type(QualType type) const {
        for (QualType step = type; !step.isNull();) {
            const auto *alias = step->getAs<TypedefType>();
            if (alias == nullptr) break;
            llvm::StringRef name = alias->getDecl()->getName();
            if (name == "thrd_t" || name == "mtx_t" || name == "cnd_t" || name == "tss_t") return name.str();
            step = alias->getDecl()->getUnderlyingType();
        }
        return "";
    }

    bool thread_object(const Expr *expr) const {
        if (expr == nullptr || expr->isTypeDependent()) return false;
        return !thread_object_type(expr->IgnoreParens()->getType()).empty() ||
               !thread_object_type(expr->IgnoreParenImpCasts()->getType()).empty();
    }

    bool calls_named(const Expr *expr, llvm::StringRef name) const {
        const auto *call = dyn_cast<CallExpr>(expr->IgnoreParenImpCasts());
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        return callee != nullptr && callee->getIdentifier() != nullptr && callee->getName() == name;
    }

    // OC-0218: thread objects used other than through the library (C).
    void note_batch84(const Stmt *stmt) {
        if (context_.getLangOpts().CPlusPlus) return;
        const Expr *offender = nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() == BO_Comma) return;
            bool left = thread_object(binary->getLHS());
            bool right = thread_object(binary->getRHS());
            if (!left && !right) return;
            if (binary->getOpcode() == BO_Assign && calls_named(binary->getRHS(), "thrd_current")) return;
            offender = binary;
        } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_AddrOf || unary->getOpcode() == UO_Deref || !thread_object(unary->getSubExpr())) return;
            offender = unary;
        } else if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee == nullptr || callee->getIdentifier() == nullptr) return;
            llvm::StringRef name = callee->getName();
            bool raw = name == "memcpy" || name == "memset" || name == "memmove" || name == "memcmp";
            if (!raw && call->getBuiltinCallee() != 0) {
                unsigned builtin = call->getBuiltinCallee();
                raw = builtin == Builtin::BImemcpy || builtin == Builtin::BImemset || builtin == Builtin::BImemmove || builtin == Builtin::BImemcmp ||
                      builtin == Builtin::BI__builtin_memcpy || builtin == Builtin::BI__builtin_memset || builtin == Builtin::BI__builtin_memmove;
            }
            if (!raw) return;
            for (unsigned index = 0; index < call->getNumArgs() && index < 2; ++index) {
                QualType pointer = call->getArg(index)->IgnoreParenImpCasts()->getType();
                if (const auto *pointed = pointer->getAs<PointerType>()) {
                    if (!thread_object_type(pointed->getPointeeType()).empty()) offender = call;
                }
            }
            if (offender == nullptr) return;
        } else if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || var->getInit() == nullptr || thread_object_type(var->getType()).empty()) continue;
                const Expr *init = var->getInit()->IgnoreParenImpCasts();
                if (calls_named(init, "thrd_current") || isa<InitListExpr>(init)) continue;
                if (!thread_object(init)) continue;
                SourceLocation at = used_at(var->getLocation());
                if (at.isValid() && user_location(sm_, at)) add_ast_mark("thread_object_misuse", at);
            }
            return;
        }
        if (offender == nullptr) return;
        SourceLocation at = used_at(offender->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("thread_object_misuse", at);
    }

    // OC-0219: a mutex, condition variable or TSS key with automatic storage
    // whose address leaves its function or that lives in a function creating a
    // thread, or one with thread storage duration (C).
    struct ThreadObjectUse {
        bool escapes = false;
        bool creates = false;
    };

    void scan_thread_object(const Stmt *stmt, const Stmt *parent, const VarDecl *var, ThreadObjectUse &use) const {
        if (stmt == nullptr) return;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (calls_named(call, "thrd_create") || calls_named(call, "pthread_create")) use.creates = true;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (ref->getDecl() == var) {
                const auto *address = dyn_cast_or_null<UnaryOperator>(parent);
                if (address != nullptr && address->getOpcode() == UO_AddrOf) use.escapes = use.escapes || !library_address(address);
            }
        }
        for (const Stmt *child : stmt->children()) scan_thread_object(child, isa<ParenExpr>(stmt) ? parent : stmt, var, use);
    }

    // &object given straight to a C11 thread library function (mtx_, cnd_, tss_).
    bool library_address(const UnaryOperator *address) const {
        const auto parents = context_.getParents(*address);
        if (parents.empty()) return false;
        const Stmt *up = parents[0].get<Stmt>();
        while (up != nullptr && (isa<ImplicitCastExpr>(up) || isa<ParenExpr>(up))) {
            const auto more = context_.getParents(*up);
            up = more.empty() ? nullptr : more[0].get<Stmt>();
        }
        const auto *call = dyn_cast_or_null<CallExpr>(up);
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee == nullptr || callee->getIdentifier() == nullptr) return false;
        llvm::StringRef name = callee->getName();
        return name.starts_with("mtx_") || name.starts_with("cnd_") || name.starts_with("tss_");
    }

    void note_batch84_decl(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || context_.getLangOpts().CPlusPlus || isa<ParmVarDecl>(var)) return;
        std::string kind = thread_object_type(var->getType());
        if (kind.empty() || kind == "thrd_t") return;
        if (!user_location(sm_, var->getLocation())) return;
        bool report = var->getTLSKind() != VarDecl::TLS_None;
        if (!report && var->hasLocalStorage()) {
            const auto *fn = dyn_cast_or_null<FunctionDecl>(var->getParentFunctionOrMethod());
            if (fn == nullptr || fn->getBody() == nullptr) return;
            ThreadObjectUse use;
            scan_thread_object(fn->getBody(), nullptr, var, use);
            report = use.escapes || use.creates;
        }
        if (report) add_ast_mark("thread_object_storage", var->getLocation());
    }

    // OC-0299 (C++): a call that selects an ordinary function while a function
    // template of the same name and scope takes every argument as it is (all
    // parameters T, T&, const T& or T&&), so both are exact matches and the
    // tie goes to the ordinary function.
    bool generic_template(const FunctionTemplateDecl *pattern, const CallExpr *call) const {
        unsigned arity = call->getNumArgs();
        std::map<const Type *, QualType> deduced;
        const FunctionDecl *body = pattern->getTemplatedDecl();
        if (body == nullptr || body->getNumParams() != arity || body->isVariadic()) return false;
        // no way to drop out of the set (defaults, constraints, dependent return types)
        const TemplateParameterList *list = pattern->getTemplateParameters();
        if (list->getRequiresClause() != nullptr || static_cast<bool>(body->getTrailingRequiresClause())) return false;
        for (const NamedDecl *one : *list) {
            const auto *kind = dyn_cast<TemplateTypeParmDecl>(one);
            if (kind == nullptr || kind->hasDefaultArgument() || kind->hasTypeConstraint() || kind->isParameterPack()) return false;
        }
        QualType result = body->getReturnType();
        if (result->isDependentType() && result->getAs<TemplateTypeParmType>() == nullptr) return false;
        for (const ParmVarDecl *param : body->parameters()) {
            QualType type = param->getType().getNonReferenceType().getUnqualifiedType();
            if (param->getType()->isRValueReferenceType() || param->getType()->isLValueReferenceType()) {
                if (param->getType()->isLValueReferenceType() && !param->getType().getNonReferenceType().isConstQualified()) return false;
            }
            const auto *parm = type->getAs<TemplateTypeParmType>();
            if (parm == nullptr || type.hasQualifiers() || param->isParameterPack()) return false;
            // one template parameter for several arguments needs one argument type
            const Expr *argument = call->getArg(param->getFunctionScopeIndex());
            QualType given = context_.getCanonicalType(argument->IgnoreParenImpCasts()->getType().getUnqualifiedType());
            if (!param->getType()->isReferenceType() && given->isArrayType()) given = context_.getCanonicalType(context_.getArrayDecayedType(given));
            if (!param->getType()->isReferenceType() && given->isFunctionType()) given = context_.getCanonicalType(context_.getPointerType(given));
            auto known = deduced.find(context_.getCanonicalType(type).getTypePtr());
            if (known == deduced.end()) {
                deduced[context_.getCanonicalType(type).getTypePtr()] = given;
            } else if (known->second != given) {
                return false;
            }
        }
        return true;
    }

    void note_batch85(const Stmt *stmt) {
        if (!context_.getLangOpts().CPlusPlus) return;
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || isa<CXXOperatorCallExpr>(call) || isa<CXXMemberCallExpr>(call) || call->isTypeDependent()) return;
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getIdentifier() == nullptr || callee->getPrimaryTemplate() != nullptr) return;
        if (callee->isTemplateInstantiation() || callee->getTemplatedKind() != FunctionDecl::TK_NonTemplate) return;
        if (!user_location(sm_, callee->getLocation())) return;
        bool tie = false;
        for (const NamedDecl *found : callee->getDeclContext()->getRedeclContext()->lookup(callee->getDeclName())) {
            const auto *pattern = dyn_cast<FunctionTemplateDecl>(found);
            if (pattern != nullptr && user_location(sm_, pattern->getLocation()) && generic_template(pattern, call)) tie = true;
        }
        if (!tie) return;
        SourceLocation at = used_at(call->getBeginLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("mixed_viable_set", at);
    }

    // OC-0002: compiler-specific language extensions, reported where they are
    // spelled (in a macro body at the #define, only when the macro is used).
    void mark_extension(SourceLocation loc) {
        if (loc.isInvalid()) return;
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        if (spelled.isInvalid() || sm_.isInSystemHeader(spelled) || !user_location(sm_, spelled)) return;
        add_ast_mark("language_extension", spelled);
    }

    // The __attribute__ or __declspec keyword in front of an attribute name.
    SourceLocation attribute_keyword(SourceLocation name) const {
        SourceLocation spelled = sm_.getSpellingLoc(name);
        if (spelled.isInvalid()) return SourceLocation();
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(spelled);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(place.first, &invalid);
        if (invalid || place.second > buffer.size()) return spelled;
        unsigned from = place.second > 200 ? place.second - 200 : 0;
        llvm::StringRef before = buffer.slice(from, place.second);
        size_t gnu = before.rfind("__attribute");
        size_t ms = before.rfind("__declspec");
        size_t pick = gnu == llvm::StringRef::npos ? ms : (ms == llvm::StringRef::npos ? gnu : std::max(gnu, ms));
        if (pick == llvm::StringRef::npos) return spelled;
        return spelled.getLocWithOffset(static_cast<int>(pick) - static_cast<int>(before.size()));
    }

    void note_extension_attrs(const AttrVec &attrs) {
        for (const Attr *attr : attrs) {
            if (attr->isImplicit() || attr->isInherited()) continue;
            if (!attr->isGNUAttribute() && !attr->isDeclspecAttribute()) continue;
            if (attr->getLocation().isInvalid()) continue;
            mark_extension(attribute_keyword(attr->getLocation()));
        }
    }

    void note_batch86_decl(const Decl *decl) {
        if (decl->hasAttrs()) note_extension_attrs(decl->getAttrs());
        if (const auto *field = dyn_cast<FieldDecl>(decl)) {
            if (const auto *array = context_.getAsConstantArrayType(field->getType())) {
                if (array->getSize() == 0 && field->getTypeSourceInfo() != nullptr) mark_extension(field->getLocation());
            }
        }
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            // a GNU nested function
            if (!context_.getLangOpts().CPlusPlus && fn->getDeclContext()->isFunctionOrMethod()) {
                if (fn->doesThisDeclarationHaveABody()) mark_extension(fn->getLocation());
            }
        }
    }

    // OC-0102: a controlling expression that always has the same value:
    // by the language (an unsigned value against zero, a small type against a
    // constant beyond its range) or because an enclosing condition on the same
    // unchanged object already decides it. Left out: macros anywhere in the
    // condition, plain char and enum operands, volatile objects, objects that
    // the function changes, and template instantiations.
    struct ValueRange {
        __int128 low;
        __int128 high;
    };

    std::map<const VarDecl *, bool> unchanged_cache_;

    bool unchanged_object(const VarDecl *var) {
        auto found = unchanged_cache_.find(var);
        if (found != unchanged_cache_.end()) return found->second;
        bool fixed = !var->getType().isVolatileQualified() && var->hasLocalStorage() && !var->getType()->isReferenceType() &&
                     !mutated_in_function(var);
        unchanged_cache_[var] = fixed;
        return fixed;
    }

    static bool spelled_plainly(const Stmt *stmt) {
        if (stmt->getBeginLoc().isMacroID() || stmt->getEndLoc().isMacroID()) return false;
        for (const Stmt *child : stmt->children()) {
            if (child != nullptr && !spelled_plainly(child)) return false;
        }
        return true;
    }

    // the integer constant on one side of a comparison, from a literal only
    static bool literal_value(const Expr *expr, __int128 &value) {
        const Expr *plain = expr->IgnoreParenImpCasts();
        bool negative = false;
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() != UO_Minus) return false;
            negative = true;
            plain = unary->getSubExpr()->IgnoreParenImpCasts();
        }
        const auto *literal = dyn_cast<IntegerLiteral>(plain);
        if (literal == nullptr || literal->getValue().getActiveBits() > 63) return false;
        value = static_cast<__int128>(literal->getValue().getZExtValue());
        if (negative) value = -value;
        return true;
    }

    // `var OP literal` (either order) as the set of values that make it true
    bool compare_range(const Expr *cond, const VarDecl *&var, ValueRange &range) const {
        const auto *binary = dyn_cast<BinaryOperator>(cond->IgnoreParenImpCasts());
        if (binary == nullptr || !binary->isRelationalOp()) return false;
        BinaryOperatorKind kind = binary->getOpcode();
        __int128 value = 0;
        const Expr *side = binary->getLHS();
        if (!literal_value(binary->getRHS(), value)) {
            if (!literal_value(binary->getLHS(), value)) return false;
            side = binary->getRHS();
            kind = BinaryOperator::reverseComparisonOp(kind);
        }
        const auto *ref = dyn_cast<DeclRefExpr>(side->IgnoreParenImpCasts());
        var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->getType()->isIntegerType() || var->getType()->isEnumeralType()) return false;
        const __int128 lowest = -(static_cast<__int128>(1) << 100);
        const __int128 highest = static_cast<__int128>(1) << 100;
        switch (kind) {
        case BO_LT: range = {lowest, value - 1}; break;
        case BO_LE: range = {lowest, value}; break;
        case BO_GT: range = {value + 1, highest}; break;
        case BO_GE: range = {value, highest}; break;
        default: return false;
        }
        return true;
    }

    // 1: always true, 0: always false, -1: open
    static int decided(const ValueRange &known, const ValueRange &asked) {
        if (known.low >= asked.low && known.high <= asked.high) return 1;
        if (known.high < asked.low || known.low > asked.high) return 0;
        return -1;
    }

    // the controlling expressions of the enclosing branches that hold here
    void enclosing_ranges(const Stmt *stmt, const VarDecl *var, std::vector<ValueRange> &found) {
        const Stmt *child = stmt;
        for (int depth = 0; depth < 256; ++depth) {
            auto parents = context_.getParents(*child);
            if (parents.empty()) return;
            const Stmt *up = parents[0].get<Stmt>();
            if (up == nullptr) return;
            const Expr *holds = nullptr;
            bool negated = false;
            if (const auto *branch = dyn_cast<IfStmt>(up)) {
                if (branch->getThen() == child) holds = branch->getCond();
                else if (branch->getElse() == child) {
                    holds = branch->getCond();
                    negated = true;
                }
                if (branch->getInit() != nullptr || branch->getConditionVariable() != nullptr) holds = nullptr;
            } else if (const auto *both = dyn_cast<BinaryOperator>(up)) {
                if (both->getRHS() == child && both->getOpcode() == BO_LAnd) holds = both->getLHS();
            }
            const VarDecl *other = nullptr;
            ValueRange range{};
            if (holds != nullptr && spelled_plainly(holds) && compare_range(holds, other, range) && other == var) {
                if (!negated) found.push_back(range);
                else {
                    const __int128 lowest = -(static_cast<__int128>(1) << 100);
                    const __int128 highest = static_cast<__int128>(1) << 100;
                    if (range.low == lowest) found.push_back({range.high + 1, highest});
                    else if (range.high == highest) found.push_back({lowest, range.low - 1});
                }
            }
            if (isa<LambdaExpr>(up) || isa<BlockExpr>(up)) return;
            child = up;
        }
    }

    // a system typedef whose signedness the platform chooses (time_t, off_t...)
    // is configuration; the standard's fixed ones and the program's own are not
    bool fixed_signedness(QualType type) const {
        static const std::set<std::string> fixed = {
            "size_t", "ptrdiff_t", "intptr_t", "uintptr_t", "intmax_t", "uintmax_t", "int8_t", "int16_t", "int32_t", "int64_t",
            "uint8_t", "uint16_t", "uint32_t", "uint64_t", "ssize_t"};
        for (QualType step = type; !step.isNull();) {
            const auto *alias = step->getAs<TypedefType>();
            if (alias == nullptr) return true;
            const TypedefNameDecl *decl = alias->getDecl();
            if (fixed.count(decl->getName().str()) > 0) return true;
            if (sm_.isInSystemHeader(sm_.getExpansionLoc(decl->getLocation()))) return false;
            step = decl->getUnderlyingType();
        }
        return true;
    }

    // a comparison constant by the operand's type
    bool constant_by_type(const Expr *cond) const {
        const auto *binary = dyn_cast<BinaryOperator>(cond->IgnoreParenImpCasts());
        if (binary == nullptr || !binary->isComparisonOp()) return false;
        BinaryOperatorKind kind = binary->getOpcode();
        __int128 value = 0;
        const Expr *side = binary->getLHS();
        if (!literal_value(binary->getRHS(), value)) {
            if (!literal_value(binary->getLHS(), value)) return false;
            side = binary->getRHS();
            kind = BinaryOperator::reverseComparisonOp(kind);
        }
        QualType type = side->IgnoreParenImpCasts()->getType();
        if (type.isNull() || !type->isIntegerType() || type->isEnumeralType() || type->isBooleanType()) return false;
        if (value < 0 && type->isUnsignedIntegerType() && context_.getTypeSize(type) >= context_.getTypeSize(context_.IntTy)) return false;
        if (!fixed_signedness(type)) return false;
        const auto *builtin = type.getCanonicalType()->getAs<BuiltinType>();
        if (builtin == nullptr || builtin->getKind() == BuiltinType::Char_S || builtin->getKind() == BuiltinType::Char_U) return false;
        const uint64_t width = context_.getTypeSize(type);
        if (width == 0 || width > 64) return false;
        __int128 low = 0;
        __int128 high = 0;
        if (type->isUnsignedIntegerType()) {
            high = (static_cast<__int128>(1) << width) - 1;
        } else {
            low = -(static_cast<__int128>(1) << (width - 1));
            high = (static_cast<__int128>(1) << (width - 1)) - 1;
        }
        ValueRange all{low, high};
        ValueRange asked{};
        switch (kind) {
        case BO_LT: asked = {low - 1 - (static_cast<__int128>(1) << 100), value - 1}; break;
        case BO_LE: asked = {low - 1 - (static_cast<__int128>(1) << 100), value}; break;
        case BO_GT: asked = {value + 1, high + 1 + (static_cast<__int128>(1) << 100)}; break;
        case BO_GE: asked = {value, high + 1 + (static_cast<__int128>(1) << 100)}; break;
        case BO_EQ:
        case BO_NE: return value < low || value > high;
        default: return false;
        }
        return decided(all, asked) >= 0;
    }

    void note_batch90(const Stmt *stmt) {
        const Expr *cond = nullptr;
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            if (branch->isConstexpr() || branch->getConditionVariable() != nullptr) return;
            cond = branch->getCond();
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            if (loop->getConditionVariable() != nullptr) return;
            cond = loop->getCond();
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) cond = loop->getCond();
        else if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            if (loop->getConditionVariable() != nullptr) return;
            cond = loop->getCond();
        } else if (const auto *pick = dyn_cast<ConditionalOperator>(stmt)) cond = pick->getCond();
        if (cond == nullptr || cond->isInstantiationDependent() || !spelled_plainly(cond)) return;
        SourceLocation at = cond->IgnoreParenImpCasts()->getBeginLoc();
        if (!user_location(sm_, at)) return;
        if (constant_by_type(cond)) {
            add_ast_mark("invariant_condition", at);
            return;
        }
        const VarDecl *var = nullptr;
        ValueRange asked{};
        if (!compare_range(cond, var, asked) || !unchanged_object(var)) return;
        std::vector<ValueRange> known;
        enclosing_ranges(stmt, var, known);
        for (const ValueRange &range : known) {
            if (decided(range, asked) >= 0) {
                add_ast_mark("invariant_condition", at);
                return;
            }
        }
    }

    // OC-0095 beyond Clang's -Wunsequenced (which follows named objects only):
    // an object reached through `*`, `->`, `.` or a constant subscript that one
    // operand of an unsequenced operator or call modifies while another operand
    // reads or modifies it, and a volatile object read in two such operands.
    // Objects reached through different pointer names are not compared.
    struct OrderAccess {
        std::set<std::string> modified;
        std::map<std::string, SourceLocation> modified_at;
        std::set<std::string> read;
        std::set<std::string> volatile_read;
    };

    std::string object_key(const Expr *expr) const {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            const auto *var = dyn_cast<VarDecl>(ref->getDecl());
            if (var == nullptr) return "";
            return "v" + std::to_string(reinterpret_cast<uintptr_t>(var));
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() != UO_Deref) return "";
            std::string inner = object_key(unary->getSubExpr());
            return inner.empty() ? "" : "*(" + inner + ")";
        }
        if (const auto *member = dyn_cast<MemberExpr>(plain)) {
            std::string inner = object_key(member->getBase());
            if (inner.empty()) return "";
            return inner + (member->isArrow() ? "->" : ".") + std::to_string(reinterpret_cast<uintptr_t>(member->getMemberDecl()));
        }
        if (const auto *index = dyn_cast<ArraySubscriptExpr>(plain)) {
            __int128 value = 0;
            std::string inner = object_key(index->getBase());
            if (inner.empty() || !literal_value(index->getIdx(), value)) return "";
            return inner + "[" + std::to_string(static_cast<long long>(value)) + "]";
        }
        return "";
    }

    static bool plain_name(const std::string &key) { return !key.empty() && key[0] == 'v' && key.find_first_of("*.-[") == std::string::npos; }

    void order_collect(const Stmt *stmt, OrderAccess &access) const {
        if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt) || isa<StmtExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt)) return;
        if (isa<GenericSelectionExpr>(stmt) || isa<CXXTypeidExpr>(stmt) || isa<CXXNoexceptExpr>(stmt)) return;
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            const Expr *target = nullptr;
            if (const auto *unary = dyn_cast<UnaryOperator>(expr)) {
                if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
            } else if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
                if (binary->isAssignmentOp()) target = binary->getLHS();
            }
            if (target != nullptr) {
                std::string key = object_key(target);
                if (!key.empty() && access.modified.insert(key).second) access.modified_at[key] = expr->getBeginLoc();
            }
            if (const auto *cast = dyn_cast<ImplicitCastExpr>(expr)) {
                if (cast->getCastKind() == CK_LValueToRValue) {
                    std::string key = object_key(cast->getSubExpr());
                    if (!key.empty()) {
                        access.read.insert(key);
                        if (cast->getSubExpr()->getType().isVolatileQualified()) access.volatile_read.insert(key);
                    }
                }
            }
        }
        for (const Stmt *child : stmt->children()) order_collect(child, access);
    }

    void order_operands(const std::vector<const Expr *> &operands) {
        std::vector<OrderAccess> parts(operands.size());
        for (size_t idx = 0; idx < operands.size(); ++idx) order_collect(operands[idx], parts[idx]);
        for (size_t one = 0; one < parts.size(); ++one) {
            for (size_t two = 0; two < parts.size(); ++two) {
                if (one == two) continue;
                for (const std::string &key : parts[one].modified) {
                    if (plain_name(key)) continue;
                    if (parts[two].read.count(key) > 0 || parts[two].modified.count(key) > 0) {
                        mark_order(parts[one].modified_at[key]);
                    }
                }
                if (one < two) {
                    for (const std::string &key : parts[one].volatile_read) {
                        if (parts[two].volatile_read.count(key) > 0) {
                            SourceLocation at = sm_.getExpansionLoc(operands[two]->getBeginLoc());
                            if (at.isValid() && user_location(sm_, at)) add_ast_mark("volatile_reread", at);
                        }
                    }
                }
            }
        }
    }

    void mark_order(SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("unsequenced_access", at);
    }

    void note_batch91(const Stmt *stmt) {
        const bool cxx17 = context_.getLangOpts().CPlusPlus17;
        auto sequenced_op = [&](BinaryOperatorKind kind) {
            if (kind == BO_LAnd || kind == BO_LOr || kind == BO_Comma) return true;
            if (!cxx17) return false;
            return kind == BO_Shl || kind == BO_Shr || BinaryOperator::isAssignmentOp(kind) || kind == BO_PtrMemD || kind == BO_PtrMemI;
        };
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (sequenced_op(binary->getOpcode())) return;
            if (binary->isAssignmentOp()) {
                // the assignment's own write against a write inside the right side
                OrderAccess right;
                order_collect(binary->getRHS(), right);
                std::string key = object_key(binary->getLHS());
                if (!key.empty() && !plain_name(key) && right.modified.count(key) > 0) mark_order(right.modified_at[key]);
                return;
            }
            order_operands({binary->getLHS(), binary->getRHS()});
        } else if (const auto *index = dyn_cast<ArraySubscriptExpr>(stmt)) {
            if (!cxx17) order_operands({index->getBase(), index->getIdx()});
        } else if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(call)) {
                OverloadedOperatorKind kind = op->getOperator();
                if (kind == OO_AmpAmp || kind == OO_PipePipe || kind == OO_Comma) return;
                if (cxx17 && (kind == OO_LessLess || kind == OO_GreaterGreater || kind == OO_Subscript || kind == OO_ArrowStar ||
                              op->isAssignmentOp()))
                    return;
            }
            std::vector<const Expr *> operands;
            for (const Expr *arg : call->arguments()) {
                if (!isa<CXXDefaultArgExpr>(arg)) operands.push_back(arg);
            }
            if (operands.size() > 1) order_operands(operands);
        }
    }

    // OC-0124: an array argument with fewer elements than the size written in
    // the array parameter's declaration (`int values[8]`). Only arguments whose
    // size is known: arrays, `&array[k]` and `array + k` with a literal k, and
    // string literals.
    void note_batch93(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee == nullptr || isa<CXXOperatorCallExpr>(call)) return;
        unsigned count = std::min<unsigned>(callee->getNumParams(), call->getNumArgs());
        for (unsigned idx = 0; idx < count; ++idx) {
            const ParmVarDecl *param = callee->getParamDecl(idx);
            const auto *wanted = context_.getAsConstantArrayType(param->getOriginalType());
            if (wanted == nullptr) continue;
            const uint64_t needed = wanted->getSize().getZExtValue();
            const Expr *arg = call->getArg(idx)->IgnoreParenImpCasts();
            if (arg->getBeginLoc().isMacroID()) continue;
            uint64_t offset = 0;
            const Expr *base = arg;
            if (const auto *unary = dyn_cast<UnaryOperator>(arg)) {
                const auto *index = unary->getOpcode() == UO_AddrOf ? dyn_cast<ArraySubscriptExpr>(unary->getSubExpr()->IgnoreParens()) : nullptr;
                __int128 value = 0;
                if (index == nullptr || !literal_value(index->getIdx(), value) || value < 0) continue;
                offset = static_cast<uint64_t>(value);
                base = index->getBase()->IgnoreParenImpCasts();
            } else if (const auto *binary = dyn_cast<BinaryOperator>(arg)) {
                __int128 value = 0;
                if (binary->getOpcode() != BO_Add || !literal_value(binary->getRHS(), value) || value < 0) continue;
                offset = static_cast<uint64_t>(value);
                base = binary->getLHS()->IgnoreParenImpCasts();
            }
            uint64_t have = 0;
            QualType element;
            if (const auto *literal = dyn_cast<StringLiteral>(base)) {
                have = literal->getLength() + 1;
                element = literal->getType()->getAsArrayTypeUnsafe()->getElementType();
            } else if (isa<DeclRefExpr>(base) || isa<MemberExpr>(base)) {
                const auto *given = context_.getAsConstantArrayType(base->getType());
                if (given == nullptr) continue;
                have = given->getSize().getZExtValue();
                element = given->getElementType();
                // a flexible-like trailing member of size 0 or 1 is not a real bound
                if (isa<MemberExpr>(base) && have <= 1) continue;
            } else {
                continue;
            }
            if (context_.getTypeSize(element) != context_.getTypeSize(wanted->getElementType())) continue;
            if (offset > have || have - offset >= needed) continue;
            SourceLocation at = call->getArg(idx)->IgnoreParenImpCasts()->getBeginLoc();
            if (user_location(sm_, at)) add_ast_mark("short_array_argument", at);
        }
    }

    // OC-0204: a constant length argument of a <string.h> function larger than
    // an object of known size that the function reads or writes through a
    // pointer argument (an array, `&object`, `&a[k]`, `a + k` with a literal k).
    bool object_bytes(const Expr *arg, uint64_t &bytes) const {
        const Expr *plain = arg->IgnoreParenImpCasts();
        uint64_t offset = 0;
        const Expr *base = plain;
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() != UO_AddrOf) return false;
            const Expr *inner = unary->getSubExpr()->IgnoreParens();
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(inner)) {
                __int128 value = 0;
                if (!literal_value(index->getIdx(), value) || value < 0) return false;
                const Expr *array = index->getBase()->IgnoreParenImpCasts();
                const auto *type = context_.getAsConstantArrayType(array->getType());
                if (type == nullptr || !(isa<DeclRefExpr>(array) || isa<MemberExpr>(array))) return false;
                if (isa<MemberExpr>(array) && type->getSize().getZExtValue() <= 1) return false;
                uint64_t total = context_.getTypeSize(array->getType()) / 8;
                uint64_t skip = static_cast<uint64_t>(value) * (context_.getTypeSize(type->getElementType()) / 8);
                if (skip > total) return false;
                bytes = total - skip;
                return true;
            }
            if (!isa<DeclRefExpr>(inner) && !isa<MemberExpr>(inner)) return false;
            if (inner->getType()->isIncompleteType() || inner->getType()->isDependentType()) return false;
            // `&object.member`: the rest of the enclosing object from the member on
            // (clearing a struct from one member to its end) is accessible
            if (const auto *member = dyn_cast<MemberExpr>(inner)) {
                const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
                QualType outer = member->getBase()->getType();
                if (member->isArrow() && !outer.isNull()) outer = outer->getPointeeType();
                const RecordDecl *record = outer.isNull() ? nullptr : outer->getAsRecordDecl();
                if (field == nullptr || record == nullptr || record->isInvalidDecl() || !record->isCompleteDefinition() ||
                    record->isDependentType() || record->hasFlexibleArrayMember() || field->isBitField())
                    return false;
                const ASTRecordLayout &layout = context_.getASTRecordLayout(record);
                uint64_t start = layout.getFieldOffset(field->getFieldIndex()) / 8;
                uint64_t total = layout.getSize().getQuantity();
                if (start > total) return false;
                bytes = total - start;
                return bytes > 0;
            }
            if (const auto *record = inner->getType()->getAsRecordDecl()) {
                if (record->hasFlexibleArrayMember()) return false;
            }
            bytes = context_.getTypeSize(inner->getType()) / 8;
            return bytes > 0;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            __int128 value = 0;
            if (binary->getOpcode() != BO_Add || !literal_value(binary->getRHS(), value) || value < 0) return false;
            base = binary->getLHS()->IgnoreParenImpCasts();
            offset = static_cast<uint64_t>(value);
        }
        if (!isa<DeclRefExpr>(base) && !isa<MemberExpr>(base)) return false;
        const auto *type = context_.getAsConstantArrayType(base->getType());
        if (type == nullptr || (isa<MemberExpr>(base) && type->getSize().getZExtValue() <= 1)) return false;
        uint64_t total = context_.getTypeSize(base->getType()) / 8;
        uint64_t skip = offset * (context_.getTypeSize(type->getElementType()) / 8);
        if (skip > total) return false;
        bytes = total - skip;
        return true;
    }

    void note_batch94(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        // pointer arguments read or written over the full length, and the length
        std::vector<unsigned> pointers;
        unsigned length = 2;
        if (library_callee(call, {"memcpy", "memmove", "memcmp"}) != nullptr) pointers = {0, 1};
        else if (library_callee(call, {"memset", "memchr", "strncpy"}) != nullptr) pointers = {0};
        else return;
        if (call->getNumArgs() != 3) return;
        const Expr *size = call->getArg(length);
        Expr::EvalResult result;
        if (size->isValueDependent() || !size->EvaluateAsInt(result, context_)) return;
        const llvm::APSInt &value = result.Val.getInt();
        if (value.isNegative() || value.getActiveBits() > 63) return;
        const uint64_t wanted = value.getZExtValue();
        for (unsigned idx : pointers) {
            uint64_t bytes = 0;
            if (!object_bytes(call->getArg(idx), bytes) || wanted <= bytes) continue;
            SourceLocation at = sm_.getExpansionLoc(size->IgnoreParenImpCasts()->getBeginLoc());
            if (at.isValid() && user_location(sm_, at)) add_ast_mark("oversized_length", at);
            return;
        }
    }

    // OC-0474: a char array that its string literal initialiser fills without
    // the terminator (`char code[3] = "abc"`), unchanged since, passed where a
    // <string.h> or <stdlib.h> function reads a string.
    static bool unterminated_by_init(const VarDecl *var, ASTContext &context) {
        if (var == nullptr || var->getInit() == nullptr) return false;
        const auto *array = context.getAsConstantArrayType(var->getType());
        if (array == nullptr || !array->getElementType()->isCharType()) return false;
        const auto *literal = dyn_cast<StringLiteral>(var->getInit()->IgnoreParenImpCasts());
        if (literal == nullptr || literal->getCharByteWidth() != 1) return false;
        return array->getSize().getZExtValue() == literal->getLength() && literal->getLength() > 0;
    }

    void note_batch95(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        std::vector<unsigned> strings;
        if (library_callee(call, {"strlen", "strchr", "strrchr", "strdup", "puts", "atoi", "atol", "atoll", "atof", "strtol",
                                  "strtoul", "strtoll", "strtoull", "strtod", "strtof", "strtold", "fputs"}) != nullptr)
            strings = {0};
        else if (library_callee(call, {"strcpy", "strcat"}) != nullptr) strings = {1};
        else if (library_callee(call, {"strcmp", "strstr", "strspn", "strcspn", "strpbrk", "strcoll"}) != nullptr) strings = {0, 1};
        else return;
        for (unsigned idx : strings) {
            if (idx >= call->getNumArgs()) continue;
            const Expr *arg = call->getArg(idx)->IgnoreParenImpCasts();
            const auto *ref = dyn_cast<DeclRefExpr>(arg);
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            if (!unterminated_by_init(var, context_)) continue;
            bool fixed = var->getType().isConstQualified() || (var->hasLocalStorage() && !mutated_in_function(var));
            if (!fixed || var->getType().isVolatileQualified()) continue;
            SourceLocation at = sm_.getExpansionLoc(arg->getBeginLoc());
            if (at.isValid() && user_location(sm_, at)) add_ast_mark("unterminated_string_argument", at);
        }
    }

    // OC-0401: pointer arithmetic on the address of a single object that is not
    // an array element: `&object` or a local pointer set once to it, with a
    // literal offset other than 0 and +1, or +1 that is dereferenced. A pointer
    // cast to a character type first (byte access) is not followed.
    const Expr *single_object_address(const Expr *expr) {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            const auto *var = dyn_cast<VarDecl>(ref->getDecl());
            if (var == nullptr || !var->hasLocalStorage() || !var->getType()->isPointerType() || var->getInit() == nullptr) return nullptr;
            if (var->getType().isVolatileQualified() || mutated_in_function(var)) return nullptr;
            const Expr *init = var->getInit()->IgnoreParenImpCasts();
            return isa<UnaryOperator>(init) ? single_object_address(init) : nullptr;
        }
        const auto *unary = dyn_cast<UnaryOperator>(plain);
        if (unary == nullptr || unary->getOpcode() != UO_AddrOf) return nullptr;
        const Expr *object = unary->getSubExpr()->IgnoreParens();
        if (object->getType()->isArrayType() || object->getType()->isIncompleteType()) return nullptr;
        if (const auto *ref = dyn_cast<DeclRefExpr>(object)) {
            const auto *var = dyn_cast<VarDecl>(ref->getDecl());
            return var != nullptr ? unary : nullptr;
        }
        if (const auto *member = dyn_cast<MemberExpr>(object)) return isa<FieldDecl>(member->getMemberDecl()) ? unary : nullptr;
        return nullptr;
    }

    void note_batch96(const Stmt *stmt) {
        const Expr *pointer = nullptr;
        __int128 offset = 0;
        bool accessed = false;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() != BO_Add && binary->getOpcode() != BO_Sub) return;
            if (!binary->getLHS()->getType()->isPointerType()) return;
            if (!literal_value(binary->getRHS(), offset)) return;
            if (binary->getOpcode() == BO_Sub) offset = -offset;
            pointer = binary->getLHS();
            const Stmt *user = plain_parent(binary);
            if (const auto *deref = dyn_cast_or_null<UnaryOperator>(user)) accessed = deref->getOpcode() == UO_Deref;
            if (const auto *member = dyn_cast_or_null<MemberExpr>(user)) accessed = member->isArrow();
        } else if (const auto *index = dyn_cast<ArraySubscriptExpr>(stmt)) {
            if (!index->getBase()->getType()->isPointerType() || !literal_value(index->getIdx(), offset)) return;
            pointer = index->getBase();
            accessed = true;
        } else {
            return;
        }
        if (offset == 0 || (offset == 1 && !accessed)) return;
        const auto *pointee = pointer->getType()->getPointeeType().getTypePtrOrNull();
        if (pointee == nullptr || pointer->getType()->getPointeeType()->isCharType() || pointer->getType()->getPointeeType()->isVoidType()) return;
        if (stmt->getBeginLoc().isMacroID() || single_object_address(pointer) == nullptr) return;
        SourceLocation at = pointer->IgnoreParenImpCasts()->getBeginLoc();
        if (isa<BinaryOperator>(stmt)) {
            const Stmt *outer = stmt;
            for (int depth = 0; depth < 16; ++depth) {
                auto parents = context_.getParents(*outer);
                const Stmt *up = parents.empty() ? nullptr : parents[0].get<Stmt>();
                if (up == nullptr || !isa<ParenExpr>(up)) break;
                outer = up;
            }
            at = outer->getBeginLoc();
        }
        if (user_location(sm_, at)) add_ast_mark("single_object_arithmetic", at);
    }

    // OC-0439: a floating constant converted to an integer type or a narrower
    // floating type whose range does not hold it; the value comes from the
    // operand itself or from a local object initialised with a constant and
    // not changed in its function.
    bool float_value(const Expr *expr, llvm::APFloat &value) {
        const Expr *plain = expr->IgnoreParenImpCasts();
        Expr::EvalResult result;
        if (!plain->isValueDependent() && plain->EvaluateAsFloat(value, context_)) return true;
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || var->getInit() == nullptr || var->getType().isVolatileQualified()) return false;
        if (!var->getType()->isRealFloatingType() || mutated_in_function(var)) return false;
        const Expr *init = var->getInit();
        return !init->isValueDependent() && init->EvaluateAsFloat(value, context_);
    }

    void note_batch97(const Stmt *stmt) {
        const auto *cast = dyn_cast<CastExpr>(stmt);
        if (cast == nullptr) return;
        if (const auto *implicit = dyn_cast<ImplicitCastExpr>(cast)) {
            if (implicit->isPartOfExplicitCast()) return;
        }
        const CastKind kind = cast->getCastKind();
        if (kind != CK_FloatingToIntegral && kind != CK_FloatingCast) return;
        QualType target = cast->getType();
        if (target->isBooleanType() || target->isDependentType()) return;
        llvm::APFloat value(0.0);
        if (!float_value(cast->getSubExpr(), value)) return;
        bool outside = false;
        if (kind == CK_FloatingToIntegral) {
            if (value.isNaN() || value.isInfinity()) outside = true;
            else {
                llvm::APSInt whole(static_cast<uint32_t>(context_.getIntWidth(target)), target->isUnsignedIntegerType());
                bool exact = false;
                outside = value.convertToInteger(whole, llvm::APFloat::rmTowardZero, &exact) & llvm::APFloat::opInvalidOp;
            }
        } else {
            if (context_.getTypeSize(target) >= context_.getTypeSize(cast->getSubExpr()->getType())) return;
            if (value.isNaN() || value.isInfinity()) return;
            bool lost = false;
            llvm::APFloat narrowed = value;
            auto status = narrowed.convert(context_.getFloatTypeSemantics(target), llvm::APFloat::rmNearestTiesToEven, &lost);
            outside = (status & llvm::APFloat::opOverflow) != 0;
        }
        if (!outside) return;
        SourceLocation at = sm_.getExpansionLoc(isa<ImplicitCastExpr>(cast) ? cast->getSubExpr()->IgnoreParenImpCasts()->getBeginLoc() : cast->getBeginLoc());
        if (at.isValid() && user_location(sm_, at)) add_ast_mark("float_out_of_range", at);
    }

    // OC-0443: an integer conversion (implicit or explicit) of a local object
    // whose value is known (initialised with a constant, unchanged since) and
    // does not fit the target type. Constants written in place are left to the
    // essential type rules.
    void note_batch99(const CastExpr *cast) {
        if (cast == nullptr || cast->getCastKind() != CK_IntegralCast) return;
        if (const auto *implicit = dyn_cast<ImplicitCastExpr>(cast)) {
            if (implicit->isPartOfExplicitCast()) return;
        }
        QualType target = cast->getType();
        if (!target->isIntegerType() || target->isBooleanType() || target->isDependentType()) return;
        const Expr *operand = cast->getSubExpr()->IgnoreParenImpCasts();
        const auto *ref = dyn_cast<DeclRefExpr>(operand);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || var->getInit() == nullptr || var->getType().isVolatileQualified()) return;
        if (!var->getType()->isIntegerType() || var->getInit()->isValueDependent()) return;
        Expr::EvalResult result;
        if (!var->getInit()->EvaluateAsInt(result, context_) || mutated_in_function(var)) return;
        llvm::APSInt value = result.Val.getInt();
        const unsigned width = context_.getIntWidth(target);
        const bool unsigned_target = target->isUnsignedIntegerOrEnumerationType();
        bool fits = false;
        if (unsigned_target) fits = !value.isNegative() && value.getActiveBits() <= width;
        else fits = value.isSigned() || value.isNegative() ? value.getSignificantBits() <= width : value.getActiveBits() < width;
        if (fits) return;
        SourceLocation at = sm_.getExpansionLoc(isa<ImplicitCastExpr>(cast) ? operand->getBeginLoc() : cast->getBeginLoc());
        if (at.isValid() && user_location(sm_, at)) add_ast_mark("lossy_known_conversion", at);
    }

    // OC-0011: an expression statement without any effect (no call, no write,
    // no volatile access), and a discarded call of a function declared pure or
    // const. Casts to void, statements written through macros and the value of
    // a statement expression are left out.
    void dead_statement(const Stmt *stmt, bool last_value) {
        const auto *expr = dyn_cast_or_null<Expr>(stmt);
        if (expr == nullptr || last_value || expr->isValueDependent() || expr->isTypeDependent()) return;
        if (stmt->getBeginLoc().isMacroID() || stmt->getEndLoc().isMacroID() || !spelled_plainly(stmt)) return;
        const Expr *plain = expr->IgnoreParens();
        if (const auto *cast = dyn_cast<CStyleCastExpr>(plain)) {
            if (cast->getType()->isVoidType()) return;
        }
        if (const auto *cast = dyn_cast<CXXStaticCastExpr>(plain)) {
            if (cast->getType()->isVoidType()) return;
        }
        bool dead = !expr->HasSideEffects(context_, true);
        if (!dead) {
            const auto *call = dyn_cast<CallExpr>(plain);
            const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
            if (callee != nullptr && (callee->hasAttr<PureAttr>() || callee->hasAttr<ConstAttr>()) && !callee->getReturnType()->isVoidType()) {
                dead = true;
                for (const Expr *arg : call->arguments()) {
                    if (arg->HasSideEffects(context_, true)) dead = false;
                }
            }
        }
        if (!dead) return;
        if (user_location(sm_, plain->getBeginLoc())) add_ast_mark("dead_operation", plain->getBeginLoc());
    }

    void note_batch101(const Stmt *stmt) {
        auto inner = [](const Stmt *one) {
            for (int depth = 0; depth < 16 && one != nullptr; ++depth) {
                if (const auto *label = dyn_cast<LabelStmt>(one)) one = label->getSubStmt();
                else if (const auto *option = dyn_cast<SwitchCase>(one)) one = option->getSubStmt();
                else break;
            }
            return one;
        };
        if (const auto *block = dyn_cast<CompoundStmt>(stmt)) {
            auto parents = context_.getParents(*block);
            bool value = !parents.empty() && parents[0].get<StmtExpr>() != nullptr;
            const Stmt *last = block->body_empty() ? nullptr : block->body_back();
            for (const Stmt *child : block->body()) dead_statement(inner(child), value && child == last);
        } else if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            dead_statement(inner(branch->getThen()), false);
            dead_statement(inner(branch->getElse()), false);
        } else if (const auto *loop = dyn_cast<WhileStmt>(stmt)) {
            dead_statement(inner(loop->getBody()), false);
        } else if (const auto *loop = dyn_cast<ForStmt>(stmt)) {
            dead_statement(inner(loop->getBody()), false);
        } else if (const auto *loop = dyn_cast<DoStmt>(stmt)) {
            dead_statement(inner(loop->getBody()), false);
        }
    }

    // OC-0426: a scalar object read or written through a pointer cast to an
    // incompatible scalar type: `*(float *)&word`, `((T *)&object)[k]`.
    // Character types, records, unions and arrays as declared types are left out.
    void note_batch102(const Stmt *stmt) {
        const Expr *pointer = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_Deref) pointer = unary->getSubExpr();
        } else if (const auto *index = dyn_cast<ArraySubscriptExpr>(stmt)) {
            pointer = index->getBase();
        }
        if (pointer == nullptr) return;
        const auto *cast = dyn_cast<ExplicitCastExpr>(pointer->IgnoreParenImpCasts());
        if (cast == nullptr || !cast->getType()->isPointerType()) return;
        const auto *address = dyn_cast<UnaryOperator>(cast->getSubExpr()->IgnoreParenImpCasts());
        if (address == nullptr || address->getOpcode() != UO_AddrOf) return;
        const Expr *object = address->getSubExpr()->IgnoreParens();
        if (!isa<DeclRefExpr>(object) && !isa<MemberExpr>(object)) return;
        QualType declared = object->getType().getCanonicalType().getUnqualifiedType();
        QualType seen = cast->getType()->getPointeeType().getCanonicalType().getUnqualifiedType();
        if (!declared->isScalarType() || !seen->isScalarType() || seen->isCharType() || seen->isVoidType()) return;
        if (seen->isStdByteType() || declared->isEnumeralType() || seen->isEnumeralType()) return;
        if (context_.hasSameType(declared, seen)) return;
        if (declared->isIntegerType() && seen->isIntegerType() &&
            context_.hasSameType(context_.getCorrespondingUnsignedType(declared), context_.getCorrespondingUnsignedType(seen)))
            return;
        if (declared->isPointerType() && seen->isPointerType()) return;
        SourceLocation at = sm_.getExpansionLoc(cast->getBeginLoc());
        if (at.isValid() && user_location(sm_, at)) add_ast_mark("incompatible_access", at);
    }

    // OC-0403: tss_create with a null destructor for a key whose values are
    // allocated (tss_set with a malloc, calloc, realloc or strdup result) in the
    // translation unit.
    std::map<const VarDecl *, SourceLocation> tss_without_destructor_;
    std::set<const VarDecl *> tss_allocated_;

    // OC-0444: a signed + - * / % or unary minus whose operands are known
    // (constants, unchanged locals with constant initialisers) and whose result
    // does not fit the type (mark signed_overflow at the operation).
    bool known_signed(const Expr *expr, llvm::APSInt &value) {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (plain->isValueDependent() || plain->isTypeDependent()) return false;
        Expr::EvalResult result;
        if (plain->EvaluateAsInt(result, context_)) {
            if (result.HasUndefinedBehavior) return false;
            value = result.Val.getInt();
            return true;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || var->getInit() == nullptr) return false;
        if (var->getType().isVolatileQualified() || !var->getType()->isIntegerType() || mutated_in_function(var)) return false;
        const Expr *init = var->getInit();
        if (init->isValueDependent() || !init->EvaluateAsInt(result, context_) || result.HasUndefinedBehavior) return false;
        value = result.Val.getInt();
        value = value.extOrTrunc(context_.getTypeSize(var->getType()));
        value.setIsSigned(var->getType()->isSignedIntegerType());
        return true;
    }
    // OC-0455: a string literal given to an object, member or parameter whose
    // name says it holds a secret (password, passwd, secret, api key, private
    // key, access/auth/api token ...), compared with such an object, or a
    // literal that holds a PEM private key (mark hardcoded_secret).
    static std::vector<std::string> name_words(llvm::StringRef name) {
        std::vector<std::string> words;
        std::string word;
        for (size_t at = 0; at < name.size(); ++at) {
            char item = name[at];
            bool upper = item >= 'A' && item <= 'Z';
            bool alnum = upper || (item >= 'a' && item <= 'z') || (item >= '0' && item <= '9');
            if (!alnum) {
                if (!word.empty()) words.push_back(word);
                word.clear();
                continue;
            }
            bool after_lower = at > 0 && name[at - 1] >= 'a' && name[at - 1] <= 'z';
            if (upper && after_lower && !word.empty()) {
                words.push_back(word);
                word.clear();
            }
            word.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(item))));
        }
        if (!word.empty()) words.push_back(word);
        return words;
    }
    static bool secret_name(llvm::StringRef name) {
        std::vector<std::string> words = name_words(name);
        if (words.empty()) return false;
        static const std::set<std::string> harmless = {"env", "var", "name", "names", "field", "header", "param", "path", "file", "prompt",
                                                       "label", "len", "length", "size", "type", "setting", "key", "keys", "id", "hint",
                                                       "policy", "regex", "pattern", "format", "fmt", "message", "msg", "text", "title",
                                                       "url", "option", "opt", "flag", "column", "col", "table", "attr", "attribute",
                                                       "prefix", "suffix", "help", "description", "desc", "error", "err", "mode", "count", "max", "min"};
        bool secret = false;
        for (size_t at = 0; at < words.size(); ++at) {
            const std::string &word = words[at];
            const std::string next = at + 1 < words.size() ? words[at + 1] : std::string();
            const std::string before = at > 0 ? words[at - 1] : std::string();
            if (word == "password" || word == "passwd" || word == "passphrase" || word == "secret") secret = true;
            if ((word == "apikey") || (word == "key" && (before == "api" || before == "private" || before == "secret" || before == "access"))) secret = true;
            if (word == "token" && (before == "api" || before == "access" || before == "auth" || before == "bearer" || before == "refresh" || before == "secret" || before == "session")) secret = true;
        }
        if (!secret) return false;
        // `password_setting`, `secret_env`: the name of the place, not the secret
        const std::string &last = words.back();
        bool key_last = last == "key" && words.size() >= 2 && (words[words.size() - 2] == "api" || words[words.size() - 2] == "private" || words[words.size() - 2] == "secret" || words[words.size() - 2] == "access");
        return key_last || harmless.count(last) == 0;
    }
    static bool settings_name(llvm::StringRef text) {
        if (text.empty()) return true;
        bool underscore = false;
        for (char item : text) {
            if (item == '_') underscore = true;
            else if (!((item >= 'A' && item <= 'Z') || (item >= '0' && item <= '9'))) return false;
        }
        return underscore;
    }
    static llvm::StringRef named_of(const Expr *expr) {
        const Expr *plain = expr->IgnoreParenCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            if (ref->getDecl()->getIdentifier() != nullptr) return ref->getDecl()->getName();
        }
        if (const auto *member = dyn_cast<MemberExpr>(plain)) {
            if (member->getMemberDecl()->getIdentifier() != nullptr) return member->getMemberDecl()->getName();
        }
        return llvm::StringRef();
    }
    void note_batch109(const Stmt *stmt) {
        const auto *text = dyn_cast<StringLiteral>(stmt);
        if (text == nullptr || text->getCharByteWidth() != 1) return;
        SourceLocation place = sm_.getExpansionLoc(text->getBeginLoc());
        if (!place.isValid() || !user_location(sm_, place)) return;
        if (text->getBeginLoc().isMacroID() && sm_.isInSystemHeader(sm_.getSpellingLoc(text->getBeginLoc()))) return;
        llvm::StringRef value = text->getString();
        if (value.contains("-----BEGIN") && value.contains("PRIVATE KEY")) {
            add_ast_mark("hardcoded_secret", place);
            return;
        }
        if (settings_name(value) || value.contains('%') || value.contains('\n') || value.starts_with("<") || value.size() > 256) return;
        // climb casts and parentheses to the user of the literal
        DynTypedNode node = DynTypedNode::create(*static_cast<const Stmt *>(text));
        const Expr *operand = text;
        llvm::StringRef holder;
        for (int depth = 0; depth < 8; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return;
            node = parents[0];
            if (const auto *var = node.get<VarDecl>()) {
                if (var->getIdentifier() != nullptr) holder = var->getName();
                break;
            }
            if (const auto *field = node.get<FieldDecl>()) {
                if (field->getIdentifier() != nullptr) holder = field->getName();
                break;
            }
            const Stmt *up = node.get<Stmt>();
            if (up == nullptr) return;
            if (isa<ParenExpr>(up) || isa<ImplicitCastExpr>(up) || isa<CStyleCastExpr>(up)) {
                operand = cast<Expr>(up);
                continue;
            }
            if (const auto *store = dyn_cast<BinaryOperator>(up)) {
                if (store->getOpcode() == BO_Assign && store->getRHS() == operand) holder = named_of(store->getLHS());
                break;
            }
            if (const auto *list = dyn_cast<InitListExpr>(up)) {
                const RecordType *record = list->getType()->getAs<RecordType>();
                if (record == nullptr || record->getDecl()->isUnion()) return;
                unsigned index = 0;
                for (const FieldDecl *field : record->getDecl()->fields()) {
                    if (index < list->getNumInits() && list->getInit(index) == operand && field->getIdentifier() != nullptr) holder = field->getName();
                    ++index;
                }
                break;
            }
            if (const auto *call = dyn_cast<CallExpr>(up)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee == nullptr) return;
                unsigned index = 0;
                for (; index < call->getNumArgs(); ++index) {
                    if (call->getArg(index) == operand) break;
                }
                if (index >= call->getNumArgs()) return;
                if (library_callee(call, {"strcmp", "strncmp", "memcmp", "strcasecmp", "strncasecmp"}) != nullptr && index < 2) {
                    holder = named_of(call->getArg(1 - index));
                } else if (index < callee->getNumParams() && callee->getParamDecl(index)->getIdentifier() != nullptr) {
                    holder = callee->getParamDecl(index)->getName();
                }
                break;
            }
            return;
        }
        if (holder.empty() || !secret_name(holder)) return;
        add_ast_mark("hardcoded_secret", place);
    }

    // OC-0130 / OC-0131 / OC-0132 for known objects: an index or offset with a
    // known value outside an array of known size (mark array_out_of_bounds),
    // and the difference or the ordering of pointers that point into two
    // different named objects (marks pointer_difference_objects,
    // pointer_order_objects).
    const VarDecl *pointed_object(const Expr *expr, int depth = 0) const {
        if (expr == nullptr || depth > 16) return nullptr;
        const Expr *plain = expr->IgnoreParens();
        if (const auto *cast = dyn_cast<ImplicitCastExpr>(plain)) {
            if (cast->getCastKind() == CK_ArrayToPointerDecay) return object_root(cast->getSubExpr());
            if (cast->getCastKind() == CK_NoOp || cast->getCastKind() == CK_LValueToRValue) return nullptr;
            return nullptr;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_AddrOf) return object_root(unary->getSubExpr());
            return nullptr;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            if (binary->isAdditiveOp() && binary->getType()->isPointerType()) {
                const Expr *side = binary->getLHS()->getType()->isPointerType() ? binary->getLHS() : binary->getRHS();
                return pointed_object(side, depth + 1);
            }
        }
        return nullptr;
    }
    // the named object that an lvalue is part of (`a`, `a[2]`, `a.m[1]`)
    static const VarDecl *object_root(const Expr *expr) {
        const Expr *step = expr->IgnoreParenImpCasts();
        for (int depth = 0; depth < 16; ++depth) {
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(step)) {
                const Expr *base = index->getBase()->IgnoreParenImpCasts();
                if (!base->getType()->isArrayType()) return nullptr;    // through a pointer
                step = base;
                continue;
            }
            if (const auto *member = dyn_cast<MemberExpr>(step)) {
                if (member->isArrow()) return nullptr;
                step = member->getBase()->IgnoreParenImpCasts();
                continue;
            }
            break;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(step);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || var->getType()->isReferenceType()) return nullptr;
        return var;
    }
    bool known_index(const Expr *expr, llvm::APSInt &value) {
        if (!known_signed(expr, value)) return false;
        return value.getBitWidth() <= 64;
    }
    // the element count of the array that `base` names, 0 if unknown
    uint64_t named_array_size(const Expr *base) const {
        const Expr *plain = base->IgnoreParenImpCasts();
        const auto *array = context_.getAsConstantArrayType(plain->getType());
        if (array == nullptr) return 0;
        uint64_t size = array->getSize().getZExtValue();
        if (const auto *member = dyn_cast<MemberExpr>(plain)) {
            // a trailing array member of 0 or 1 elements may be a flexible array
            const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
            if (field == nullptr) return 0;
            const RecordDecl *record = field->getParent();
            const FieldDecl *last = nullptr;
            for (const FieldDecl *item : record->fields()) last = item;
            if (last == field) return 0;
        } else if (!isa<DeclRefExpr>(plain) && !isa<ArraySubscriptExpr>(plain)) {
            return 0;
        }
        return size;
    }
    bool unevaluated_place(const Stmt *stmt) const {
        const Stmt *outer = stmt;
        for (int depth = 0; depth < 64 && outer != nullptr; ++depth) {
            if (isa<UnaryExprOrTypeTraitExpr>(outer) || isa<CXXTypeidExpr>(outer) || isa<CXXNoexceptExpr>(outer) || isa<GenericSelectionExpr>(outer)) return true;
            auto parents = context_.getParents(*outer);
            outer = parents.empty() ? nullptr : parents[0].get<Stmt>();
        }
        return false;
    }
    void mark_at(const char *code, const Expr *expr) {
        SourceLocation place = sm_.getExpansionLoc(expr->getBeginLoc());
        if (place.isValid() && user_location(sm_, place)) add_ast_mark(code, place);
    }
    void note_batch115(const Stmt *stmt) {
        if (const auto *index = dyn_cast<ArraySubscriptExpr>(stmt)) {
            uint64_t size = named_array_size(index->getBase());
            llvm::APSInt value;
            if (size == 0 || index->getIdx()->isValueDependent() || !known_index(index->getIdx(), value)) return;
            int64_t at = value.isSigned() ? value.getSExtValue() : static_cast<int64_t>(value.getZExtValue());
            if (at >= 0 && static_cast<uint64_t>(at) < size) return;
            // `&a[N]` forms the one-past pointer without reading it
            const Stmt *user = plain_parent(index);
            if (static_cast<uint64_t>(at) == size && at >= 0) {
                if (const auto *unary = dyn_cast_or_null<UnaryOperator>(user)) {
                    if (unary->getOpcode() == UO_AddrOf) return;
                }
            }
            if (unevaluated_place(index) || index->getIdx()->getExprLoc().isMacroID()) return;
            mark_at("array_out_of_bounds", index->getIdx());
            return;
        }
        const auto *binary = dyn_cast<BinaryOperator>(stmt);
        if (binary == nullptr || binary->isValueDependent()) return;
        const Expr *left = binary->getLHS();
        const Expr *right = binary->getRHS();
        if (binary->isAdditiveOp() && binary->getType()->isPointerType()) {
            const Expr *pointer = left->getType()->isPointerType() ? left : right;
            const Expr *offset = pointer == left ? right : left;
            const auto *decay = dyn_cast<ImplicitCastExpr>(pointer->IgnoreParens());
            if (decay == nullptr || decay->getCastKind() != CK_ArrayToPointerDecay) return;
            uint64_t size = named_array_size(decay->getSubExpr());
            llvm::APSInt value;
            if (size == 0 || offset->isValueDependent() || !known_index(offset, value)) return;
            int64_t at = value.isSigned() ? value.getSExtValue() : static_cast<int64_t>(value.getZExtValue());
            if (binary->getOpcode() == BO_Sub) at = -at;
            if (at >= 0 && static_cast<uint64_t>(at) <= size) {
                if (static_cast<uint64_t>(at) < size) return;
                // one past: only a dereference is wrong
                const Stmt *user = plain_parent(binary);
                const auto *unary = dyn_cast_or_null<UnaryOperator>(user);
                if (unary == nullptr || unary->getOpcode() != UO_Deref) return;
            }
            if (unevaluated_place(binary) || offset->getExprLoc().isMacroID()) return;
            mark_at("array_out_of_bounds", offset);
            return;
        }
        if (!left->getType()->isPointerType() || !right->getType()->isPointerType()) return;
        bool difference = binary->getOpcode() == BO_Sub;
        bool order = binary->isRelationalOp();
        if (!difference && !order) return;
        const VarDecl *one = pointed_object(left);
        const VarDecl *two = pointed_object(right);
        if (one == nullptr || two == nullptr || one->getCanonicalDecl() == two->getCanonicalDecl()) return;
        // `__bss_end - __bss_start`: symbols without a definition in the unit
        // are often section bounds set by the linker
        auto defined = [](const VarDecl *var) {
            const VarDecl *head = var->getCanonicalDecl();
            return head->getDefinition() != nullptr || const_cast<VarDecl *>(head)->getActingDefinition() != nullptr;
        };
        if (!defined(one) || !defined(two)) return;
        if (binary->getOperatorLoc().isMacroID() || unevaluated_place(binary)) return;
        mark_at(difference ? "pointer_difference_objects" : "pointer_order_objects", left);
    }

    void note_batch107(const Stmt *stmt) {
        const auto *expr = dyn_cast<Expr>(stmt);
        if (expr == nullptr || expr->isValueDependent() || expr->isTypeDependent()) return;
        QualType type = expr->getType();
        if (type.isNull() || !type->isSignedIntegerType() || type->isDependentType()) return;
        unsigned width = static_cast<unsigned>(context_.getTypeSize(type));
        bool overflow = false;
        if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
            BinaryOperatorKind code = binary->getOpcode();
            if (code != BO_Add && code != BO_Sub && code != BO_Mul && code != BO_Div && code != BO_Rem) return;
            if (!binary->getLHS()->getType()->isIntegerType() || !binary->getRHS()->getType()->isIntegerType()) return;
            llvm::APSInt left;
            llvm::APSInt right;
            if (!known_signed(binary->getLHS(), left) || !known_signed(binary->getRHS(), right)) return;
            llvm::APInt one = llvm::APInt(left.isSigned() ? left.sextOrTrunc(width) : left.zextOrTrunc(width));
            llvm::APInt two = llvm::APInt(right.isSigned() ? right.sextOrTrunc(width) : right.zextOrTrunc(width));
            if ((code == BO_Div || code == BO_Rem) && two.isZero()) return;
            if (code == BO_Add) (void)one.sadd_ov(two, overflow);
            if (code == BO_Sub) (void)one.ssub_ov(two, overflow);
            if (code == BO_Mul) (void)one.smul_ov(two, overflow);
            if (code == BO_Div || code == BO_Rem) overflow = one.isMinSignedValue() && two.isAllOnes();
        } else if (const auto *unary = dyn_cast<UnaryOperator>(expr)) {
            if (unary->getOpcode() != UO_Minus) return;
            llvm::APSInt operand;
            if (!known_signed(unary->getSubExpr(), operand)) return;
            llvm::APInt one = llvm::APInt(operand.isSigned() ? operand.sextOrTrunc(width) : operand.zextOrTrunc(width));
            overflow = one.isMinSignedValue();
        } else {
            return;
        }
        if (!overflow) return;
        SourceLocation place = sm_.getExpansionLoc(expr->getBeginLoc());
        if (!place.isValid() || !user_location(sm_, place)) return;
        if (expr->getExprLoc().isMacroID() && sm_.isInSystemHeader(sm_.getSpellingLoc(expr->getExprLoc()))) return;
        add_ast_mark("signed_overflow", place);
    }

    void note_batch103(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (library_callee(call, {"tss_create"}) != nullptr && call->getNumArgs() == 2) {
            const auto *address = dyn_cast<UnaryOperator>(call->getArg(0)->IgnoreParenImpCasts());
            const VarDecl *key = address != nullptr && address->getOpcode() == UO_AddrOf ? pointer_var(address->getSubExpr()) : nullptr;
            const Expr *destructor = call->getArg(1);
            if (key != nullptr && destructor->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull))
                tss_without_destructor_[key] = destructor->getBeginLoc();
        } else if (library_callee(call, {"tss_set"}) != nullptr && call->getNumArgs() == 2) {
            const VarDecl *key = pointer_var(call->getArg(0));
            const auto *value = dyn_cast<CallExpr>(call->getArg(1)->IgnoreParenCasts());
            if (key != nullptr && library_callee(value, {"malloc", "calloc", "realloc", "strdup", "aligned_alloc"}) != nullptr)
                tss_allocated_.insert(key);
        }
    }

    // OC-0436: a path checked with access() or a trial fopen whose result
    // decides whether the same path is then opened by name (mark
    // checked_file_open at the open). Opens with fopen "x" or O_EXCL are left
    // out; stat and lstat checks are OC-0458.
    std::string race_path_key(const Expr *arg) {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (const auto *text = dyn_cast<StringLiteral>(plain)) {
            return text->getCharByteWidth() == 1 ? "s:" + text->getString().str() : std::string();
        }
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->getType()->isPointerType()) return std::string();
        if (var->hasLocalStorage() && mutated_in_function(var)) return std::string();
        if (!var->hasLocalStorage() && !var->getType().isConstQualified()) return std::string();
        std::ostringstream key;
        key << "v:" << static_cast<const void *>(var);
        return key.str();
    }
    // the statement whose condition holds `inner` (if, while, ?:)
    const Stmt *deciding_statement(const Stmt *inner) const {
        std::vector<const Stmt *> chain = stmt_chain(inner);
        for (size_t at = 1; at < chain.size(); ++at) {
            const Stmt *below = chain[at - 1];
            if (const auto *branch = dyn_cast<IfStmt>(chain[at])) {
                if (branch->getCond() == below) return branch;
                return nullptr;
            }
            if (const auto *loop = dyn_cast<WhileStmt>(chain[at])) return loop->getCond() == below ? loop : nullptr;
            if (const auto *pick = dyn_cast<ConditionalOperator>(chain[at])) {
                if (pick->getCond() == below) return pick;
            }
            if (isa<CompoundStmt>(chain[at])) return nullptr;
        }
        return nullptr;
    }
    // a branch that always leaves (return, goto, noreturn call ...)
    static bool leaving_branch(const Stmt *branch) {
        if (branch == nullptr) return false;
        if (const auto *block = dyn_cast<CompoundStmt>(branch)) return block->body_back() != nullptr && ends_flow(block->body_back());
        return ends_flow(branch);
    }
    bool holds_stmt(const Stmt *outer, const Stmt *inner) const {
        std::vector<const Stmt *> chain = stmt_chain(inner);
        return std::find(chain.begin(), chain.end(), outer) != chain.end();
    }
    // whether the deciding statement selects the open: it holds the open in a
    // branch, or it is an if before the open with a branch that leaves
    bool decides_open(const Stmt *decider, const CallExpr *open) const {
        if (decider == nullptr) return false;
        if (holds_stmt(decider, open)) return true;
        const auto *branch = dyn_cast<IfStmt>(decider);
        if (branch == nullptr || !sequenced_before(branch, statement_anchor(open))) return false;
        return leaving_branch(branch->getThen()) || leaving_branch(branch->getElse());
    }
    // a FILE * that is only tested and closed (a trial open)
    bool trial_only(const VarDecl *file, const FunctionDecl *fn) const {
        std::vector<const Stmt *> scan{fn->getBody()};
        while (!scan.empty()) {
            const Stmt *stmt = scan.back();
            scan.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                if (ref->getDecl() != file) continue;
                const Stmt *user = plain_parent(ref);
                if (user == nullptr) return false;
                if (const auto *call = dyn_cast<CallExpr>(user)) {
                    if (library_callee(call, {"fclose"}) == nullptr) return false;
                    continue;
                }
                if (const auto *binary = dyn_cast<BinaryOperator>(user)) {
                    if (binary->isEqualityOp()) continue;
                    if (binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParenImpCasts() == ref) continue;
                    return false;
                }
                if (const auto *unary = dyn_cast<UnaryOperator>(user)) {
                    if (unary->getOpcode() == UO_LNot) continue;
                    return false;
                }
                if (isa<IfStmt>(user) || isa<WhileStmt>(user) || isa<ConditionalOperator>(user)) continue;
                return false;
            }
            for (const Stmt *child : stmt->children()) scan.push_back(child);
        }
        return true;
    }
    // the declaration statement of an initialiser (where stmt_chain stops)
    const Stmt *statement_anchor(const Stmt *stmt) const {
        DynTypedNode node = DynTypedNode::create(*stmt);
        for (int depth = 0; depth < 256; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return stmt;
            if (parents[0].get<VarDecl>() != nullptr) {
                auto decls = context_.getParents(parents[0]);
                const Stmt *group = decls.size() == 1 ? decls[0].get<DeclStmt>() : nullptr;
                return group != nullptr ? group : stmt;
            }
            if (parents[0].get<Stmt>() == nullptr) return stmt;
            node = parents[0];
        }
        return stmt;
    }
    void note_batch105_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<const CallExpr *> checks;
        std::vector<const CallExpr *> opens;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                if (library_callee(call, {"access", "eaccess", "euidaccess"}) != nullptr && call->getNumArgs() == 2) checks.push_back(call);
                if (library_callee(call, {"fopen", "fopen64", "freopen", "open", "open64", "creat", "creat64"}) != nullptr && call->getNumArgs() >= 2) opens.push_back(call);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (opens.size() < (checks.empty() ? 2U : 1U)) return;
        // trial opens: an fopen for reading whose result is tested
        for (const CallExpr *open : opens) {
            if (library_callee(open, {"fopen", "fopen64"}) == nullptr) continue;
            const auto *mode = dyn_cast<StringLiteral>(open->getArg(1)->IgnoreParenImpCasts());
            if (mode == nullptr || mode->getCharByteWidth() != 1 || !mode->getString().starts_with("r")) continue;
            checks.push_back(open);
        }
        std::set<const CallExpr *> marked;
        for (const CallExpr *check : checks) {
            std::string key = race_path_key(check->getArg(0));
            if (key.empty()) continue;
            std::vector<const Stmt *> deciders;
            if (const Stmt *direct = deciding_statement(check)) deciders.push_back(direct);
            // the result stored in a local and tested later
            const VarDecl *result = nullptr;
            const Stmt *holder = plain_parent(check);
            if (const auto *store = dyn_cast_or_null<BinaryOperator>(holder)) {
                if (store->getOpcode() == BO_Assign && store->getRHS()->IgnoreParenCasts() == check) result = pointer_var(store->getLHS());
                if (result == nullptr && store->getOpcode() == BO_Assign && store->getRHS()->IgnoreParenCasts() == check) {
                    const auto *ref = dyn_cast<DeclRefExpr>(store->getLHS()->IgnoreParenImpCasts());
                    result = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                }
            }
            for (const Stmt *at = check; at != nullptr && result == nullptr;) {
                const Stmt *next = nullptr;
                for (const DynTypedNode &parent : context_.getParents(*at)) {
                    if (const auto *var = parent.get<VarDecl>()) result = var;
                    const Stmt *up = parent.get<Stmt>();
                    if (up != nullptr && (isa<ParenExpr>(up) || isa<ImplicitCastExpr>(up) || isa<CStyleCastExpr>(up))) next = up;
                }
                at = next;
            }
            if (result != nullptr && check != nullptr && library_callee(check, {"fopen", "fopen64"}) != nullptr && !trial_only(result, fn)) continue;
            if (result == nullptr && library_callee(check, {"fopen", "fopen64"}) != nullptr) continue;
            if (result != nullptr && result->hasLocalStorage()) {
                std::vector<const Stmt *> scan{fn->getBody()};
                while (!scan.empty()) {
                    const Stmt *stmt = scan.back();
                    scan.pop_back();
                    if (stmt == nullptr) continue;
                    if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                        if (ref->getDecl() == result && sequenced_before(statement_anchor(check), ref)) {
                            if (const Stmt *tested = deciding_statement(ref)) deciders.push_back(tested);
                        }
                    }
                    for (const Stmt *child : stmt->children()) scan.push_back(child);
                }
            }
            if (deciders.empty()) continue;
            for (const CallExpr *open : opens) {
                if (open == check || marked.count(open) > 0 || race_path_key(open->getArg(0)) != key) continue;
                if (!sequenced_before(statement_anchor(check), statement_anchor(open))) continue;
                if (const auto *mode = dyn_cast<StringLiteral>(open->getArg(1)->IgnoreParenImpCasts())) {
                    if (mode->getCharByteWidth() == 1 && mode->getString().contains('x')) continue;
                }
                if (expansion_text(open->getArg(1)).find("O_EXCL") != std::string::npos) continue;
                bool decided = false;
                for (const Stmt *decider : deciders) {
                    if (decides_open(decider, open)) decided = true;
                }
                if (!decided) continue;
                SourceLocation place = sm_.getExpansionLoc(open->getBeginLoc());
                if (!place.isValid() || !user_location(sm_, place)) continue;
                marked.insert(open);
                add_ast_mark("checked_file_open", place);
            }
        }
    }

    // OC-0438: a call of sqrt, log, log10, log2, acos or asin whose argument
    // may be outside the domain (mark math_domain at the argument). Known in
    // range: constants in the domain, unsigned values, squares, sums and
    // products of such values, fabs/hypot/sqrt/exp results, unchanged locals
    // initialised so. Checked: the function compares an object of the argument,
    // passes it to a clamp/min/max function, or reads errno or fetestexcept.
    static int math_domain_kind(const CallExpr *call) {
        if (library_callee(call, {"sqrt", "sqrtf", "sqrtl"}) != nullptr) return 1;
        if (library_callee(call, {"log", "logf", "logl", "log10", "log10f", "log10l", "log2", "log2f", "log2l"}) != nullptr) return 2;
        if (library_callee(call, {"acos", "acosf", "acosl", "asin", "asinf", "asinl"}) != nullptr) return 3;
        return 0;
    }
    // 2 positive, 1 not negative, 0 unknown
    int sign_level(const Expr *expr, int depth) {
        if (expr == nullptr || depth > 12) return 0;
        const Expr *plain = expr->IgnoreParenCasts();
        if (plain->getType()->isUnsignedIntegerType() || plain->getType()->isBooleanType()) return 1;
        Expr::EvalResult result;
        if (!plain->isValueDependent() && plain->EvaluateAsRValue(result, context_) && (result.Val.isFloat() || result.Val.isInt())) {
            double value = result.Val.isFloat() ? result.Val.getFloat().convertToDouble() : static_cast<double>(result.Val.getInt().getSExtValue());
            if (value > 0.0) return 2;
            return value == 0.0 ? 1 : 0;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            int left = sign_level(binary->getLHS(), depth + 1);
            int right = sign_level(binary->getRHS(), depth + 1);
            if (binary->getOpcode() == BO_Mul) {
                if (spelled_same(binary->getLHS(), binary->getRHS())) return 1;
                return std::min(left, right);
            }
            if (binary->getOpcode() == BO_Div) return std::min(left, right);
            if (binary->getOpcode() == BO_Add) return std::min(left, right) == 0 ? 0 : std::max(left, right);
            if (binary->getOpcode() == BO_Comma) return right;
            return 0;
        }
        if (const auto *pick = dyn_cast<ConditionalOperator>(plain)) return std::min(sign_level(pick->getTrueExpr(), depth + 1), sign_level(pick->getFalseExpr(), depth + 1));
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            if (library_callee(call, {"exp", "expf", "expl", "exp2", "exp2f", "exp2l", "cosh", "coshf", "coshl"}) != nullptr) return 2;
            if (library_callee(call, {"fabs", "fabsf", "fabsl", "abs", "labs", "llabs", "hypot", "hypotf", "hypotl", "sqrt", "sqrtf", "sqrtl"}) != nullptr) return 1;
            if (library_callee(call, {"fmax", "fmaxf", "fmaxl"}) != nullptr && call->getNumArgs() == 2)
                return std::max(sign_level(call->getArg(0), depth + 1), sign_level(call->getArg(1), depth + 1));
            if (library_callee(call, {"pow", "powf", "powl"}) != nullptr && call->getNumArgs() == 2) {
                __int128 power = 0;
                if (literal_value(call->getArg(1), power) && power % 2 == 0) return 1;
                double real = 0.0;
                if (const auto *number = dyn_cast<FloatingLiteral>(call->getArg(1)->IgnoreParenImpCasts())) real = number->getValueAsApproximateDouble();
                if (real != 0.0 && real == 2.0 * static_cast<double>(static_cast<long long>(real / 2.0))) return 1;
                return sign_level(call->getArg(0), depth + 1) == 2 ? 2 : 0;
            }
            return 0;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            const auto *var = dyn_cast<VarDecl>(ref->getDecl());
            if (var == nullptr || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || var->getInit() == nullptr) return 0;
            if (var->getType().isVolatileQualified()) return 0;
            if (mutated_in_function(var)) return written_sign_level(var, depth + 1);
            return sign_level(var->getInit(), depth + 1);
        }
        return 0;
    }
    // A changed local of arithmetic type whose every write keeps the sign: its
    // initialiser, `= e`, `+= e` and `*= e` with a known sign, `/= e` with a
    // positive e, and ++ (a sum of squares: `norm = 0; norm += x * x;`).  Any
    // other use than reading it (its address, a reference to it, --) gives 0.
    int written_sign_level(const VarDecl *var, int depth) {
        if (depth > 12 || !var->getType()->isArithmeticType() || written_sign_busy_.count(var) != 0) return 0;
        const auto *fn = dyn_cast_or_null<FunctionDecl>(var->getParentFunctionOrMethod());
        if (fn == nullptr || fn->getBody() == nullptr) return 0;
        written_sign_busy_.insert(var);
        int level = sign_level(var->getInit(), depth);
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty() && level > 0) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            for (const Stmt *child : stmt->children()) work.push_back(child);
            const auto *ref = dyn_cast<DeclRefExpr>(stmt);
            if (ref == nullptr || ref->getDecl() != var) continue;
            auto parents = context_.getParents(*ref);
            const Stmt *parent = parents.size() == 1 ? parents[0].get<Stmt>() : nullptr;
            while (const auto *paren = dyn_cast_or_null<ParenExpr>(parent)) {
                auto up = context_.getParents(*paren);
                parent = up.size() == 1 ? up[0].get<Stmt>() : nullptr;
            }
            if (const auto *cast = dyn_cast_or_null<ImplicitCastExpr>(parent); cast != nullptr && cast->getCastKind() == CK_LValueToRValue) continue;
            if (const auto *unary = dyn_cast_or_null<UnaryOperator>(parent); unary != nullptr && unary->isIncrementOp()) continue;
            const auto *binary = dyn_cast_or_null<BinaryOperator>(parent);
            if (binary == nullptr || !binary->isAssignmentOp() || binary->getLHS()->IgnoreParens() != ref) { level = 0; break; }
            int value = sign_level(binary->getRHS(), depth);
            switch (binary->getOpcode()) {
            case BO_Assign: level = std::min(level, value); break;
            case BO_AddAssign: if (value == 0) level = 0; break;
            case BO_MulAssign: level = std::min(level, value); break;
            case BO_DivAssign: if (value < 2) level = 0; break;
            default: level = 0; break;
            }
        }
        written_sign_busy_.erase(var);
        return level;
    }
    std::set<const VarDecl *> written_sign_busy_;
    // No side effect: also the subscript operator of a standard container
    // (buf[d] on a std::vector) with operands free of side effects.
    bool effect_free(const Expr *expr) const {
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (const auto *call = dyn_cast<CXXOperatorCallExpr>(plain); call != nullptr && call->getOperator() == OO_Subscript) {
            const auto *method = dyn_cast_or_null<CXXMethodDecl>(call->getDirectCallee());
            if (method == nullptr || !in_std_library(method->getDeclContext())) return false;
            for (const Expr *arg : call->arguments()) {
                if (!effect_free(arg)) return false;
            }
            return true;
        }
        return !plain->HasSideEffects(context_);
    }
    bool spelled_same(const Expr *left, const Expr *right) const {
        if (!effect_free(left) || !effect_free(right)) return false;
        llvm::FoldingSetNodeID one;
        llvm::FoldingSetNodeID two;
        left->IgnoreParenImpCasts()->Profile(one, context_, true);
        right->IgnoreParenImpCasts()->Profile(two, context_, true);
        return one == two;
    }
    void note_batch106_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<const CallExpr *> calls;
        std::set<const ValueDecl *> compared;
        bool error_checked = false;
        std::vector<const Stmt *> work{fn->getBody()};
        auto note_objects = [&](const Expr *expr) {
            std::vector<const Stmt *> inner{expr};
            while (!inner.empty()) {
                const Stmt *here = inner.back();
                inner.pop_back();
                if (here == nullptr) continue;
                if (const auto *ref = dyn_cast<DeclRefExpr>(here)) compared.insert(ref->getDecl());
                if (const auto *member = dyn_cast<MemberExpr>(here)) compared.insert(member->getMemberDecl());
                for (const Stmt *child : here->children()) inner.push_back(child);
            }
        };
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                if (math_domain_kind(call) != 0 && call->getNumArgs() == 1) calls.push_back(call);
                if (library_callee(call, {"fetestexcept"}) != nullptr) error_checked = true;
                const FunctionDecl *callee = call->getDirectCallee();
                std::string name = callee != nullptr && callee->getIdentifier() != nullptr ? callee->getName().lower() : std::string();
                if (name.find("clamp") != std::string::npos || name.find("min") != std::string::npos || name.find("max") != std::string::npos || name.find("saturate") != std::string::npos) {
                    for (const Expr *arg : call->arguments()) note_objects(arg);
                }
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isComparisonOp()) {
                    note_objects(binary->getLHS());
                    note_objects(binary->getRHS());
                }
            }
            if (const auto *expr = dyn_cast<Expr>(stmt)) {
                if (is_errno(expr)) error_checked = true;
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        // objects that compared locals were computed from (`d = q*q + p` and
        // `if (d >= 0)` also checks p and q)
        for (int round = 0; round < 4; ++round) {
            std::set<const ValueDecl *> more;
            for (const ValueDecl *decl : compared) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || !var->hasLocalStorage() || var->getInit() == nullptr || mutated_in_function(var)) continue;
                std::vector<const Stmt *> inner{var->getInit()};
                while (!inner.empty()) {
                    const Stmt *here = inner.back();
                    inner.pop_back();
                    if (here == nullptr) continue;
                    if (const auto *ref = dyn_cast<DeclRefExpr>(here)) more.insert(ref->getDecl());
                    for (const Stmt *child : here->children()) inner.push_back(child);
                }
            }
            size_t before = compared.size();
            compared.insert(more.begin(), more.end());
            if (compared.size() == before) break;
        }
        for (const CallExpr *call : calls) {
            const Expr *arg = call->getArg(0);
            int kind = math_domain_kind(call);
            SourceLocation place = sm_.getExpansionLoc(arg->getBeginLoc());
            if (!place.isValid() || !user_location(sm_, place)) continue;
            if (call->getBeginLoc().isMacroID() && sm_.isInSystemHeader(sm_.getSpellingLoc(call->getBeginLoc()))) continue;
            Expr::EvalResult result;
            if (!arg->isValueDependent() && arg->EvaluateAsRValue(result, context_) && (result.Val.isFloat() || result.Val.isInt())) {
                double value = result.Val.isFloat() ? result.Val.getFloat().convertToDouble() : static_cast<double>(result.Val.getInt().getSExtValue());
                bool outside = (kind == 1 && value < 0.0) || (kind == 2 && value <= 0.0) || (kind == 3 && (value < -1.0 || value > 1.0));
                if (outside) add_ast_mark("math_domain", place);
                continue;
            }
            if (error_checked) continue;
            int level = sign_level(arg, 0);
            if ((kind == 1 && level >= 1) || (kind == 2 && level == 2)) continue;
            bool checked = false;
            std::vector<const Stmt *> inner{arg};
            while (!inner.empty()) {
                const Stmt *here = inner.back();
                inner.pop_back();
                if (here == nullptr) continue;
                if (const auto *ref = dyn_cast<DeclRefExpr>(here)) checked = checked || compared.count(ref->getDecl()) > 0;
                if (const auto *member = dyn_cast<MemberExpr>(here)) checked = checked || compared.count(member->getMemberDecl()) > 0;
                for (const Stmt *child : here->children()) inner.push_back(child);
            }
            if (checked) continue;
            add_ast_mark("math_domain", place);
        }
    }

    // OC-0172: a local pointer that holds memory or a stream obtained in the
    // function (malloc, calloc, strdup, fopen, tmpfile, opendir ...) on every
    // path to a return that neither releases nor returns it (mark
    // unreleased_resource at the return, or at the closing brace). A must-
    // analysis over the CFG: one path without the resource keeps it silent.
    // Pointers used in any other way (stored, copied, passed to own functions,
    // realloc) are not followed.
    static bool acquiring_call(const Expr *expr) {
        const auto *call = dyn_cast_or_null<CallExpr>(expr != nullptr ? expr->IgnoreParenCasts() : nullptr);
        return library_callee(call, {"malloc", "calloc", "aligned_alloc", "strdup", "strndup", "fopen", "fopen64", "tmpfile", "fdopen", "opendir", "fdopendir", "popen"}) != nullptr;
    }
    static const CallExpr *releasing_call(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (library_callee(call, {"free", "fclose", "closedir", "pclose"}) == nullptr || call->getNumArgs() != 1) return nullptr;
        return call;
    }
    // whether every use of `var` is one that the analysis follows
    bool followed_resource(const VarDecl *var, const FunctionDecl *fn) {
        std::vector<const Stmt *> scan{fn->getBody()};
        while (!scan.empty()) {
            const Stmt *stmt = scan.back();
            scan.pop_back();
            if (stmt == nullptr) continue;
            for (const Stmt *child : stmt->children()) scan.push_back(child);
            const auto *ref = dyn_cast<DeclRefExpr>(stmt);
            if (ref == nullptr || ref->getDecl() != var) continue;
            if (ref->refersToEnclosingVariableOrCapture()) return false;
            const Stmt *below = ref;
            const Stmt *user = plain_parent(ref);
            while (user != nullptr && isa<CStyleCastExpr>(user)) {
                below = user;
                user = plain_parent(user);
            }
            if (user == nullptr) return false;
            if (const auto *binary = dyn_cast<BinaryOperator>(user)) {
                if (binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParenImpCasts() == ref) continue;
                if (binary->isComparisonOp() || binary->isLogicalOp()) continue;
                return false;
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(user)) {
                if (unary->getOpcode() == UO_LNot || unary->getOpcode() == UO_Deref) continue;
                return false;
            }
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(user)) {
                if (index->getBase()->IgnoreParenImpCasts() == ref) continue;
                return false;
            }
            if (const auto *member = dyn_cast<MemberExpr>(user)) {
                if (member->isArrow()) continue;
                return false;
            }
            if (isa<IfStmt>(user) || isa<WhileStmt>(user) || isa<ForStmt>(user) || isa<DoStmt>(user) || isa<ReturnStmt>(user) || isa<UnaryExprOrTypeTraitExpr>(user)) continue;
            if (const auto *pick = dyn_cast<ConditionalOperator>(user)) {
                if (pick->getCond()->IgnoreParenImpCasts() == ref) continue;
                return false;
            }
            if (const auto *call = dyn_cast<CallExpr>(user)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee == nullptr || !sm_.isInSystemHeader(sm_.getSpellingLoc(callee->getLocation()))) return false;
                if (library_callee(call, {"realloc", "reallocarray", "setvbuf", "setbuf", "putenv", "tss_set", "pthread_setspecific", "thrd_create", "pthread_create", "freopen", "atexit"}) != nullptr) return false;
                bool argument = false;
                for (const Expr *arg : call->arguments()) argument = argument || arg->IgnoreParenCasts() == cast<Expr>(below)->IgnoreParenCasts() || arg == below;
                if (argument) continue;
                return false;
            }
            return false;
        }
        return true;
    }
    void resource_step(const Stmt *stmt, NullSet &held, const NullSet &tracked, bool report, std::set<SourceLocation> &marked) {
        if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || tracked.count(var) == 0) continue;
                if (acquiring_call(var->getInit())) held.insert(var);
                else held.erase(var);
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() != BO_Assign) return;
            const VarDecl *var = pointer_var(binary->getLHS());
            if (var == nullptr || tracked.count(var) == 0) return;
            if (acquiring_call(binary->getRHS())) held.insert(var);
            else held.erase(var);
            return;
        }
        if (const CallExpr *call = releasing_call(stmt)) {
            if (const VarDecl *var = pointer_var(call->getArg(0)->IgnoreParenCasts())) held.erase(var);
            return;
        }
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) {
            if (back->getRetValue() != nullptr) {
                if (const VarDecl *var = pointer_var(back->getRetValue()->IgnoreParenCasts())) held.erase(var);
            }
            if (held.empty() || !report) return;
            const Stmt *at = back->getRetValue() != nullptr ? static_cast<const Stmt *>(back->getRetValue()) : back;
            SourceLocation place = sm_.getExpansionLoc(at->getBeginLoc());
            if (!place.isValid() || !user_location(sm_, place) || marked.count(place) > 0) return;
            marked.insert(place);
            add_ast_mark("unreleased_resource", place);
        }
    }
    void note_batch108_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        NullSet candidates;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<MSAsmStmt>(stmt) || isa<CXXTryStmt>(stmt) || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return;
            if (library_callee(dyn_cast<CallExpr>(stmt), {"setjmp", "_setjmp", "sigsetjmp", "longjmp", "vfork"}) != nullptr) return;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var != nullptr && var->hasLocalStorage() && var->getType()->isPointerType() && !var->getType().isVolatileQualified() && acquiring_call(var->getInit())) candidates.insert(var);
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->getOpcode() == BO_Assign && acquiring_call(binary->getRHS())) {
                    const VarDecl *var = pointer_var(binary->getLHS());
                    if (var != nullptr && var->hasLocalStorage() && !isa<ParmVarDecl>(var) && !var->getType().isVolatileQualified()) candidates.insert(var);
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        NullSet tracked;
        for (const VarDecl *var : candidates) {
            if (followed_resource(var, fn)) tracked.insert(var);
        }
        if (tracked.empty()) return;
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.PruneTriviallyFalseEdges = false;
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return;
        std::vector<std::optional<NullSet>> exits(cfg->getNumBlockIDs());
        auto entry_state = [&](const CFGBlock *block, NullSet &state) {
            if (block == &cfg->getEntry()) return true;
            bool any = false;
            for (const CFGBlock::AdjacentBlock &pred : block->preds()) {
                const CFGBlock *from = pred.getReachableBlock();
                if (from == nullptr || !exits[from->getBlockID()].has_value()) continue;
                unsigned index = 0;
                for (const CFGBlock::AdjacentBlock &succ : from->succs()) {
                    if (succ.getReachableBlock() == block) {
                        NullSet edge = *exits[from->getBlockID()];
                        NullSet null_here;
                        null_edge(from, index, null_here, tracked);
                        for (const VarDecl *var : null_here) edge.erase(var);
                        if (!any) {
                            state = std::move(edge);
                            any = true;
                        } else {
                            NullSet both;
                            for (const VarDecl *var : state) {
                                if (edge.count(var) > 0) both.insert(var);
                            }
                            state = std::move(both);
                        }
                    }
                    ++index;
                }
            }
            return any;
        };
        std::set<SourceLocation> marked;
        auto run_block = [&](const CFGBlock *block, NullSet &state, bool report) {
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) resource_step(item->getStmt(), state, tracked, report, marked);
            }
        };
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            NullSet state;
            if (!entry_state(block, state)) continue;
            run_block(block, state, false);
            std::optional<NullSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;
        for (const CFGBlock *block : *cfg) {
            NullSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            run_block(block, state, true);
            // falling off the end of the body
            bool to_exit = false;
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) to_exit = to_exit || succ.getReachableBlock() == &cfg->getExit();
            bool returns = false;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) returns = returns || ends_flow(item->getStmt());
            }
            if (to_exit && !returns && !state.empty()) {
                const auto *body = dyn_cast<CompoundStmt>(fn->getBody());
                SourceLocation place = body != nullptr ? sm_.getExpansionLoc(body->getRBracLoc()) : SourceLocation();
                if (place.isValid() && user_location(sm_, place) && marked.count(place) == 0) {
                    marked.insert(place);
                    add_ast_mark("unreleased_resource", place);
                }
            }
        }
    }

    // OC-0461: a descriptor or stream opened before fork in the function that
    // the child branch (`if (pid == 0)` that ends in _exit, exit or exec) and the
    // parent side (its else branch or the statements after it) both use for
    // I/O before closing it (mark shared_after_fork at the child's use).
    static bool opening_call(const Expr *expr) {
        const auto *call = dyn_cast_or_null<CallExpr>(expr != nullptr ? expr->IgnoreParenCasts() : nullptr);
        return library_callee(call, {"open", "open64", "openat", "creat", "fopen", "fopen64", "fdopen"}) != nullptr;
    }
    static bool io_call(const CallExpr *call) {
        return library_callee(call, {"read", "write", "pread", "pwrite", "readv", "writev", "lseek", "send", "recv", "fprintf", "vfprintf", "fputs",
                                     "fputc", "putc", "fwrite", "fread", "fgets", "fgetc", "getc", "fscanf", "fseek", "ftell", "fflush", "rewind",
                                     "ftruncate", "fsync"}) != nullptr;
    }
    static bool closing_call(const CallExpr *call) { return library_callee(call, {"close", "fclose"}) != nullptr; }
    // the first I/O use of `var` in `region` before a close (nullptr if none)
    const Expr *first_io_use(const Stmt *region, const VarDecl *var) const {
        std::vector<const CallExpr *> calls;
        std::vector<const Stmt *> work{region};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) calls.push_back(call);
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        std::sort(calls.begin(), calls.end(), [&](const CallExpr *one, const CallExpr *two) {
            return sm_.isBeforeInTranslationUnit(one->getBeginLoc(), two->getBeginLoc());
        });
        for (const CallExpr *call : calls) {
            bool uses = false;
            const Expr *at = nullptr;
            for (const Expr *arg : call->arguments()) {
                const auto *ref = dyn_cast<DeclRefExpr>(arg->IgnoreParenCasts());
                if (ref != nullptr && ref->getDecl() == var) {
                    uses = true;
                    at = ref;
                }
            }
            if (!uses) continue;
            if (closing_call(call)) return nullptr;
            if (io_call(call)) return at;
        }
        return nullptr;
    }
    // the branch of `test` taken in the child (`pid == 0`, `!pid`, `pid != 0`)
    static int child_branch(const Expr *cond, const VarDecl *pid) {
        const Expr *plain = cond->IgnoreParenImpCasts();
        bool flip = false;
        while (const auto *negate = dyn_cast<UnaryOperator>(plain)) {
            if (negate->getOpcode() != UO_LNot) break;
            flip = !flip;
            plain = negate->getSubExpr()->IgnoreParenImpCasts();
        }
        int when_zero = -1;
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) {
            if (ref->getDecl() == pid) when_zero = 1;
        } else if (const auto *compare = dyn_cast<BinaryOperator>(plain)) {
            __int128 value = -1;
            const auto *ref = dyn_cast<DeclRefExpr>(compare->getLHS()->IgnoreParenImpCasts());
            if (compare->isEqualityOp() && ref != nullptr && ref->getDecl() == pid && literal_value(compare->getRHS(), value) && value == 0) {
                when_zero = compare->getOpcode() == BO_EQ ? 0 : 1;
            }
        }
        if (when_zero < 0) return -1;
        // 0: then is the child, 1: else is the child
        return flip ? 1 - when_zero : when_zero;
    }
    void note_batch112_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<std::pair<const VarDecl *, const Stmt *>> opened;
        std::vector<std::pair<const VarDecl *, const Stmt *>> forks;
        std::vector<const IfStmt *> tests;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var == nullptr || !var->hasLocalStorage()) continue;
                    if (opening_call(var->getInit())) opened.push_back({var, group});
                    if (library_callee(dyn_cast_or_null<CallExpr>(var->getInit() != nullptr ? var->getInit()->IgnoreParenCasts() : nullptr), {"fork"}) != nullptr) forks.push_back({var, group});
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->getOpcode() == BO_Assign) {
                    const auto *ref = dyn_cast<DeclRefExpr>(binary->getLHS()->IgnoreParenImpCasts());
                    const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                    if (var != nullptr && var->hasLocalStorage()) {
                        if (opening_call(binary->getRHS())) opened.push_back({var, binary});
                        if (library_callee(dyn_cast<CallExpr>(binary->getRHS()->IgnoreParenCasts()), {"fork"}) != nullptr) forks.push_back({var, binary});
                    }
                }
            } else if (const auto *test = dyn_cast<IfStmt>(stmt)) {
                tests.push_back(test);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (opened.empty() || forks.empty()) return;
        for (const auto &fork : forks) {
            for (const IfStmt *test : tests) {
                int side = child_branch(test->getCond(), fork.first);
                if (side < 0 || !sequenced_before(statement_anchor(fork.second), test)) continue;
                const Stmt *child = side == 0 ? test->getThen() : test->getElse();
                const Stmt *other = side == 0 ? test->getElse() : test->getThen();
                if (child == nullptr) continue;
                bool leaves = leaving_branch(child);
                for (const auto &open : opened) {
                    if (!sequenced_before(statement_anchor(open.second), statement_anchor(fork.second))) continue;
                    const Expr *in_child = first_io_use(child, open.first);
                    if (in_child == nullptr) continue;
                    const Expr *in_parent = other != nullptr ? first_io_use(other, open.first) : nullptr;
                    if (in_parent == nullptr && leaves) {
                        // statements after the test in the same block
                        auto parents = context_.getParents(*test);
                        const auto *block = parents.size() == 1 ? parents[0].get<CompoundStmt>() : nullptr;
                        if (block != nullptr) {
                            bool after = false;
                            for (const Stmt *item : block->body()) {
                                if (item == test) {
                                    after = true;
                                    continue;
                                }
                                if (!after) continue;
                                const Expr *use = first_io_use(item, open.first);
                                if (use != nullptr) {
                                    in_parent = use;
                                    break;
                                }
                                bool closes = false;
                                std::vector<const Stmt *> scan{item};
                                while (!scan.empty() && !closes) {
                                    const Stmt *here = scan.back();
                                    scan.pop_back();
                                    if (here == nullptr) continue;
                                    if (const auto *call = dyn_cast<CallExpr>(here)) {
                                        if (closing_call(call)) {
                                            for (const Expr *arg : call->arguments()) {
                                                const auto *ref = dyn_cast<DeclRefExpr>(arg->IgnoreParenCasts());
                                                closes = closes || (ref != nullptr && ref->getDecl() == open.first);
                                            }
                                        }
                                    }
                                    for (const Stmt *next : here->children()) scan.push_back(next);
                                }
                                if (closes) break;
                            }
                        }
                    }
                    if (in_parent == nullptr) continue;
                    SourceLocation place = sm_.getExpansionLoc(in_child->getBeginLoc());
                    if (place.isValid() && user_location(sm_, place)) add_ast_mark("shared_after_fork", place);
                }
            }
        }
    }

    // OC-0239: the result of a library call that reports failure in its value
    // (fopen, malloc, open, socket ...) stored in a local that the function
    // never tests: no comparison, no `!`, no condition, and the local is not
    // returned, copied, stored or given to a project function (mark
    // untested_error at the call).
    static bool error_result_call(const Expr *expr) {
        const auto *call = dyn_cast_or_null<CallExpr>(expr != nullptr ? expr->IgnoreParenCasts() : nullptr);
        return library_callee(call, {"fopen", "fopen64", "freopen", "tmpfile", "fdopen", "popen", "opendir", "fdopendir", "malloc", "calloc",
                                     "realloc", "aligned_alloc", "strdup", "strndup", "open", "open64", "openat", "creat", "socket", "accept",
                                     "accept4", "dup", "dup2", "mkstemp", "fork"}) != nullptr;
    }
    // whether some use of `var` tests it or hands it on
    bool tested_or_handed(const VarDecl *var, const FunctionDecl *fn) {
        std::vector<const Stmt *> scan{fn->getBody()};
        while (!scan.empty()) {
            const Stmt *stmt = scan.back();
            scan.pop_back();
            if (stmt == nullptr) continue;
            for (const Stmt *child : stmt->children()) scan.push_back(child);
            const auto *ref = dyn_cast<DeclRefExpr>(stmt);
            if (ref == nullptr || ref->getDecl() != var) continue;
            if (ref->refersToEnclosingVariableOrCapture()) return true;
            const Stmt *below = ref;
            const Stmt *user = plain_parent(ref);
            while (user != nullptr && isa<CStyleCastExpr>(user)) {
                below = user;
                user = plain_parent(user);
            }
            if (user == nullptr) return true;
            if (const auto *binary = dyn_cast<BinaryOperator>(user)) {
                if (binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParenImpCasts() == ref) continue;
                if (binary->isAdditiveOp() || binary->isMultiplicativeOp()) continue;
                return true;    // comparisons, logic, copies, compound assignments
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(user)) {
                if (unary->getOpcode() == UO_Deref) continue;
                return true;
            }
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(user)) {
                if (index->getBase()->IgnoreParenImpCasts() == ref) continue;
                return true;
            }
            if (const auto *member = dyn_cast<MemberExpr>(user)) {
                if (member->isArrow()) continue;
                return true;
            }
            if (isa<UnaryExprOrTypeTraitExpr>(user)) continue;
            if (const auto *call = dyn_cast<CallExpr>(user)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee == nullptr || !sm_.isInSystemHeader(sm_.getSpellingLoc(callee->getLocation()))) return true;
                (void)below;
                continue;
            }
            return true;    // conditions, returns, initialisers of other objects ...
        }
        return false;
    }
    void note_batch113_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<std::pair<const VarDecl *, const Expr *>> stored;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<MSAsmStmt>(stmt)) return;
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *decl : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(decl);
                    if (var != nullptr && var->hasLocalStorage() && !var->getType().isVolatileQualified() && error_result_call(var->getInit())) stored.push_back({var, var->getInit()->IgnoreParenCasts()});
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->getOpcode() == BO_Assign && error_result_call(binary->getRHS())) {
                    const auto *ref = dyn_cast<DeclRefExpr>(binary->getLHS()->IgnoreParenImpCasts());
                    const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                    // `(f = fopen(...)) == NULL`: the assignment itself is tested
                    const Stmt *user = plain_parent(binary);
                    bool tested_here = user != nullptr && !isa<CompoundStmt>(user) && !isa<ForStmt>(user);
                    if (var != nullptr && var->hasLocalStorage() && !isa<ParmVarDecl>(var) && !tested_here) stored.push_back({var, binary->getRHS()->IgnoreParenCasts()});
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        std::map<const VarDecl *, bool> verdict;
        for (const auto &item : stored) {
            auto known = verdict.find(item.first);
            if (known == verdict.end()) known = verdict.emplace(item.first, tested_or_handed(item.first, fn)).first;
            if (known->second) continue;
            SourceLocation place = sm_.getExpansionLoc(item.second->getBeginLoc());
            if (place.isValid() && user_location(sm_, place)) add_ast_mark("untested_error", place);
        }
    }

    // OC-0442: an unsigned `*` or `<<` that is the length argument of an
    // allocation or memory/string library call, or an array index, and that can
    // wrap: a product or shift whose operand widths (constants by their value,
    // `& c`, `% c`, `>> c` narrowed) exceed the result's width. A comparison
    // of an operand object anywhere in the function counts as a check; functions named like hash, crc, checksum or rand are
    // left out (mark unsigned_wrap at the operation).
    unsigned value_bits(const Expr *expr) {
        const Expr *plain = expr->IgnoreParenCasts();
        Expr::EvalResult result;
        if (!plain->isValueDependent() && plain->EvaluateAsInt(result, context_)) {
            llvm::APSInt value = result.Val.getInt();
            if (value.isSigned() && value.isNegative()) return 128;
            return value.getActiveBits();
        }
        QualType type = plain->getType();
        if (type.isNull() || !type->isIntegerType()) return 128;
        unsigned width = static_cast<unsigned>(context_.getTypeSize(type));
        // `x & 0xFF`, `x % 10`, `x >> 8` limit the value
        if (const auto *binary = dyn_cast<BinaryOperator>(plain)) {
            Expr::EvalResult right;
            if (!binary->getRHS()->isValueDependent() && binary->getRHS()->EvaluateAsInt(right, context_) && !right.Val.getInt().isNegative()) {
                unsigned bits = right.Val.getInt().getActiveBits();
                if (binary->getOpcode() == BO_And || binary->getOpcode() == BO_Rem) return std::min(width, bits);
                if (binary->getOpcode() == BO_Shr) {
                    uint64_t shift = right.Val.getInt().getZExtValue();
                    unsigned left = value_bits(binary->getLHS());
                    return left > shift ? left - static_cast<unsigned>(shift) : 0U;
                }
            }
            if (binary->getOpcode() == BO_And) return std::min(value_bits(binary->getLHS()), value_bits(binary->getRHS()));
        }
        return width;
    }
    bool wrapping_operation(const Expr *expr, const std::set<const ValueDecl *> &compared) {
        const auto *binary = dyn_cast<BinaryOperator>(expr->IgnoreParenImpCasts());
        if (binary == nullptr || binary->getType().isNull() || !binary->getType()->isUnsignedIntegerType()) return false;
        if (binary->isValueDependent()) return false;
        Expr::EvalResult whole;
        if (binary->EvaluateAsInt(whole, context_)) return false;    // constant: a compiler warning
        unsigned width = static_cast<unsigned>(context_.getTypeSize(binary->getType()));
        BinaryOperatorKind code = binary->getOpcode();
        if (code == BO_Mul) {
            if (value_bits(binary->getLHS()) + value_bits(binary->getRHS()) <= width) return false;
        } else if (code == BO_Shl) {
            Expr::EvalResult shift;
            if (binary->getRHS()->isValueDependent() || !binary->getRHS()->EvaluateAsInt(shift, context_)) return false;
            if (value_bits(binary->getLHS()) + shift.Val.getInt().getZExtValue() <= width) return false;
        } else {
            return false;
        }
        std::vector<const Stmt *> inner{binary};
        while (!inner.empty()) {
            const Stmt *here = inner.back();
            inner.pop_back();
            if (here == nullptr) continue;
            if (const auto *ref = dyn_cast<DeclRefExpr>(here)) {
                if (compared.count(ref->getDecl()) > 0) return false;
            }
            if (const auto *member = dyn_cast<MemberExpr>(here)) {
                if (compared.count(member->getMemberDecl()) > 0) return false;
            }
            for (const Stmt *child : here->children()) inner.push_back(child);
        }
        return true;
    }
    void note_batch114_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation()) || fn->getIdentifier() == nullptr) return;
        std::string lower = fn->getName().lower();
        for (const char *word : {"hash", "crc", "checksum", "rand", "digest", "fnv", "murmur"}) {
            if (lower.find(word) != std::string::npos) return;
        }
        std::vector<const Expr *> uses;
        std::set<const ValueDecl *> compared;
        auto note_objects = [&](const Expr *expr) {
            std::vector<const Stmt *> inner{expr};
            while (!inner.empty()) {
                const Stmt *here = inner.back();
                inner.pop_back();
                if (here == nullptr) continue;
                if (const auto *ref = dyn_cast<DeclRefExpr>(here)) compared.insert(ref->getDecl());
                if (const auto *member = dyn_cast<MemberExpr>(here)) compared.insert(member->getMemberDecl());
                for (const Stmt *child : here->children()) inner.push_back(child);
            }
        };
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isComparisonOp()) {
                    note_objects(binary->getLHS());
                    note_objects(binary->getRHS());
                }
            }
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                std::vector<unsigned> sizes;
                if (library_callee(call, {"malloc"}) != nullptr) sizes = {0};
                else if (library_callee(call, {"calloc"}) != nullptr) sizes = {0, 1};
                else if (library_callee(call, {"realloc", "aligned_alloc"}) != nullptr) sizes = {1};
                else if (library_callee(call, {"memcpy", "memmove", "memset", "memcmp", "strncpy", "strncat", "strncmp", "read", "write"}) != nullptr) sizes = {2};
                else if (library_callee(call, {"fread", "fwrite"}) != nullptr) sizes = {1, 2};
                else if (library_callee(call, {"snprintf", "vsnprintf", "fgets"}) != nullptr) sizes = {1};
                for (unsigned index : sizes) {
                    if (index < call->getNumArgs()) uses.push_back(call->getArg(index));
                }
                // project functions with min/max/clamp in the name bound their arguments
                const FunctionDecl *callee = call->getDirectCallee();
                std::string name = callee != nullptr && callee->getIdentifier() != nullptr ? callee->getName().lower() : std::string();
                if (name.find("min") != std::string::npos || name.find("max") != std::string::npos || name.find("clamp") != std::string::npos) {
                    for (const Expr *arg : call->arguments()) note_objects(arg);
                }
            }
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(stmt)) {
                // an index into an array of known size: out of bounds is OC-0401's matter
                if (!index->getBase()->IgnoreParenImpCasts()->getType()->isConstantArrayType()) uses.push_back(index->getIdx());
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const Expr *use : uses) {
            if (!wrapping_operation(use, compared)) continue;
            const Expr *operation = use->IgnoreParenImpCasts();
            if (operation->getExprLoc().isMacroID()) continue;
            SourceLocation place = sm_.getExpansionLoc(operation->getBeginLoc());
            if (place.isValid() && user_location(sm_, place)) add_ast_mark("unsigned_wrap", place);
        }
    }

    // OC-0335: a pointer declared outside a plain nested block `{ ... }` that is
    // set inside the block (as one of its statements) to the address of a local
    // of that block, and read through after the block ended without being set
    // again; loops around the block are left out (mark dead_object_access at the
    // dereference).
    static const CompoundStmt *declaring_block(const VarDecl *var, ASTContext &context) {
        auto parents = context.getParents(*var);
        if (parents.size() != 1) return nullptr;
        const auto *group = parents[0].get<DeclStmt>();
        if (group == nullptr) return nullptr;
        auto holders = context.getParents(*group);
        return holders.size() == 1 ? holders[0].get<CompoundStmt>() : nullptr;
    }
    bool inside_loop_of(const Stmt *inner, const Stmt *stop) const {
        std::vector<const Stmt *> chain = stmt_chain(inner);
        for (const Stmt *item : chain) {
            if (item == stop) return false;
            if (isa<ForStmt>(item) || isa<WhileStmt>(item) || isa<DoStmt>(item) || isa<CXXForRangeStmt>(item)) return true;
        }
        return false;
    }
    void note_batch116_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        struct Escape {
            const VarDecl *pointer;
            const CompoundStmt *block;
        };
        std::vector<Escape> escapes;
        std::vector<const DeclRefExpr *> refs;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<GCCAsmStmt>(stmt) || isa<LambdaExpr>(stmt) || isa<BlockExpr>(stmt)) return;
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) refs.push_back(ref);
            if (const auto *block = dyn_cast<CompoundStmt>(stmt)) {
                auto parents = context_.getParents(*block);
                bool plain = parents.size() == 1 && parents[0].get<CompoundStmt>() != nullptr;
                for (const Stmt *item : block->body()) {
                    const auto *store = plain ? dyn_cast<BinaryOperator>(item) : nullptr;
                    if (store == nullptr || store->getOpcode() != BO_Assign) continue;
                    const auto *target = dyn_cast<DeclRefExpr>(store->getLHS()->IgnoreParenImpCasts());
                    const auto *pointer = target != nullptr ? dyn_cast<VarDecl>(target->getDecl()) : nullptr;
                    if (pointer == nullptr || !pointer->hasLocalStorage() || !pointer->getType()->isPointerType()) continue;
                    const VarDecl *object = pointed_object(store->getRHS());
                    if (object == nullptr || !object->hasLocalStorage() || object->isStaticLocal() || isa<ParmVarDecl>(object)) continue;
                    if (declaring_block(object, context_) != block || declaring_block(pointer, context_) == block) continue;
                    escapes.push_back({pointer, block});
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        if (escapes.empty()) return;
        std::sort(refs.begin(), refs.end(), [&](const DeclRefExpr *one, const DeclRefExpr *two) {
            return sm_.isBeforeInTranslationUnit(one->getBeginLoc(), two->getBeginLoc());
        });
        for (const Escape &escape : escapes) {
            if (inside_loop_of(escape.block, fn->getBody())) continue;
            SourceLocation end = escape.block->getRBracLoc();
            for (const DeclRefExpr *ref : refs) {
                if (ref->getDecl() != escape.pointer || !sm_.isBeforeInTranslationUnit(end, ref->getBeginLoc())) continue;
                const Stmt *user = plain_parent(ref);
                if (user == nullptr) break;
                if (const auto *store = dyn_cast<BinaryOperator>(user)) {
                    if (store->isAssignmentOp() && store->getLHS()->IgnoreParenImpCasts() == ref) break;    // set again
                }
                bool read = false;
                const Expr *at = ref;
                if (const auto *unary = dyn_cast<UnaryOperator>(user)) {
                    if (unary->getOpcode() == UO_Deref) {
                        read = true;
                        at = unary;
                    } else if (unary->getOpcode() == UO_AddrOf) {
                        break;    // may be set through its address
                    }
                } else if (const auto *index = dyn_cast<ArraySubscriptExpr>(user)) {
                    read = index->getBase()->IgnoreParenImpCasts() == ref;
                } else if (const auto *member = dyn_cast<MemberExpr>(user)) {
                    read = member->isArrow();
                }
                if (!read) continue;
                if (unevaluated_place(user)) continue;
                SourceLocation place = sm_.getExpansionLoc(at->getBeginLoc());
                if (place.isValid() && user_location(sm_, place)) add_ast_mark("dead_object_access", place);
                break;
            }
        }
    }

    // OC-0416: a local structure with padding bytes, without initialiser and not
    // cleared with memset (nor given to a project function), whose address is
    // passed to write, send, sendto, fwrite or copy_to_user (mark padding_leak
    // at the argument). Structures with bit-fields and unions are left out.
    bool record_has_padding(QualType type, int depth) const {
        if (depth > 8) return false;
        const auto *array = context_.getAsArrayType(type);
        if (array != nullptr) return record_has_padding(array->getElementType(), depth + 1);
        const RecordType *named = type->getAs<RecordType>();
        if (named == nullptr) return false;
        const RecordDecl *record = named->getDecl()->getDefinition();
        if (record == nullptr || record->isUnion() || record->isInvalidDecl() || record->isDependentType()) return false;
        if (const auto *cxx = dyn_cast<CXXRecordDecl>(record)) {
            if (cxx->getNumBases() > 0 || cxx->isDynamicClass()) return false;
        }
        const ASTRecordLayout &layout = context_.getASTRecordLayout(record);
        uint64_t end = 0;
        for (const FieldDecl *field : record->fields()) {
            if (field->isBitField()) return false;
            uint64_t offset = layout.getFieldOffset(field->getFieldIndex());
            if (offset > end) return true;
            QualType field_type = field->getType();
            if (field_type->isIncompleteArrayType()) return false;
            if (record_has_padding(field_type, depth + 1)) return true;
            end = offset + context_.getTypeSize(field_type);
        }
        return static_cast<uint64_t>(context_.toBits(layout.getSize())) > end;
    }
    void note_batch117_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<std::pair<const VarDecl *, const Expr *>> sent;
        std::set<const VarDecl *> cleared;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                int index = -1;
                if (library_callee(call, {"write", "send", "sendto"}) != nullptr) index = 1;
                else if (library_callee(call, {"fwrite"}) != nullptr) index = 0;
                else if (call->getDirectCallee() != nullptr && call->getDirectCallee()->getIdentifier() != nullptr && call->getDirectCallee()->getName() == "copy_to_user") index = 1;
                for (unsigned at = 0; at < call->getNumArgs(); ++at) {
                    const auto *unary = dyn_cast<UnaryOperator>(call->getArg(at)->IgnoreParenCasts());
                    if (unary == nullptr || unary->getOpcode() != UO_AddrOf) continue;
                    const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParenImpCasts());
                    const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                    if (var == nullptr) continue;
                    if (static_cast<int>(at) == index) sent.push_back({var, call->getArg(at)});
                    else cleared.insert(var);    // memset, or a project function that may clear it
                }
            }
            if (const auto *store = dyn_cast<BinaryOperator>(stmt)) {
                // `item = other;` copies padding from elsewhere
                if (store->getOpcode() == BO_Assign && store->getType()->isRecordType()) {
                    if (const auto *ref = dyn_cast<DeclRefExpr>(store->getLHS()->IgnoreParenImpCasts())) {
                        if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) cleared.insert(var);
                    }
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const auto &item : sent) {
            const VarDecl *var = item.first;
            if (cleared.count(var) > 0 || !var->hasLocalStorage() || var->getInit() != nullptr || isa<ParmVarDecl>(var)) continue;
            if (!var->getType()->isRecordType() || !record_has_padding(var->getType(), 0)) continue;
            SourceLocation place = sm_.getExpansionLoc(item.second->getBeginLoc());
            if (place.isValid() && user_location(sm_, place)) add_ast_mark("padding_leak", place);
        }
    }

    // Thread rules over one unit (OC-0221, OC-0405, OC-0407, OC-0411).
    // A thread start: thrd_create(&t, fn, arg) or pthread_create(&t, attr, fn, arg).
    struct ThreadStart {
        const CallExpr *call;
        const VarDecl *handle;
        const FunctionDecl *entry;
        const Expr *argument;
    };
    static bool thread_start(const CallExpr *call, ThreadStart &start) {
        unsigned entry_at = 0;
        if (library_callee(call, {"thrd_create"}) != nullptr && call->getNumArgs() == 3) entry_at = 1;
        else if (library_callee(call, {"pthread_create"}) != nullptr && call->getNumArgs() == 4) entry_at = 2;
        else return false;
        start.call = call;
        start.handle = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(call->getArg(0)->IgnoreParenImpCasts())) {
            if (unary->getOpcode() == UO_AddrOf) {
                if (const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParenImpCasts())) start.handle = dyn_cast<VarDecl>(ref->getDecl());
            }
        }
        start.entry = nullptr;
        if (const auto *ref = dyn_cast<DeclRefExpr>(call->getArg(entry_at)->IgnoreParenCasts())) {
            if (const auto *fn = dyn_cast<FunctionDecl>(ref->getDecl())) start.entry = fn->getDefinition();
        }
        start.argument = call->getArg(entry_at + 1);
        return true;
    }
    static const VarDecl *handle_of(const Expr *expr) {
        const auto *ref = dyn_cast<DeclRefExpr>(expr->IgnoreParenImpCasts());
        return ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
    }
    static bool body_refers_to(const Stmt *body, const ValueDecl *decl) {
        std::vector<const Stmt *> scan{body};
        while (!scan.empty()) {
            const Stmt *here = scan.back();
            scan.pop_back();
            if (here == nullptr) continue;
            if (const auto *ref = dyn_cast<DeclRefExpr>(here)) {
                if (ref->getDecl()->getCanonicalDecl() == decl->getCanonicalDecl()) return true;
            }
            for (const Stmt *child : here->children()) scan.push_back(child);
        }
        return false;
    }
    void note_batch118_function(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->isDependentContext() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        std::vector<ThreadStart> starts;
        std::vector<const CallExpr *> joins;
        std::vector<const CallExpr *> detaches;
        std::vector<const CallExpr *> destroys;
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                ThreadStart start;
                if (thread_start(call, start)) {
                    starts.push_back(start);
                    thread_entries_.insert(start.entry);
                }
                if (library_callee(call, {"thrd_join", "pthread_join"}) != nullptr && call->getNumArgs() >= 1) joins.push_back(call);
                if (library_callee(call, {"thrd_detach", "pthread_detach"}) != nullptr && call->getNumArgs() == 1) detaches.push_back(call);
                if (library_callee(call, {"mtx_destroy", "cnd_destroy", "pthread_mutex_destroy", "pthread_cond_destroy"}) != nullptr && call->getNumArgs() == 1) destroys.push_back(call);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        for (const ThreadStart &start : starts) {
            if (start.handle == nullptr) continue;
            auto joined_before = [&](const Stmt *point) {
                for (const CallExpr *join : joins) {
                    if (handle_of(join->getArg(0)) == start.handle && sequenced_before(statement_anchor(join), statement_anchor(point))) return true;
                }
                return false;
            };
            // OC-0221: destroying an object that the running thread's entry uses
            if (start.entry != nullptr && start.entry->getBody() != nullptr) {
                for (const CallExpr *destroy : destroys) {
                    std::string key;
                    const VarDecl *object = sync_object(destroy->getArg(0), true, key);
                    if (object == nullptr || !body_refers_to(start.entry->getBody(), object)) continue;
                    if (!sequenced_before(statement_anchor(start.call), statement_anchor(destroy)) || joined_before(destroy)) continue;
                    SourceLocation place = sm_.getExpansionLoc(destroy->getBeginLoc());
                    if (place.isValid() && user_location(sm_, place)) add_ast_mark("destroyed_while_used", place);
                }
            }
            // OC-0407: the address of a local given to a thread that is detached or never joined
            const Expr *given = start.argument->IgnoreParens();
            while (const auto *cast = dyn_cast<CastExpr>(given)) {
                if (cast->getCastKind() == CK_ArrayToPointerDecay) break;
                given = cast->getSubExpr()->IgnoreParens();
            }
            const VarDecl *object = pointed_object(given);
            if (object == nullptr || !object->hasLocalStorage() || object->isStaticLocal()) continue;
            bool joined = false;
            for (const CallExpr *join : joins) joined = joined || handle_of(join->getArg(0)) == start.handle;
            bool detached = false;
            for (const CallExpr *detach : detaches) detached = detached || handle_of(detach->getArg(0)) == start.handle;
            if (joined && !detached) continue;
            if (!start.handle->hasLocalStorage()) continue;    // a global handle may be joined elsewhere
            SourceLocation place = sm_.getExpansionLoc(start.argument->IgnoreParenImpCasts()->getBeginLoc());
            if (place.isValid() && user_location(sm_, place)) add_ast_mark("local_given_to_thread", place);
        }
    }
    // OC-0405: writes in two different thread entries to different bit-fields of
    // one storage unit of a static object, in entries that take no lock
    // (mark bitfield_race at the earlier write); OC-0411: cnd_signal on a
    // condition variable whose waits test predicates that differ between
    // threads (a while condition that reads a parameter or a local, or two
    // different conditions; mark signal_wrong_waiter at the signal).
    static bool same_memory_location(const FieldDecl *one, const FieldDecl *two) {
        if (one == two || one->getParent() != two->getParent() || !one->isBitField() || !two->isBitField()) return false;
        bool inside = false;
        for (const FieldDecl *field : one->getParent()->fields()) {
            bool edge = field == one || field == two;
            if (edge && inside) return true;
            if (edge) {
                inside = true;
                continue;
            }
#if CLANG_VERSION_MAJOR >= 20
            bool zero_width = field->isBitField() && field->isZeroLengthBitField();
#else
            bool zero_width = field->isBitField() && field->isZeroLengthBitField(field->getASTContext());
#endif
            if (inside && (!field->isBitField() || zero_width)) return false;
        }
        return false;
    }
    void finish_threads() {
        // OC-0405
        struct BitWrite {
            const FunctionDecl *entry;
            const VarDecl *object;
            const FieldDecl *field;
            const Expr *at;
        };
        std::vector<BitWrite> writes;
        for (const FunctionDecl *entry : thread_entries_) {
            if (entry == nullptr || entry->getBody() == nullptr || !user_location(sm_, entry->getLocation())) continue;
            bool locks = false;
            std::vector<BitWrite> mine;
            std::vector<const Stmt *> scan{entry->getBody()};
            while (!scan.empty()) {
                const Stmt *here = scan.back();
                scan.pop_back();
                if (here == nullptr) continue;
                for (const Stmt *child : here->children()) scan.push_back(child);
                if (const auto *call = dyn_cast<CallExpr>(here)) {
                    if (library_callee(call, {"mtx_lock", "mtx_trylock", "mtx_timedlock", "pthread_mutex_lock", "pthread_mutex_trylock", "pthread_spin_lock"}) != nullptr) locks = true;
                    if (call->getDirectCallee() == nullptr || !sm_.isInSystemHeader(sm_.getSpellingLoc(call->getDirectCallee()->getLocation()))) locks = true;    // a callee may lock
                }
                const Expr *target = nullptr;
                if (const auto *store = dyn_cast<BinaryOperator>(here)) {
                    if (store->isAssignmentOp()) target = store->getLHS();
                } else if (const auto *step = dyn_cast<UnaryOperator>(here)) {
                    if (step->isIncrementDecrementOp()) target = step->getSubExpr();
                }
                const auto *member = target != nullptr ? dyn_cast<MemberExpr>(target->IgnoreParenImpCasts()) : nullptr;
                const auto *field = member != nullptr ? dyn_cast<FieldDecl>(member->getMemberDecl()) : nullptr;
                if (field == nullptr || !field->isBitField() || member->isArrow()) continue;
                const auto *ref = dyn_cast<DeclRefExpr>(member->getBase()->IgnoreParenImpCasts());
                const auto *object = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                if (object == nullptr || !object->hasGlobalStorage()) continue;
                mine.push_back({entry, object, field, target});
            }
            if (!locks) writes.insert(writes.end(), mine.begin(), mine.end());
        }
        std::set<const Expr *> marked;
        for (const BitWrite &one : writes) {
            for (const BitWrite &two : writes) {
                if (one.entry == two.entry || one.object->getCanonicalDecl() != two.object->getCanonicalDecl() || !same_memory_location(one.field, two.field)) continue;
                const Expr *first = sm_.isBeforeInTranslationUnit(one.at->getBeginLoc(), two.at->getBeginLoc()) ? one.at : two.at;
                if (marked.count(first) > 0) continue;
                marked.insert(first);
                SourceLocation place = sm_.getExpansionLoc(first->getBeginLoc());
                if (place.isValid() && user_location(sm_, place)) add_ast_mark("bitfield_race", place);
            }
        }
        // OC-0411
        std::map<std::string, std::set<std::string>> predicates;
        std::set<std::string> per_thread;
        for (const auto &wait : waits_by_condition_) {
            const WhileStmt *loop = wait.second;
            std::string text = loop != nullptr ? expansion_text(loop->getCond()) : std::string();
            predicates[wait.first].insert(text);
            if (loop == nullptr) continue;
            std::vector<const Stmt *> scan{loop->getCond()};
            while (!scan.empty()) {
                const Stmt *here = scan.back();
                scan.pop_back();
                if (here == nullptr) continue;
                if (const auto *ref = dyn_cast<DeclRefExpr>(here)) {
                    const auto *var = dyn_cast<VarDecl>(ref->getDecl());
                    if (var != nullptr && var->hasLocalStorage()) per_thread.insert(wait.first);
                }
                for (const Stmt *child : here->children()) scan.push_back(child);
            }
        }
        for (const auto &signal : signals_) {
            auto known = predicates.find(signal.first);
            if (known == predicates.end()) continue;
            bool differ = known->second.size() > 1 || per_thread.count(signal.first) > 0;
            if (!differ || known->second.count(std::string()) > 0) continue;    // a wait outside a while loop: unknown
            SourceLocation place = sm_.getExpansionLoc(signal.second->getBeginLoc());
            if (place.isValid() && user_location(sm_, place)) add_ast_mark("signal_wrong_waiter", place);
        }
    }
    // waits and signals on static condition variables (for OC-0411)
    void note_batch119(const Stmt *stmt) {
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || call->getNumArgs() < 1) return;
        bool wait = library_callee(call, {"cnd_wait", "cnd_timedwait", "pthread_cond_wait", "pthread_cond_timedwait"}) != nullptr;
        bool signal = library_callee(call, {"cnd_signal", "pthread_cond_signal"}) != nullptr;
        if (!wait && !signal) return;
        std::string key;
        if (sync_object(call->getArg(0), true, key) == nullptr) return;
        if (signal) {
            signals_.push_back({key, call});
            return;
        }
        const WhileStmt *loop = nullptr;
        std::vector<const Stmt *> chain = stmt_chain(call);
        for (const Stmt *item : chain) {
            if (const auto *found = dyn_cast<WhileStmt>(item)) {
                loop = found;
                break;
            }
            if (isa<ForStmt>(item) || isa<DoStmt>(item)) break;
        }
        waits_by_condition_.push_back({key, loop});
    }

    void finish_tss() {
        finish_threads();
        for (const auto &[key, at] : tss_without_destructor_) {
            if (tss_allocated_.count(key) > 0) {
                SourceLocation place = sm_.getExpansionLoc(at);
                if (place.isValid() && user_location(sm_, place)) add_ast_mark("tss_leak", place);
            }
        }
    }

    void note_batch86(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        if (const auto *gnu = dyn_cast<StmtExpr>(stmt)) {
            mark_extension(gnu->getLParenLoc());
        } else if (const auto *range = dyn_cast<CaseStmt>(stmt)) {
            if (range->caseStmtIsGNURange()) mark_extension(range->getEllipsisLoc());
        } else if (const auto *omitted = dyn_cast<BinaryConditionalOperator>(stmt)) {
            mark_extension(omitted->getQuestionLoc());
        } else if (const auto *label = dyn_cast<AddrLabelExpr>(stmt)) {
            mark_extension(label->getAmpAmpLoc());
        } else if (const auto *jump = dyn_cast<IndirectGotoStmt>(stmt)) {
            mark_extension(jump->getGotoLoc());
        } else if (const auto *attributed = dyn_cast<AttributedStmt>(stmt)) {
            for (const Attr *attr : attributed->getAttrs()) {
                if (attr->isGNUAttribute() || attr->isDeclspecAttribute()) mark_extension(attribute_keyword(attr->getLocation()));
            }
        } else if (const auto *designated = dyn_cast<DesignatedInitExpr>(stmt)) {
            for (const DesignatedInitExpr::Designator &part : designated->designators()) {
                if (part.isArrayRangeDesignator()) mark_extension(part.getEllipsisLoc());
            }
        } else if (const auto *literal = dyn_cast<IntegerLiteral>(stmt)) {
            bool standard = lang.CPlusPlus ? lang.CPlusPlus14 : lang.C23;
            if (standard || literal->getLocation().isInvalid()) return;
            SourceLocation spelled = sm_.getSpellingLoc(literal->getLocation());
            bool invalid = false;
            const char *text = sm_.getCharacterData(spelled, &invalid);
            if (!invalid && text != nullptr && text[0] == '0' && (text[1] == 'b' || text[1] == 'B')) mark_extension(literal->getLocation());
        }
    }

    char type_category(QualType type, const EnumDecl **which) const {
        if (type.isNull()) return 0;
        QualType canonical = type.getCanonicalType();
        if (canonical->isBooleanType()) return 'b';
        if (const auto *tag = canonical->getAs<EnumType>()) {
            *which = tag->getDecl()->getCanonicalDecl();
            return 'e';
        }
        if (canonical->isRealFloatingType() || canonical->isComplexType()) return 'f';
        if (const auto *builtin = canonical->getAs<BuiltinType>()) {
            if (builtin->getKind() == BuiltinType::Char_S || builtin->getKind() == BuiltinType::Char_U) return 'c';
        }
        if (canonical->isSignedIntegerType()) return 's';
        if (canonical->isUnsignedIntegerType()) return 'u';
        return 0;
    }

    // OC-0074: an explicit cast in C to a category that does not fit.
    void note_batch74(const Stmt *stmt) {
        const auto *cast = dyn_cast<CStyleCastExpr>(stmt);
        if (cast == nullptr || context_.getLangOpts().CPlusPlus || cast->getType()->isVoidType()) return;
        const Expr *operand = cast->getSubExpr();
        if (operand == nullptr || operand->isTypeDependent()) return;
        const EnumDecl *from_enum = nullptr;
        const EnumDecl *to_enum = nullptr;
        char from = essential_category(operand, &from_enum);
        QualType written = cast->getTypeAsWritten();
        char to = 0;
        for (QualType step = written; !step.isNull();) {
            const auto *alias = step->getAs<TypedefType>();
            if (alias == nullptr) break;
            if (boolean_name(alias->getDecl()->getName())) to = 'b';
            step = alias->getDecl()->getUnderlyingType();
        }
        if (to == 0 && cast->getTypeInfoAsWritten() != nullptr && spelled_boolean(cast->getTypeInfoAsWritten()->getTypeLoc().getBeginLoc())) to = 'b';
        if (to == 0) to = type_category(written, &to_enum);
        if (from == 0 || to == 0) return;
        std::optional<llvm::APSInt> constant = operand->IgnoreParenImpCasts()->getIntegerConstantExpr(context_);
        bool integer_constant = constant.has_value() && from != 'f';
        bool bad = false;
        if (from == 'b' && to != 'b') bad = true;
        if (to == 'b' && from != 'b') bad = !(integer_constant && (*constant == 0 || *constant == 1));
        if (to == 'e' && (from != 'e' || from_enum != to_enum)) bad = true;
        if (from == 'f' && to == 'c') bad = true;
        if (to == 'c' && from != 'c' && from != 'f' && !integer_constant) bad = true;
        if (!bad) return;
        SourceLocation at = used_at(cast->getLParenLoc());
        if (at.isInvalid() || !user_location(sm_, at)) return;
        add_ast_mark("unfitting_cast", at);
    }

    void note_batch66(const Stmt *stmt) {
        if (!stmt->getBeginLoc().isMacroID()) return;
        if (!unused_args_.empty() && isa<Expr>(stmt)) spelled_exprs_.insert(sm_.getSpellingLoc(stmt->getBeginLoc()).getRawEncoding());
        if (unsafe_args_.empty()) return;
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            if (expr->isValueDependent() || expr->isTypeDependent()) return;
        }
        if (!own_effect(stmt)) return;
        // the whole effect is written in the argument (not `x` of a body's `x++`)
        SourceLocation where = sm_.getSpellingLoc(stmt->getBeginLoc()), last = sm_.getSpellingLoc(stmt->getEndLoc());
        if (!where.isFileID() || !last.isFileID() || sm_.getFileID(where) != sm_.getFileID(last)) return;
        auto ranges = unsafe_args_.find(sm_.getFileID(where));
        if (ranges == unsafe_args_.end()) return;
        unsigned offset = sm_.getFileOffset(where), end = sm_.getFileOffset(last);
        for (const auto &range : ranges->second) {
            if (offset < range.first || end > range.second || end < offset) continue;
            effect_copies_[{where.getRawEncoding(), sm_.getExpansionLoc(stmt->getBeginLoc()).getRawEncoding()}].insert(stmt);
            return;
        }
    }

    // Batch 67: void functions without an effect visible to the caller
    // (OC-0236). Unlike body_effect, everything that cannot be judged
    // counts as an effect here, so that only bodies known to do nothing are
    // reported.
    std::map<const FunctionDecl *, bool> effect_memo_;

    bool callee_effect(const FunctionDecl *callee, int depth) {
        if (callee == nullptr) return true;
        callee = callee->getCanonicalDecl();
        if (callee->hasAttr<PureAttr>() || callee->hasAttr<ConstAttr>()) return false;
        if (callee->isNoReturn()) return true;
        if (unsigned builtin = callee->getBuiltinID()) return !(context_.BuiltinInfo.isPure(builtin) || context_.BuiltinInfo.isConst(builtin));
        const FunctionDecl *definition = nullptr;
        if (!callee->hasBody(definition) || definition == nullptr) {
            return !(callee->getIdentifier() != nullptr && library_pure(callee->getName()) &&
                     (callee->isExternC() || callee->isInStdNamespace() || !context_.getLangOpts().CPlusPlus));
        }
        if (depth > 6) return true;
        auto memo = effect_memo_.find(callee);
        if (memo != effect_memo_.end()) return memo->second;
        effect_memo_[callee] = true;  // a recursive call: assume an effect
        bool effect = any_effect(definition->getBody(), definition, depth + 1);
        effect_memo_[callee] = effect;
        return effect;
    }

    bool any_effect(const Stmt *stmt, const FunctionDecl *owner, int depth) {
        if (stmt == nullptr) return false;
        if (isa<AsmStmt>(stmt) || isa<CXXDeleteExpr>(stmt) || isa<CXXThrowExpr>(stmt) || isa<CXXNewExpr>(stmt) || isa<GotoStmt>(stmt) ||
            isa<IndirectGotoStmt>(stmt) || isa<CXXTryStmt>(stmt) || isa<LambdaExpr>(stmt) || isa<StmtExpr>(stmt) || isa<AtomicExpr>(stmt)) return true;
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            if (expr->isValueDependent() || expr->isTypeDependent()) return true;
        }
        if (const auto *decl_stmt = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *decl : decl_stmt->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || !var->hasLocalStorage() || var->getType()->isReferenceType()) return true;  // statics, local types
            }
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isAssignmentOp() && !own_object(binary->getLHS(), owner)) return true;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp() && !own_object(unary->getSubExpr(), owner)) return true;
        }
        if (const auto *cast = dyn_cast<ImplicitCastExpr>(stmt)) {
            if (cast->getCastKind() == CK_LValueToRValue && cast->getSubExpr()->getType().isVolatileQualified()) return true;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (isa<CXXMemberCallExpr>(call) || isa<CXXOperatorCallExpr>(call)) return true;  // objects: not judged
            if (callee_effect(call->getDirectCallee(), depth)) return true;
        }
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (!make->getConstructor()->isTrivial()) return true;
        }
        for (const Stmt *child : stmt->children()) {
            if (any_effect(child, owner, depth)) return true;
        }
        return false;
    }

    void note_batch67_decl(const Decl *decl) {
        const auto *function = dyn_cast<FunctionDecl>(decl);
        if (function == nullptr || !function->doesThisDeclarationHaveABody() || !function->getReturnType()->isVoidType()) return;
        if (isa<CXXConstructorDecl>(function) || isa<CXXDestructorDecl>(function) || function->isDefaulted() || function->isDeleted() ||
            function->isTemplated() || function->isTemplateInstantiation() || inside_instantiation(function) || function->isImplicit()) return;
        if (const auto *method = dyn_cast<CXXMethodDecl>(function)) {
            if (method->isVirtual() || method->getParent()->isLambda()) return;  // default implementations of an interface
        }
        if (function->getLocation().isMacroID() || !user_location(sm_, function->getLocation())) return;
        if (function->isOverloadedOperator()) return;  // placement delete and the like are required by the language
        // an empty body (perhaps only `(void)x`) is a default implementation
        // or a stub on purpose, also without virtual (handlers called through
        // templates, default callbacks)
        bool empty = true;
        if (const auto *block = dyn_cast<CompoundStmt>(function->getBody())) {
            for (const Stmt *item : block->body()) {
                const Stmt *plain = item;
                if (const auto *expr = dyn_cast<Expr>(item)) plain = expr->IgnoreParens();
                const auto *cast = dyn_cast<ExplicitCastExpr>(plain);
                bool discard = cast != nullptr && cast->getType()->isVoidType();
                if (!isa<NullStmt>(item) && !discard) empty = false;
            }
        }
        if (empty) return;
        // code the preprocessor skips in the body may be the effect of
        // another configuration
        if (skips_inside(function->getBody()->getSourceRange())) return;
        if (!any_effect(function->getBody(), function, 0)) add_ast_mark("void_without_effect", function->getLocation());
    }

    // Batch 68: external definitions of the main file that no header
    // declares (OC-0247).
    void note_batch68_decl(const Decl *decl) {
        const auto *named = dyn_cast<DeclaratorDecl>(decl);
        if (named == nullptr || decl->isImplicit() || !named->isExternallyVisible() || inside_instantiation(decl) || decl->isTemplated()) return;
        if (!decl->getDeclContext()->getRedeclContext()->isFileContext()) return;
        SourceLocation at = sm_.getExpansionLoc(named->getLocation());
        if (!sm_.isInMainFile(at) || !user_location(sm_, at)) return;
        if (decl->hasAttr<UsedAttr>() || decl->hasAttr<ConstructorAttr>() || decl->hasAttr<DestructorAttr>() || decl->hasAttr<WeakAttr>() ||
            decl->hasAttr<SectionAttr>() || decl->hasAttr<AliasAttr>()) return;  // reached by the linker or the runtime, not by callers
        if (const auto *function = dyn_cast<FunctionDecl>(decl)) {
            if (!function->isThisDeclarationADefinition() || function->isMain() || function->isInlined() || function->isInlineSpecified() ||
                function->isOverloadedOperator() || function->isTemplateInstantiation() || isa<CXXMethodDecl>(function) ||
                function->getTemplateSpecializationKind() != TSK_Undeclared || function->isConstexpr()) return;
        } else if (const auto *variable = dyn_cast<VarDecl>(decl)) {
            if (variable->isThisDeclarationADefinition() == VarDecl::DeclarationOnly || !variable->hasGlobalStorage() || variable->isStaticLocal() ||
                variable->isInline() || variable->isConstexpr() || isa<VarTemplateSpecializationDecl>(variable)) return;
            if (variable->getDefinition() != variable) return;
        } else {
            return;
        }
        for (const Decl *other : decl->redecls()) {
            if (!sm_.isInMainFile(sm_.getExpansionLoc(other->getLocation()))) return;  // a header declares it
        }
        add_ast_mark("external_without_header", named->getLocation());
    }

    // Batch 69: assembly mixed with other code in one function (OC-0268).
    static const AsmStmt *first_asm(const Stmt *stmt) {
        if (stmt == nullptr) return nullptr;
        if (const auto *code = dyn_cast<AsmStmt>(stmt)) {
            // an empty template is a compiler barrier, not assembly code
            if (const auto *gnu = dyn_cast<GCCAsmStmt>(code)) {
#if CLANG_VERSION_MAJOR >= 21
                std::string text = gnu->getAsmString();
#else
                std::string text = gnu->getAsmString() != nullptr ? gnu->getAsmString()->getString().str() : std::string("x");
#endif
                if (llvm::StringRef(text).trim().empty()) return nullptr;
            }
            return code;
        }
        if (isa<LambdaExpr>(stmt)) return nullptr;
        for (const Stmt *child : stmt->children()) {
            if (const AsmStmt *found = first_asm(child)) return found;
        }
        return nullptr;
    }

    // Glue around assembly: locals, `(void)x`, a return of a plain value.
    static bool asm_glue(const Stmt *item) {
        if (isa<AsmStmt>(item) || isa<NullStmt>(item)) return true;
        if (const auto *decl_stmt = dyn_cast<DeclStmt>(item)) {
            for (const Decl *decl : decl_stmt->decls()) {
                const auto *var = dyn_cast<VarDecl>(decl);
                if (var == nullptr || !(var->hasLocalStorage() || var->hasAttr<AsmLabelAttr>())) return false;
                if (const Expr *init = var->getInit()) {
                    const Expr *plain = init->IgnoreParenImpCasts();
                    if (!isa<DeclRefExpr>(plain) && !isa<IntegerLiteral>(plain) && !isa<CStyleCastExpr>(plain) && !isa<InitListExpr>(plain)) return false;
                }
            }
            return true;
        }
        if (const auto *back = dyn_cast<ReturnStmt>(item)) {
            const Expr *value = back->getRetValue();
            if (value == nullptr) return true;
            value = value->IgnoreParenImpCasts();
            if (const auto *cast = dyn_cast<CStyleCastExpr>(value)) value = cast->getSubExpr()->IgnoreParenImpCasts();
            return isa<DeclRefExpr>(value) || isa<IntegerLiteral>(value);
        }
        if (const auto *cast = dyn_cast<ExplicitCastExpr>(item)) return cast->getType()->isVoidType();
        return false;
    }

    void note_batch69_decl(const Decl *decl) {
        const auto *function = dyn_cast<FunctionDecl>(decl);
        if (function == nullptr || !function->doesThisDeclarationHaveABody() || inside_instantiation(function) || function->isTemplateInstantiation()) return;
        const auto *block = dyn_cast_or_null<CompoundStmt>(function->getBody());
        const AsmStmt *code = first_asm(block);
        if (block == nullptr || code == nullptr || !user_location(sm_, sm_.getExpansionLoc(code->getAsmLoc()))) return;
        // the whole body from one macro use: assembly hidden in a macro
        if (code->getAsmLoc().isMacroID()) {
            SourceLocation use = sm_.getExpansionLoc(code->getAsmLoc());
            bool one_use = true;
            for (const Stmt *item : block->body())
                one_use = one_use && item->getBeginLoc().isMacroID() && sm_.getExpansionLoc(item->getBeginLoc()) == use;
            if (one_use) return;
        }
        for (const Stmt *item : block->body()) {
            if (asm_glue(item)) continue;
            add_ast_mark("mixed_assembler", code->getAsmLoc());
            return;
        }
    }

    // OC-0178: thread storage (not GNU __thread) and, for C23, constexpr
    // objects, typeof and _BitInt in C.
    void note_batch70_decl(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || context_.getLangOpts().CPlusPlus || var->isImplicit()) return;
        SourceLocation at = sm_.getExpansionLoc(var->getBeginLoc());
        if (!user_location(sm_, at)) return;
        bool thread = var->getTSCSpec() == TSCS__Thread_local || var->getTSCSpec() == TSCS_thread_local;
        if (thread || (context_.getLangOpts().C23 && var->isConstexpr())) add_ast_mark("emergent_feature", at);
    }

    void note_batch70_type(TypeLoc loc) {
        // OC-0002: typeof before C23 and in C++
        bool early = context_.getLangOpts().CPlusPlus || !context_.getLangOpts().C23;
        if (early && !loc.isNull() && (loc.getAs<TypeOfExprTypeLoc>() || loc.getAs<TypeOfTypeLoc>())) mark_extension(loc.getBeginLoc());
        if (context_.getLangOpts().CPlusPlus || !context_.getLangOpts().C23 || loc.isNull()) return;
        SourceLocation begin = loc.getBeginLoc();
        if (begin.isInvalid() || sm_.isInSystemHeader(sm_.getSpellingLoc(begin))) return;
        SourceLocation at = sm_.getExpansionLoc(begin);
        if (!user_location(sm_, at)) return;
        if (loc.getAs<TypeOfExprTypeLoc>() || loc.getAs<TypeOfTypeLoc>()) {
            bool bad = false;
            llvm::SmallString<16> buffer;
            std::string word = Lexer::getSpelling(sm_.getSpellingLoc(begin), buffer, sm_, context_.getLangOpts(), &bad).str();
            // __typeof__ and __typeof are the GNU spellings, an extension
            if (bad || (word != "typeof" && word != "typeof_unqual")) return;
        }
        add_ast_mark("emergent_feature", at);
    }

    // OC-0356: a member that has no default value of its own (a scalar, an
    // array of scalars, or a trivial aggregate).
    static bool needs_value(QualType type) {
        if (type.isNull() || type->isDependentType() || type->isReferenceType()) return false;
        QualType base = type.getCanonicalType();
        while (const ArrayType *array = base->getAsArrayTypeUnsafe()) base = array->getElementType().getCanonicalType();
        if (base->isScalarType()) return true;
        const CXXRecordDecl *record = base->getAsCXXRecordDecl();
        return record != nullptr && record->hasDefinition() && record->hasTrivialDefaultConstructor() && !record->isEmpty() &&
               !record->isUnion();
    }

    // Walks a constructor body or initialiser: members it names count as set;
    // `this` used in any other way, member function calls and calls that are
    // not resolved yet make every member count as set.
    void touched_members(const Stmt *stmt, std::set<const FieldDecl *> &touched, bool &all) const {
        if (stmt == nullptr || all) return;
        if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            const Expr *base = member->getBase()->IgnoreParenImpCasts();
            if (isa<CXXThisExpr>(base)) {
                if (const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl())) {
                    touched.insert(field->getCanonicalDecl());
                    return;
                }
                if (!isa<VarDecl>(member->getMemberDecl()) && !isa<EnumConstantDecl>(member->getMemberDecl())) {
                    all = true;
                    return;
                }
            }
        }
        if (isa<CXXThisExpr>(stmt) || isa<CXXDependentScopeMemberExpr>(stmt) || isa<UnresolvedMemberExpr>(stmt) ||
            isa<UnresolvedLookupExpr>(stmt) || isa<CXXUnresolvedConstructExpr>(stmt)) {
            all = true;
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (call->getDirectCallee() == nullptr && call->getCallee() != nullptr && call->getCallee()->isTypeDependent()) {
                all = true;
                return;
            }
        }
        for (const Stmt *child : stmt->children()) touched_members(child, touched, all);
    }

    void note_batch71_decl(const Decl *decl) {
        const auto *ctor = dyn_cast<CXXConstructorDecl>(decl);
        if (ctor == nullptr || !ctor->doesThisDeclarationHaveABody() || ctor->isImplicit() || ctor->isDefaulted() || ctor->isDeleted() ||
            ctor->isDelegatingConstructor() || ctor->isTemplateInstantiation() || inside_instantiation(ctor) || ctor->getBody() == nullptr) return;
        const CXXRecordDecl *owner = ctor->getParent();
        if (owner == nullptr || owner->isUnion() || owner->isLambda()) return;
        SourceLocation at = sm_.getExpansionLoc(ctor->getLocation());
        if (!user_location(sm_, at) || skips_inside(ctor->getSourceRange())) return;
        std::set<const FieldDecl *> touched;
        bool all = false;
        for (const CXXCtorInitializer *init : ctor->inits()) {
            if (init->isAnyMemberInitializer() && init->isWritten() && init->getAnyMember() != nullptr)
                touched.insert(init->getAnyMember()->getCanonicalDecl());
            if (init->isWritten()) touched_members(init->getInit(), touched, all);
        }
        touched_members(ctor->getBody(), touched, all);
        if (all) return;
        for (const FieldDecl *field : owner->fields()) {
#if CLANG_VERSION_MAJOR >= 19
            bool unnamed = field->isUnnamedBitField();
#else
            bool unnamed = field->isUnnamedBitfield();
#endif
            if (unnamed || field->isAnonymousStructOrUnion() || field->hasInClassInitializer() ||
                touched.count(field->getCanonicalDecl()) != 0 || !needs_value(field->getType())) continue;
            add_ast_mark("member_without_value", at);
            return;
        }
    }

    void note_batch56_decl(const Decl *decl) {
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr || !method->doesThisDeclarationHaveABody() || method->isConst() || method->isStatic() || method->isVirtual() ||
            method->isImplicit() || method->isDefaulted() || method->isDeleted() || isa<CXXConstructorDecl>(method) ||
            isa<CXXDestructorDecl>(method) || method->isTemplated() || method->isTemplateInstantiation() || inside_instantiation(method) ||
            method->getParent()->isLambda() || method->getParent()->isUnion() || method->getLocation().isMacroID() ||
            !user_location(sm_, method->getLocation()) || method->isVolatile() || method->getRefQualifier() == RQ_RValue) return;
        if (method->isOverloadedOperator() && method->getOverloadedOperator() != OO_Call && method->getOverloadedOperator() != OO_Subscript) return;
        QualType result = method->getReturnType();
        if ((result->isReferenceType() || result->isPointerType()) && !result->getPointeeType().isConstQualified()) return;
        // a body that does not use the object at all is an interface for a
        // template (handlers, parse of a formatter) or could be static
        reads_this_ = false;
        if (has_const_overload(method) || !reads_object_only(method->getBody()) || !reads_this_) return;
        add_ast_mark("const_member_candidate", method->getCanonicalDecl()->getLocation());
    }

    void note_tag_use(TagTypeLoc loc) {
        const TagDecl *tag = loc.getDecl();
        note_type_ref(tag);
        if (tag == nullptr || loc.getNameLoc() == tag->getLocation()) return;
        ++tag_uses_[tag->getCanonicalDecl()];
    }

    void note_batch50_decl(const Decl *decl) {
        const auto *alias = dyn_cast<TypedefNameDecl>(decl);
        if (alias == nullptr || alias->getTypeSourceInfo() == nullptr || alias->getLocation().isMacroID()) return;
        const auto *tag_type = alias->getUnderlyingType()->getPointeeOrArrayElementType()->getAs<TagType>();
        if (tag_type == nullptr) return;
        const TagDecl *tag = tag_type->getDecl();
        if (tag == nullptr || !tag->isThisDeclarationADefinition() || tag->getName().empty() || tag->getName() == alias->getName()) return;
        if (tag->getLocation().isMacroID() || !sm_.isInMainFile(tag->getLocation())) return;
        if (alias->getTypeSourceInfo()->getTypeLoc().getBeginLoc() != tag->getBeginLoc()) return;
        typedef_tags_.push_back(tag);
    }

    void finish_batch50() {
        for (const TagDecl *tag : typedef_tags_) {
            const TagDecl *first = tag->getCanonicalDecl();
            bool redeclared = false;
            for (const TagDecl *other : tag->redecls()) redeclared = redeclared || other != tag;
            if (redeclared || tag_uses_.count(first) > 0) continue;
            add_ast_mark("unused_tag", tag->getLocation());
        }
    }

    void finish_batch48() {
        std::sort(file_events_.begin(), file_events_.end(), [](const FileEvent &left, const FileEvent &right) { return left.offset < right.offset; });
        for (size_t at = 0; at < file_events_.size(); ++at) {
            const FileEvent &open = file_events_[at];
            if (open.direction == 0) continue;
            for (size_t back = at; back-- > 0;) {
                const FileEvent &earlier = file_events_[back];
                if (earlier.home != open.home) continue;
                if (earlier.direction == 0) break;
                if (earlier.path == open.path && earlier.direction != open.direction) {
                    add_ast_mark("read_write_same_file", open.call->getBeginLoc());
                    break;
                }
            }
        }
    }

    // Batch 49 declaration facts (C): the user's named entities by name, for
    // typedef names and tags used for another entity in the unit (OC-0035,
    // OC-0036; other units in phase 2).
    void note_batch49_decl(const Decl *decl) {
        if (decl->isImplicit() || !user_location(sm_, decl->getLocation())) return;
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || !named->getDeclName().isIdentifier() || named->getName().empty()) return;
        if (context_.getLangOpts().CPlusPlus) {
            note_batch49_cxx(named);
            return;
        }
        bool entity = isa<TagDecl>(decl) || isa<TypedefNameDecl>(decl) || isa<VarDecl>(decl) || isa<FieldDecl>(decl) ||
                      isa<FunctionDecl>(decl) || isa<EnumConstantDecl>(decl) || isa<LabelDecl>(decl);
        if (entity) named_entities_[named->getName().str()].push_back(named);
    }

    // C++: the name as the program spells it from outside, through the
    // enclosing namespaces, classes and scoped enums. Functions (and lambdas)
    // add nothing: a local type `Traits` in two functions of one namespace
    // shares one name, as do a local type and a parameter of another function.
    static std::string scope_key(const NamedDecl *named) {
        std::string key = named->getName().str();
        for (const DeclContext *ctx = named->getDeclContext(); ctx != nullptr; ctx = ctx->getParent()) {
            if (const auto *space = dyn_cast<NamespaceDecl>(ctx)) {
                key = (space->isAnonymousNamespace() ? std::string("(anonymous)") : space->getName().str()) + "::" + key;
            } else if (const auto *record = dyn_cast<CXXRecordDecl>(ctx)) {
                if (record->isLambda()) continue;
                if (record->getIdentifier() == nullptr) continue;
                // A partial or explicit specialization is a class of its own:
                // its members do not share names with the primary template's.
                std::string tail;
                if (isa<ClassTemplateSpecializationDecl>(record)) tail = "<" + std::to_string(reinterpret_cast<uintptr_t>(record->getCanonicalDecl())) + ">";
                key = record->getName().str() + tail + "::" + key;
            } else if (const auto *scoped = dyn_cast<EnumDecl>(ctx)) {
                if (scoped->isScoped()) key = scoped->getName().str() + "::" + key;
            }
        }
        return key;
    }

    // C++ entities for OC-0035/OC-0036, keyed by scope_key. Not entities of
    // their own: template instances and specializations, the class name a
    // class injects into itself, lambdas, member functions (constructors
    // carry the class name) and deduction guides.
    void note_batch49_cxx(const NamedDecl *named) {
        if (inside_instantiation(named) || isa<ClassTemplateSpecializationDecl>(named)) return;
        if (const auto *record = dyn_cast<CXXRecordDecl>(named)) {
            if (record->isInjectedClassName() || record->isLambda()) return;
        }
        if (isa<CXXMethodDecl>(named) || isa<CXXDeductionGuideDecl>(named)) return;
        if (const auto *function = dyn_cast<FunctionDecl>(named)) {
            if (function->isTemplateInstantiation()) return;
        }
        bool entity = isa<TagDecl>(named) || isa<TypedefNameDecl>(named) || isa<VarDecl>(named) || isa<FieldDecl>(named) ||
                      isa<FunctionDecl>(named) || isa<EnumConstantDecl>(named);
        if (entity) named_entities_[scope_key(named)].push_back(named);
    }

    // The tag a typedef names directly (typedef struct name name;).
    static const TagDecl *typedef_tag(const TypedefNameDecl *alias) {
        const auto *tag = alias->getUnderlyingType()->getAs<TagType>();
        return tag != nullptr ? tag->getDecl()->getCanonicalDecl() : nullptr;
    }

    // Two declarations of one name that are the same entity for OC-0035 and
    // OC-0036: one tag, a typedef of that tag, or the same typedef repeated
    // at file scope.
    bool same_entity(const NamedDecl *left, const NamedDecl *right) const {
        const auto *left_tag = dyn_cast<TagDecl>(left);
        const auto *right_tag = dyn_cast<TagDecl>(right);
        const auto *left_alias = dyn_cast<TypedefNameDecl>(left);
        const auto *right_alias = dyn_cast<TypedefNameDecl>(right);
        if (left_tag != nullptr && right_tag != nullptr) return left_tag->getCanonicalDecl() == right_tag->getCanonicalDecl();
        if (left_tag != nullptr && right_alias != nullptr) return typedef_tag(right_alias) == left_tag->getCanonicalDecl();
        if (left_alias != nullptr && right_tag != nullptr) return typedef_tag(left_alias) == right_tag->getCanonicalDecl();
        if (left_alias != nullptr && right_alias != nullptr) {
            return left_alias->getDeclContext()->isFileContext() && right_alias->getDeclContext()->isFileContext() &&
                   context_.hasSameType(left_alias->getUnderlyingType(), right_alias->getUnderlyingType());
        }
        return false;
    }

    void finish_batch49() {
        for (const auto &entry : named_entities_) {
            const std::vector<const NamedDecl *> &decls = entry.second;
            bool any = false;
            for (const NamedDecl *decl : decls) any = any || isa<TagDecl>(decl) || isa<TypedefNameDecl>(decl);
            if (!any) continue;
            for (size_t at = 0; at < decls.size(); ++at) {
                for (size_t other = at + 1; other < decls.size(); ++other) {
                    const NamedDecl *first = decls[at];
                    const NamedDecl *second = decls[other];
                    bool special = isa<TagDecl>(first) || isa<TypedefNameDecl>(first) || isa<TagDecl>(second) || isa<TypedefNameDecl>(second);
                    if (!special || same_entity(first, second)) continue;
                    if (sm_.isBeforeInTranslationUnit(second->getLocation(), first->getLocation())) std::swap(first, second);
                    // The finding goes to the entity that is not the typedef
                    // (tag), or to the later one when both are.
                    const NamedDecl *alias = isa<TypedefNameDecl>(first) ? first : (isa<TypedefNameDecl>(second) ? second : nullptr);
                    const NamedDecl *tag = isa<TagDecl>(first) ? first : (isa<TagDecl>(second) ? second : nullptr);
                    if (alias != nullptr) add_ast_mark("typedef_name_reused", (alias == second && !isa<TypedefNameDecl>(first)) ? first->getLocation() : second->getLocation());
                    if (tag != nullptr) add_ast_mark("tag_name_reused", (tag == second && !isa<TagDecl>(first)) ? first->getLocation() : second->getLocation());
                }
            }
        }
    }

    // Batch 53 (C, within one unit): names of objects and functions with
    // external linkage (OC-0037) or internal linkage (OC-0038; static
    // locals have no linkage and are not counted) that another entity of the unit uses too. The mark goes to
    // the other entity, or to the later of two such objects.
    static int linkage_class(const NamedDecl *decl) {
        if (!isa<VarDecl>(decl) && !isa<FunctionDecl>(decl)) return 0;
        if (const auto *var = dyn_cast<VarDecl>(decl)) {
            if (isa<ParmVarDecl>(var) || var->isLocalVarDecl() && !var->hasExternalStorage()) return 0;
        }
        Linkage linkage = decl->getFormalLinkage();
        if (linkage == Linkage::External || linkage == Linkage::UniqueExternal) return 1;
        if (linkage == Linkage::Internal) return 2;
        return 0;
    }

    void finish_batch53() {
        if (context_.getLangOpts().CPlusPlus) return;
        for (const auto &entry : named_entities_) {
            const std::vector<const NamedDecl *> &decls = entry.second;
            bool any = false;
            for (const NamedDecl *decl : decls) any = any || linkage_class(decl) != 0;
            if (!any) continue;
            for (size_t at = 0; at < decls.size(); ++at) {
                for (size_t other = at + 1; other < decls.size(); ++other) {
                    const NamedDecl *first = decls[at];
                    const NamedDecl *second = decls[other];
                    if (first->getCanonicalDecl() == second->getCanonicalDecl()) continue;
                    if (sm_.isBeforeInTranslationUnit(second->getLocation(), first->getLocation())) std::swap(first, second);
                    int first_class = linkage_class(first);
                    int second_class = linkage_class(second);
                    if (first_class == 0 && second_class == 0) continue;
                    // the entity that reuses the name, and the class of the name
                    const NamedDecl *reuser = second;
                    int kind = first_class;
                    if (second_class == 1 || (first_class == 0 && second_class == 2)) {
                        reuser = first;
                        kind = second_class;
                    }
                    if (first_class == 2 && second_class == 2) {
                        reuser = second;
                        kind = 2;
                    }
                    add_ast_mark(kind == 1 ? "external_name_reused" : "internal_name_reused", reuser->getLocation());
                }
            }
        }
    }

    // Batch 47 declaration facts: the variable-length arrays whose size is a
    // parameter (OC-0400, reported when the function never checks it).
    void note_batch47_decl(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || !var->hasLocalStorage() || !user_location(sm_, var->getLocation())) return;
        const auto *vla = context_.getAsVariableArrayType(var->getType());
        if (vla == nullptr || vla->getSizeExpr() == nullptr) return;
        const auto *ref = dyn_cast<DeclRefExpr>(vla->getSizeExpr()->IgnoreParenImpCasts());
        const auto *param = ref != nullptr ? dyn_cast<ParmVarDecl>(ref->getDecl()) : nullptr;
        if (param != nullptr) vla_sizes_.push_back({param, var->getLocation()});
    }

    // The family of library functions that share one result buffer
    // (OC-0206), -1 for others.
    static int buffer_family(llvm::StringRef name) {
        if (name == "getenv") return 0;
        if (name == "asctime" || name == "ctime") return 1;
        if (name == "gmtime" || name == "localtime") return 2;
        if (name == "localeconv") return 3;
        if (name == "setlocale") return 4;
        if (name == "strerror") return 5;
        return -1;
    }

    int buffer_call_family(const Expr *value) const {
        const auto *call = dyn_cast_or_null<CallExpr>(value != nullptr ? value->IgnoreParenCasts() : nullptr);
        const FunctionDecl *callee = call != nullptr ? library_callee(call) : nullptr;
        return callee != nullptr ? buffer_family(callee->getName()) : -1;
    }

    unsigned offset_of(const Stmt *stmt) const { return sm_.getFileOffset(sm_.getExpansionLoc(stmt->getBeginLoc())); }

    // Batch 47 statement facts: va_list operations (OC-0454), the calls and
    // results of the shared-buffer library functions (OC-0206) and tgmath
    // arguments of Boolean, character or enum type (OC-0208).
    void note_batch47(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        auto local_of = [](const Expr *expr) -> const VarDecl * {
            const auto *ref = dyn_cast<DeclRefExpr>(expr->IgnoreParenImpCasts());
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            return var != nullptr && var->hasLocalStorage() && !isa<ParmVarDecl>(var) ? var : nullptr;
        };
        const Decl *home = nullptr;
        if (const auto *arg = dyn_cast<VAArgExpr>(stmt)) {
            const VarDecl *list = local_of(arg->getSubExpr());
            home = enclosing_function_decl(arg);
            if (list != nullptr && home != nullptr) va_ops_[list].push_back({2, offset_of(arg), anchor_stmt(arg), home, arg->getBeginLoc()});
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            unsigned builtin = call->getBuiltinCallee();
            int kind = -1;
            if (builtin == Builtin::BI__builtin_va_start || builtin == Builtin::BI__builtin_va_copy) kind = 1;
            if (builtin == Builtin::BI__builtin_va_end) kind = 3;
            if (kind >= 0 && call->getNumArgs() >= 1) {
                const VarDecl *list = local_of(call->getArg(0));
                home = enclosing_function_decl(call);
                if (list != nullptr && home != nullptr) va_ops_[list].push_back({kind, offset_of(call), anchor_stmt(call), home});
            }
            const FunctionDecl *callee = library_callee(call);
            int family = callee != nullptr ? buffer_family(callee->getName()) : -1;
            if (family >= 0) {
                home = enclosing_function_decl(call);
                if (home != nullptr) buffer_calls_.push_back({family, offset_of(call), anchor_stmt(call), home});
            }
            llvm::StringRef name = callee != nullptr ? callee->getName() : "";
            if (!lang.CPlusPlus && name.starts_with("__tg_")) {
                for (const Expr *arg : call->arguments()) {
                    const Expr *inner = arg->IgnoreParenImpCasts();
                    if (const auto *cast = dyn_cast<CStyleCastExpr>(inner)) inner = cast->getSubExpr()->IgnoreParenImpCasts();
                    QualType type = inner->getType().getCanonicalType();
                    bool odd = type->isBooleanType() || type->isAnyCharacterType() || type->isEnumeralType();
                    // A character or Boolean constant is an int in C: look at what was written.
                    if (const auto *ref = dyn_cast<DeclRefExpr>(inner)) {
                        QualType declared = ref->getDecl()->getType().getCanonicalType();
                        odd = odd || declared->isBooleanType() || declared->isAnyCharacterType() || declared->isEnumeralType();
                    }
                    if (odd) add_ast_mark("tgmath_odd_argument", sm_.getFileLoc(inner->getBeginLoc()));
                }
            }
            return;
        }
        if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(one);
                if (var == nullptr || !var->hasLocalStorage() || var->getInit() == nullptr) continue;
                int family = buffer_call_family(var->getInit());
                home = enclosing_function_decl(group);
                if (family >= 0 && home != nullptr) buffer_values_[var].push_back({family, offset_of(group), group, home});
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->getOpcode() != BO_Assign) return;
            const VarDecl *var = local_of(binary->getLHS());
            home = enclosing_function_decl(binary);
            if (var != nullptr && home != nullptr) buffer_values_[var].push_back({buffer_call_family(binary->getRHS()), offset_of(binary), binary, home});
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || !var->getType()->isPointerType()) return;
        // A use reads the buffer: a call argument, a dereference, an index or a member access.
        auto parents = context_.getParents(*ref);
        const Stmt *node = ref;
        while (parents.size() == 1 && parents[0].get<ImplicitCastExpr>() != nullptr) {
            node = parents[0].get<ImplicitCastExpr>();
            parents = context_.getParents(*node);
        }
        if (parents.size() != 1) return;
        const Stmt *above = parents[0].get<Stmt>();
        bool reads = false;
        if (const auto *call = dyn_cast_or_null<CallExpr>(above)) reads = call->getCallee() != node;
        if (const auto *unary = dyn_cast_or_null<UnaryOperator>(above)) reads = unary->getOpcode() == UO_Deref;
        if (const auto *index = dyn_cast_or_null<ArraySubscriptExpr>(above)) reads = index->getBase() == node;
        if (const auto *member = dyn_cast_or_null<MemberExpr>(above)) reads = member->isArrow();
        home = enclosing_function_decl(ref);
        if (reads && home != nullptr) buffer_reads_[var].push_back({0, offset_of(ref), anchor_stmt(ref), home, ref->getBeginLoc()});
    }

    // Batch 47 unit facts: va_arg_indeterminate (the va_list's operation
    // before it in the source is va_end, which runs whenever it does, or there
    // is none and it is outside loops), stale_library_buffer (a read of a
    // shared-buffer result after a call of the same family that runs whenever
    // the read does) and vla_unchecked_size.
    void finish_batch47() {
        for (auto &entry : va_ops_) {
            std::vector<VaOp> &ops = entry.second;
            std::sort(ops.begin(), ops.end(), [](const VaOp &left, const VaOp &right) { return left.offset < right.offset; });
            for (size_t at = 0; at < ops.size(); ++at) {
                if (ops[at].kind != 2) continue;
                if (at == 0) continue;
                const VaOp &before = ops[at - 1];
                bool stale = before.kind == 3 && before.home == ops[at].home && unconditional_below(before.stmt, ops[at].stmt);
                if (stale) add_ast_mark("va_arg_indeterminate", ops[at].mark);
            }
        }
        for (const auto &entry : buffer_reads_) {
            auto values = buffer_values_.find(entry.first);
            if (values == buffer_values_.end()) continue;
            for (const VaOp &read : entry.second) {
                const VaOp *last = nullptr;
                for (const VaOp &value : values->second) {
                    if (value.home == read.home && value.offset < read.offset && (last == nullptr || value.offset > last->offset)) last = &value;
                }
                if (last == nullptr || last->kind < 0) continue;
                bool overwritten = false;
                for (const VaOp &call : buffer_calls_) {
                    if (call.kind != last->kind || call.home != read.home || call.offset <= last->offset || call.offset >= read.offset) continue;
                    if (stmt_contains(last->stmt, call.stmt)) continue;
                    overwritten = overwritten || unconditional_below(call.stmt, read.stmt);
                }
                if (overwritten) {
                    add_ast_mark("stale_library_buffer", sm_.getFileLoc(read.mark));
                    break;
                }
            }
        }
        for (const auto &size : vla_sizes_) {
            if (checked_params_.count(size.first) == 0) add_ast_mark("vla_unchecked_size", size.second);
        }
    }

    // The statement that holds `stmt` for path questions: the declaration
    // statement when it is part of a variable's initializer.
    const Stmt *anchor_stmt(const Stmt *stmt) const {
        DynTypedNode node = DynTypedNode::create(*stmt);
        for (int depth = 0; depth < 256; ++depth) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return stmt;
            if (const auto *var = parents[0].get<VarDecl>()) {
                auto above = context_.getParents(*var);
                const Stmt *group = above.size() == 1 ? above[0].get<DeclStmt>() : nullptr;
                return group != nullptr ? group : stmt;
            }
            if (parents[0].get<Stmt>() == nullptr) return stmt;
            node = parents[0];
        }
        return stmt;
    }

    // Does `outer` contain `inner` (or is it)?
    bool stmt_contains(const Stmt *outer, const Stmt *inner) const {
        std::vector<const Stmt *> chain = stmt_chain(inner);
        return std::find(chain.begin(), chain.end(), outer) != chain.end();
    }

    // Batch 46 statement facts: tgmath_mixed (OC-0209, C: a tgmath.h macro
    // call whose floating arguments differ in type), float_bits (OC-0249, C++:
    // memcpy or memmove between a floating object and an integer one, or a
    // cast of a pointer to floating to a pointer to a non-character integer)
    // and dynamic_type_in_ctor (OC-0285, C++: a virtual call on this, typeid
    // of *this or dynamic_cast of this in a constructor or destructor).
    void note_batch46(const Stmt *stmt) {
        const LangOptions &lang = context_.getLangOpts();
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call != nullptr && !isa<CXXMemberCallExpr>(call)) {
            const FunctionDecl *callee = library_callee(call);
            llvm::StringRef name = callee != nullptr ? callee->getName() : "";
            if (!lang.CPlusPlus && name.starts_with("__tg_") && call->getNumArgs() >= 2) {
                QualType first;
                for (const Expr *arg : call->arguments()) {
                    const Expr *inner = arg->IgnoreParenImpCasts();
                    if (const auto *cast = dyn_cast<CStyleCastExpr>(inner)) inner = cast->getSubExpr()->IgnoreParenImpCasts();
                    QualType type = inner->getType().getCanonicalType().getUnqualifiedType();
                    if (!type->isRealFloatingType()) continue;
                    if (first.isNull()) {
                        first = type;
                    } else if (type != first) {
                        add_ast_mark("tgmath_mixed", sm_.getFileLoc(inner->getBeginLoc()));
                        break;
                    }
                }
            }
            if (lang.CPlusPlus && (name == "memcpy" || name == "memmove" || name == "__builtin_memcpy") && call->getNumArgs() == 3) {
                QualType target = written_pointee(call->getArg(0));
                QualType source = written_pointee(call->getArg(1));
                auto floating = [](QualType type) { return !type.isNull() && type->isRealFloatingType(); };
                auto integer = [](QualType type) { return !type.isNull() && type->isIntegerType() && !type->isAnyCharacterType() && !type->isEnumeralType(); };
                if ((floating(target) && integer(source)) || (integer(target) && floating(source))) add_ast_mark("float_bits", call->getBeginLoc());
            }
            return;
        }
        if (const auto *cast = dyn_cast<ExplicitCastExpr>(stmt)) {
            if (!lang.CPlusPlus || isa<CXXFunctionalCastExpr>(cast) || cast->isValueDependent()) return;
            QualType from = cast->getSubExpr()->IgnoreParenImpCasts()->getType();
            QualType to = cast->getType();
            if (const auto *dynamic = dyn_cast<CXXDynamicCastExpr>(cast)) {
                if (isa<CXXThisExpr>(dynamic->getSubExpr()->IgnoreParenImpCasts()) && in_structor(dynamic)) add_ast_mark("dynamic_type_in_ctor", dynamic->getBeginLoc());
                return;
            }
            bool punned = from->isPointerType() && to->isPointerType() && from->getPointeeType()->isRealFloatingType() &&
                          to->getPointeeType()->isIntegerType() && !to->getPointeeType()->isAnyCharacterType() && !to->getPointeeType()->isEnumeralType();
            if (punned) add_ast_mark("float_bits", cast->getBeginLoc());
            return;
        }
        if (const auto *type_id = dyn_cast<CXXTypeidExpr>(stmt)) {
            if (type_id->isTypeOperand()) return;
            const auto *deref = dyn_cast<UnaryOperator>(type_id->getExprOperand()->IgnoreParenImpCasts());
            if (deref != nullptr && deref->getOpcode() == UO_Deref && isa<CXXThisExpr>(deref->getSubExpr()->IgnoreParenImpCasts()) && in_structor(type_id)) {
                add_ast_mark("dynamic_type_in_ctor", type_id->getBeginLoc());
            }
            return;
        }
        const auto *member_call = dyn_cast<CXXMemberCallExpr>(stmt);
        if (member_call == nullptr) return;
        const auto *member = dyn_cast<MemberExpr>(member_call->getCallee()->IgnoreParens());
        const CXXMethodDecl *method = member_call->getMethodDecl();
        if (member == nullptr || method == nullptr || !method->isVirtual() || member->hasQualifier() || method->hasAttr<FinalAttr>()) return;
        if (method->getParent()->hasAttr<FinalAttr>() || !isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts())) return;
        if (in_structor(member_call)) add_ast_mark("dynamic_type_in_ctor", member->getMemberLoc());
    }

    // Is `stmt` directly in a constructor or destructor (also its member
    // initializers), not in a lambda or a template?
    bool in_structor(const Stmt *stmt) const {
        const Decl *home = enclosing_function_decl(stmt);
        if (home == nullptr || !(isa<CXXConstructorDecl>(home) || isa<CXXDestructorDecl>(home))) return false;
        return !cast<FunctionDecl>(home)->isDependentContext();
    }

    // Batch 45 declaration facts: unaligned_redeclaration (OC-0184, C: a
    // declaration of an object without the alignas that another declaration
    // of it has).
    void note_batch45_decl(const Decl *decl) {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || context_.getLangOpts().CPlusPlus || !user_location(sm_, var->getLocation())) return;
        auto written = [](const VarDecl *one) {
            for (const auto *attr : one->specific_attrs<AlignedAttr>()) {
                if (!attr->isInherited() && attr->isAlignas()) return true;
            }
            return false;
        };
        if (written(var)) return;
        for (const VarDecl *other : var->redecls()) {
            if (other != var && written(other)) {
                add_ast_mark("unaligned_redeclaration", var->getBeginLoc());
                return;
            }
        }
    }

    // The object a pointer expression points to when it is the address of a
    // const object, cast to a pointer to mutable: (T *)&object or (T *)array.
    const VarDecl *cast_const_object(const Expr *pointer, int depth) const {
        const Expr *bare = pointer->IgnoreParenImpCasts();
        if (const auto *ref = dyn_cast<DeclRefExpr>(bare)) {
            const auto *local = dyn_cast<VarDecl>(ref->getDecl());
            if (depth > 0 || local == nullptr || !local->hasLocalStorage() || isa<ParmVarDecl>(local) || local->getInit() == nullptr) return nullptr;
            if (reassigned_locals_.count(local) > 0) return nullptr;
            return cast_const_object(local->getInit(), depth + 1);
        }
        const auto *cast = dyn_cast<ExplicitCastExpr>(bare);
        if (cast == nullptr) return nullptr;
        const Expr *inner = cast->getSubExpr()->IgnoreParenImpCasts();
        if (const auto *address = dyn_cast<UnaryOperator>(inner)) {
            if (address->getOpcode() != UO_AddrOf) return nullptr;
            inner = address->getSubExpr()->IgnoreParens();
        } else if (!inner->getType()->isArrayType()) {
            return nullptr;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(inner);
        const auto *object = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (object == nullptr || object->getType()->isReferenceType() || isa<ParmVarDecl>(object)) return nullptr;
        return context_.getBaseElementType(object->getType()).isConstQualified() ? object : nullptr;
    }

    // Batch 45 statement facts: const_object_write (OC-0427, a write through a
    // pointer that casts const away from the address of a const object, also
    // through a local pointer set once) and the uses of uninitialised
    // automatic atomics (OC-0188).
    void note_batch45(const Stmt *stmt) {
        const Expr *target = nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (binary->isAssignmentOp()) target = binary->getLHS();
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
            if (unary->getOpcode() == UO_AddrOf) {
                if (const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParens())) {
                    if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) reassigned_locals_.insert(var);
                }
            }
        }
        if (target != nullptr) {
            const Expr *place = target->IgnoreParens();
            if (const auto *ref = dyn_cast<DeclRefExpr>(place)) {
                if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) reassigned_locals_.insert(var);
            }
            const Expr *pointer = nullptr;
            if (const auto *deref = dyn_cast<UnaryOperator>(place)) {
                if (deref->getOpcode() == UO_Deref) pointer = deref->getSubExpr();
            }
            if (const auto *index = dyn_cast<ArraySubscriptExpr>(place)) pointer = index->getBase();
            if (const auto *member = dyn_cast<MemberExpr>(place)) {
                const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
                if (member->isArrow() && (field == nullptr || !field->isMutable())) pointer = member->getBase();
            }
            if (pointer != nullptr && !target->isValueDependent()) {
                const auto *ref = dyn_cast<DeclRefExpr>(pointer->IgnoreParenImpCasts());
                const auto *local = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
                if (local != nullptr) {
                    const_writes_through_.push_back({local, target->getBeginLoc()});
                } else if (cast_const_object(pointer, 0) != nullptr) {
                    add_ast_mark("const_object_write", target->getBeginLoc());
                }
            }
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || context_.getLangOpts().CPlusPlus || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || var->getInit() != nullptr || !var->getType()->isAtomicType()) return;
        AtomicUse use;
        use.offset = sm_.getFileOffset(sm_.getExpansionLoc(ref->getBeginLoc()));
        use.looped = enclosing_loop(ref) != nullptr;
        auto parents = context_.getParents(*ref);
        const auto *address = parents.size() == 1 ? parents[0].get<UnaryOperator>() : nullptr;
        if (address != nullptr && address->getOpcode() == UO_AddrOf) {
            const Stmt *node = address;
            for (int step = 0; step < 4; ++step) {
                auto above = context_.getParents(*node);
                if (above.size() != 1) break;
                if (const auto *atomic = above[0].get<AtomicExpr>()) {
                    AtomicExpr::AtomicOp op = atomic->getOp();
                    use.read = atomic->getPtr() == node && op != AtomicExpr::AO__c11_atomic_init && op != AtomicExpr::AO__c11_atomic_store;
                    use.loc = sm_.getFileLoc(address->getBeginLoc());
                    break;
                }
                const Stmt *next = above[0].get<Stmt>();
                if (next == nullptr || !(isa<ParenExpr>(next) || isa<ImplicitCastExpr>(next))) break;
                node = next;
            }
        }
        atomic_uses_[var].push_back(use);
    }

    // Batch 45 unit facts: const_object_write through a local pointer, and
    // uninitialised_atomic_read (the first use of an uninitialised automatic
    // atomic in the source is an atomic read, outside any loop).
    void finish_batch45() {
        for (const auto &write : const_writes_through_) {
            const VarDecl *local = write.first;
            if (!local->hasLocalStorage() || isa<ParmVarDecl>(local) || local->getInit() == nullptr || reassigned_locals_.count(local) > 0) continue;
            if (cast_const_object(local->getInit(), 1) == nullptr) continue;
            add_ast_mark("const_object_write", write.second);
        }
        for (auto &entry : atomic_uses_) {
            std::vector<AtomicUse> &uses = entry.second;
            std::sort(uses.begin(), uses.end(), [](const AtomicUse &left, const AtomicUse &right) { return left.offset < right.offset; });
            if (!uses.empty() && uses.front().read && !uses.front().looped) add_ast_mark("uninitialised_atomic_read", uses.front().loc);
        }
    }

    // Batch 44 statement facts: the operator and right operand of shifts and
    // divisions (OC-0091, OC-0445, matched with Clang's diagnostics, which
    // leave out unreachable code), divisions by an unchecked parameter
    // (OC-0445) and va_arg of a promotable type (OC-0429).
    void note_batch44(const Stmt *stmt) {
        if (const auto *arg = dyn_cast<VAArgExpr>(stmt)) {
            QualType type = arg->getWrittenTypeInfo() != nullptr ? arg->getWrittenTypeInfo()->getType() : arg->getType();
            type = type.getCanonicalType().getUnqualifiedType();
            bool promoted = !type->isDependentType() && (context_.isPromotableIntegerType(type) || type->isSpecificBuiltinType(BuiltinType::Float));
            if (promoted) add_ast_mark("va_arg_promoted", arg->getBeginLoc());
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            BinaryOperatorKind kind = binary->getOpcode();
            const Expr *rhs = binary->getRHS();
            bool shift = kind == BO_Shl || kind == BO_Shr || kind == BO_ShlAssign || kind == BO_ShrAssign;
            bool divide = kind == BO_Div || kind == BO_Rem || kind == BO_DivAssign || kind == BO_RemAssign;
            if (!shift && !divide) return;
            operator_rhs_[binary->getOperatorLoc()] = rhs->getBeginLoc();
            if (!divide || !rhs->getType()->isIntegerType() || binary->isValueDependent() || binary->isTypeDependent()) return;
            const auto *ref = dyn_cast<DeclRefExpr>(rhs->IgnoreParenImpCasts());
            const auto *param = ref != nullptr ? dyn_cast<ParmVarDecl>(ref->getDecl()) : nullptr;
            const auto *fn = dyn_cast_or_null<FunctionDecl>(enclosing_function_decl(binary));
            if (param == nullptr || fn == nullptr || fn->isTemplateInstantiation() || param->getDeclContext() != fn) return;
            parameter_divisors_.push_back({param, rhs->getBeginLoc()});
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        const auto *param = ref != nullptr ? dyn_cast<ParmVarDecl>(ref->getDecl()) : nullptr;
        if (param == nullptr || checked_params_.count(param) > 0) return;
        // A test inside assert is gone with NDEBUG and does not count.
        for (SourceLocation at = ref->getBeginLoc(); at.isMacroID(); at = sm_.getImmediateMacroCallerLoc(at)) {
            if (Lexer::getImmediateMacroName(at, sm_, context_.getLangOpts()) == "assert") return;
        }
        // A parameter that is compared, tested, written or has its address taken counts as checked.
        const Stmt *node = ref;
        for (int step = 0; step < 8; ++step) {
            auto parents = context_.getParents(*node);
            if (parents.size() != 1) {
                checked_params_.insert(param);
                return;
            }
            const Stmt *above = parents[0].get<Stmt>();
            if (above == nullptr) return;
            if (isa<ParenExpr>(above) || isa<ImplicitCastExpr>(above) || isa<ExplicitCastExpr>(above)) {
                node = above;
                continue;
            }
            bool tested = false;
            if (const auto *binary = dyn_cast<BinaryOperator>(above)) {
                tested = binary->isComparisonOp() || binary->isLogicalOp() || (binary->isAssignmentOp() && binary->getLHS() == node);
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(above)) {
                tested = unary->getOpcode() == UO_LNot || unary->getOpcode() == UO_AddrOf || unary->isIncrementDecrementOp();
            }
            if (const auto *branch = dyn_cast<IfStmt>(above)) tested = branch->getCond() == node;
            if (const auto *loop = dyn_cast<WhileStmt>(above)) tested = loop->getCond() == node;
            if (const auto *loop = dyn_cast<DoStmt>(above)) tested = loop->getCond() == node;
            if (const auto *loop = dyn_cast<ForStmt>(above)) tested = loop->getCond() == node;
            if (const auto *choice = dyn_cast<SwitchStmt>(above)) tested = choice->getCond() == node;
            if (const auto *choice = dyn_cast<ConditionalOperator>(above)) tested = choice->getCond() == node;
            if (isa<BinaryConditionalOperator>(above)) tested = true;
            if (tested) checked_params_.insert(param);
            return;
        }
    }

    // Batch 44 unit facts: shift_out_of_range and zero_divisor from Clang's
    // diagnostics at the right operand, unchecked parameter divisors, and
    // format_mismatch (OC-0437) from the format string diagnostics.
    void finish_batch44() {
        if (diag_sink != nullptr) {
            for (const DiagSeen &one : *diag_sink) {
                unsigned id = one.id;
                if (one.loc.isInvalid()) continue;
                auto found = operator_rhs_.find(one.loc);
                SourceLocation rhs = found != operator_rhs_.end() ? found->second : one.loc;
                if (id == diag::warn_shift_gt_typewidth || id == diag::warn_shift_negative) add_ast_mark("shift_out_of_range", rhs);
                if (id == diag::warn_remainder_division_by_zero) add_ast_mark("zero_divisor", rhs);
                if (format_diagnostic(id)) add_ast_mark("format_mismatch", one.loc);
                if (id == diag::err_undeclared_var_use && one.macro_name) add_ast_mark("library_macro_object", one.loc);
                if (id == diag::warn_uninit_var || id == diag::warn_uninit_self_reference_in_init) add_ast_mark("read_before_write", one.loc);
                if (id == diag::warn_sometimes_uninit_var) add_ast_mark("read_before_write", one.use.isValid() ? one.use : one.loc);
            }
        }
        for (const auto &divisor : parameter_divisors_) {
            if (checked_params_.count(divisor.first) == 0) add_ast_mark("unchecked_divisor", divisor.second);
        }
    }

    // Batch 43 unit facts: single_function_static (OC-0054), pointer_could_be_const
    // (OC-0058: a pointer parameter of a defined function whose address is not
    // taken, not virtual, pointing to a non-const object type that is not void,
    // a pointer or written through a typedef, every use of it read only) and
    // could_be_const (OC-0260, C++: a local never modified per Clang's
    // ExprMutationAnalyzer).  Neither is set for a name that code skipped by #if
    // in the same body writes: another build may modify it there.
    // OC-0054: an object its one function modifies keeps its value between calls;
    // inside the function it would be a static local, which OC-0333 rejects.
    bool keeps_state(const VarDecl *var, const Decl *home) {
        const auto *fn = dyn_cast<FunctionDecl>(home);
        const FunctionDecl *defined = fn != nullptr ? fn->getDefinition() : nullptr;
        const Stmt *body = defined != nullptr ? defined->getBody() : nullptr;
        if (body == nullptr) return true;
        QualType type = var->getType();
        if (type->isReferenceType()) type = type->getPointeeType();
        if (type.isConstQualified() && !type->isRecordType()) return false;
        if (!mutation_analyzer(body).isMutated(var)) return false;
        if (type->isRecordType()) return true;  // a mutex, a cache, an object in use across calls
        // A scalar or an array keeps its value only for a later read: when the
        // function's first use of it is a plain assignment, each call sets it anew.
        const DeclRefExpr *first = first_reference(body, var);
        return first == nullptr || !assigned_first(first);
    }

    static const DeclRefExpr *first_reference(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr) return nullptr;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (ref->getDecl()->getCanonicalDecl() == var->getCanonicalDecl()) return ref;
        }
        for (const Stmt *child : stmt->children()) {
            if (const DeclRefExpr *found = first_reference(child, var)) return found;
        }
        return nullptr;
    }

    // The reference is the target of a plain assignment, also through a subscript
    // or a member access (`table[i] = 0`, `state.count = 0`).
    bool assigned_first(const DeclRefExpr *ref) {
        const Stmt *child = ref;
        for (int depth = 0; depth < 8; ++depth) {
            auto parents = context_.getParents(*child);
            if (parents.size() != 1) return false;
            const Stmt *parent = parents[0].get<Stmt>();
            if (parent == nullptr) return false;
            if (const auto *binary = dyn_cast<BinaryOperator>(parent)) {
                return binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParens() == child;
            }
            if (const auto *cast = dyn_cast<ImplicitCastExpr>(parent)) {
                if (cast->getCastKind() != CK_ArrayToPointerDecay) return false;
            } else if (const auto *subscript = dyn_cast<ArraySubscriptExpr>(parent)) {
                if (subscript->getBase()->IgnoreParenImpCasts() != dyn_cast<Expr>(child)->IgnoreParenImpCasts()) return false;
            } else if (const auto *member = dyn_cast<MemberExpr>(parent)) {
                if (member->isArrow()) return false;
            } else if (!isa<ParenExpr>(parent)) {
                return false;
            }
            child = parent;
        }
        return false;
    }

    void finish_batch43() {
        for (const auto &entry : static_users_) {
            const VarDecl *var = entry.first;
            bool placed = var->getLocation().isMacroID() || var->hasAttr<SectionAttr>() || var->hasAttr<UsedAttr>();
            if (entry.second.size() == 1 && *entry.second.begin() != nullptr && static_escapes_.count(var) == 0 && !var->getType().isVolatileQualified() && !placed &&
                !keeps_state(var, *entry.second.begin())) {
                add_ast_mark("single_function_static", var->getLocation());
            }
        }
        for (const FunctionDecl *fn : defined_functions_) {
            const auto *method = dyn_cast<CXXMethodDecl>(fn);
            bool fixed = (method != nullptr && (method->isVirtual() || method->getParent()->isLambda())) || decayed_functions_.count(fn->getCanonicalDecl()) > 0 || fn->isMain() ||
                         fn->isDependentContext() || fn->isTemplateInstantiation() || fn->getLocation().isMacroID();
            const Stmt *body = fn->getBody();
            if (fixed || body == nullptr) continue;
            std::map<const ParmVarDecl *, std::vector<const DeclRefExpr *>> uses;
            std::vector<const Stmt *> work = {body};
            std::vector<const VarDecl *> locals;
            std::set<const VarDecl *> alone;
            while (!work.empty()) {
                const Stmt *node = work.back();
                work.pop_back();
                if (node == nullptr) continue;
                if (const auto *ref = dyn_cast<DeclRefExpr>(node)) {
                    if (const auto *param = dyn_cast<ParmVarDecl>(ref->getDecl())) uses[param].push_back(ref);
                }
                if (const auto *group = dyn_cast<DeclStmt>(node)) {
                    for (const Decl *one : group->decls()) {
                        if (const auto *var = dyn_cast<VarDecl>(one)) locals.push_back(var);
                    }
                    if (group->isSingleDecl()) {
                        if (const auto *var = dyn_cast<VarDecl>(group->getSingleDecl())) alone.insert(var);
                    }
                }
                if (isa<LambdaExpr>(node)) continue;
                for (const Stmt *child : node->children()) work.push_back(child);
            }
            for (const ParmVarDecl *param : fn->parameters()) {
                QualType type = param->getType();
                if (!type->isPointerType() || isa<TypedefType>(type.getTypePtr()) || param->getTypeSourceInfo() == nullptr) continue;
                QualType pointee = type->getPointeeType();
                if (pointee.isConstQualified() || pointee->isVoidType() || pointee->isPointerType() || pointee->isFunctionType() || pointee->isDependentType()) continue;
                if (isa<TypedefType>(param->getTypeSourceInfo()->getType().getTypePtr())) continue;
                auto found = uses.find(param);
                if (found == uses.end() || found->second.empty()) continue;
                bool read_only = true;
                bool used = false;
                for (const DeclRefExpr *use : found->second) {
                    read_only = read_only && read_only_use(use, 0, 0);
                    used = used || !voided(use);
                }
                if (read_only && used && skipped_body_names(fn).count(param->getName().str()) == 0) {
                    add_ast_mark("pointer_could_be_const", param->getBeginLoc());
                }
            }
            if (!context_.getLangOpts().CPlusPlus) continue;
            for (const VarDecl *var : locals) {
                QualType type = var->getType();
                bool candidate = var->hasLocalStorage() && !isa<ParmVarDecl>(var) && var->getInit() != nullptr && !type.isConstQualified() &&
                                 !type->isReferenceType() && !type.isVolatileQualified() && !type->isDependentType() && !isa<DecompositionDecl>(var) &&
                                 !var->isExceptionVariable() && !var->getLocation().isMacroID() && !var->isCXXForRangeDecl() &&
                                 !var->isImplicit() &&  // __range, __begin, __end of a range-based for
                                 user_location(sm_, var->getLocation()) && !type->isRecordType() && !type->isArrayType();
                if (!candidate) continue;
                if (!mutated_in_function(var) && skipped_body_names(fn).count(var->getName().str()) == 0) {
                    add_ast_mark("could_be_const", var->getLocation());
                    if (alone.count(var) > 0) note_const_fix(var);
                }
            }
        }
    }

    // Batch 39: atomic_member (a member of an _Atomic structure or union
    // accessed directly).
    void note_batch39(const Stmt *stmt) {
        const auto *member = dyn_cast<MemberExpr>(stmt);
        if (member == nullptr) return;
        QualType base = member->getBase()->IgnoreParenImpCasts()->getType();
        if (member->isArrow() && base->isPointerType()) base = base->getPointeeType();
        if (!base.isNull() && base->isAtomicType()) add_ast_mark("atomic_member", member->getBeginLoc());
    }

    // OC-0179 in C: obsolescent (a function declared or defined without a
    // prototype, before C23; a storage class written after a type keyword or
    // qualifier).
    void note_obsolescent(const Decl *decl) {
        const LangOptions &lang = context_.getLangOpts();
        if (lang.CPlusPlus || decl->isImplicit() || !user_location(sm_, decl->getLocation()) || decl->getLocation().isMacroID()) return;
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn != nullptr && !lang.requiresStrictPrototypes() && !fn->hasWrittenPrototype() && fn->getBuiltinID() == 0) {
            add_ast_mark("obsolescent", fn->getLocation());
            return;
        }
        const auto *var = dyn_cast<VarDecl>(decl);
        bool storage = isa<TypedefDecl>(decl) || (fn != nullptr && fn->getStorageClass() != SC_None) ||
                       (var != nullptr && (var->getStorageClass() != SC_None || var->getTSCSpec() != TSCS_unspecified));
        if (!storage || isa<ParmVarDecl>(decl) || decl->getBeginLoc().isMacroID()) return;
        static const std::set<std::string> storage_words = {"static", "extern", "typedef", "_Thread_local", "thread_local", "register", "auto"};
        static const std::set<std::string> type_words = {"int", "char", "short", "long", "signed", "unsigned", "float", "double",
                                                         "void", "_Bool", "bool", "const", "volatile", "restrict", "_Atomic", "_Complex"};
        SourceLocation at = decl->getBeginLoc();
        unsigned stop = sm_.getFileOffset(decl->getLocation());
        FileID fid = sm_.getFileID(at);
        bool typed = false;
        for (int step = 0; step < 64 && at.isValid() && sm_.getFileID(at) == fid && sm_.getFileOffset(at) < stop; ++step) {
            Token tok;
            if (Lexer::getRawToken(at, tok, sm_, lang, true)) break;
            if (!tok.is(tok::raw_identifier)) break;
            std::string word = tok.getRawIdentifier().str();
            if (storage_words.count(word) > 0 && typed) {
                add_ast_mark("obsolescent", tok.getLocation());
                break;
            }
            if (type_words.count(word) == 0 && storage_words.count(word) == 0) break;
            if (type_words.count(word) > 0) typed = true;
            at = tok.getEndLoc();
        }
    }

    // The start of the declaration whose name is at `loc`, else `loc`.
    SourceLocation declaration_begin(SourceLocation loc) const {
        auto found = decl_begins_.find(loc.getRawEncoding());
        return found != decl_begins_.end() && found->second.isValid() ? found->second : loc;
    }

    // The # of the directive whose name is at `loc` (same line), else `loc`.
    SourceLocation directive_hash(SourceLocation loc) const {
        SourceLocation at = sm_.getExpansionLoc(loc);
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(at);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(place.first, &invalid);
        if (invalid || place.second > buffer.size()) return loc;
        unsigned offset = place.second;
        while (offset > 0 && buffer[offset - 1] != '\n' && buffer[offset - 1] != '#') --offset;
        if (offset == 0 || buffer[offset - 1] != '#') return loc;
        return sm_.getComposedLoc(place.first, offset - 1);
    }

    void finish_batch37() {
        for (const auto &use : stream_uses_) {
            for (const auto &close : stream_closes_) {
                if (close.first != use.first || !sequenced_before(close.second, use.second) || !unconditional_below(close.second, use.second)) continue;
                bool renewed = false;
                for (const auto &write : stream_writes_) {
                    if (write.first == use.first && sequenced_before(close.second, write.second) && !sequenced_before(use.second, write.second)) renewed = true;
                }
                if (!renewed) {
                    add_ast_mark("closed_stream_use", use.second->getBeginLoc());
                    break;
                }
            }
        }
    }

    // ~ or << of an operand narrower than int (promoted), not cast at once to an
    // integer type narrower than int (C++).
    bool small_bitwise(const Expr *expr) const {
        if (!context_.getLangOpts().CPlusPlus) return false;
        {
            const Expr *bare = expr->IgnoreParens();
            const auto *bare_unary = dyn_cast<UnaryOperator>(bare);
            const auto *bare_binary = dyn_cast<BinaryOperator>(bare);
            if (!(bare_unary != nullptr && bare_unary->getOpcode() == UO_Not) && !(bare_binary != nullptr && bare_binary->getOpcode() == BO_Shl)) return false;
            auto up = context_.getParents(*expr);
            if (up.size() == 1 && up[0].get<ParenExpr>() != nullptr) return false;
        }
        const Expr *whole = expr;
        expr = expr->IgnoreParens();
        const Expr *operand = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(expr)) {
            if (unary->getOpcode() == UO_Not) operand = unary->getSubExpr();
        } else if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
            if (binary->getOpcode() == BO_Shl) operand = binary->getLHS();
        }
        if (operand == nullptr || expr->isValueDependent() || expr->getType()->isDependentType()) return false;
        QualType held = without_implicit_casts(operand)->getType();
        if (held.isNull() || !held->isIntegerType() || held->isBooleanType() || held->isDependentType()) return false;
        if (context_.getTypeSize(held) >= context_.getTypeSize(context_.IntTy)) return false;
        if (operand->isIntegerConstantExpr(context_)) return false;
        DynTypedNode node = DynTypedNode::create(*whole);
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return true;
            node = parents[0];
            if (node.get<ParenExpr>() != nullptr || node.get<ImplicitCastExpr>() != nullptr) continue;
            if (const auto *cast = node.get<ExplicitCastExpr>()) {
                QualType target = cast->getType();
                return !(target->isIntegerType() && context_.getTypeSize(target) < context_.getTypeSize(context_.IntTy));
            }
            return true;
        }
    }

    // A plain or signed char value widened for use as a number: an explicit cast
    // to a wider integer type, an array index, or the argument of a ctype
    // function (on the char expression).  Constants and a value cast to signed
    // char on purpose are left out.
    bool char_widened(const Expr *expr) const {
        if (isa<ImplicitCastExpr>(expr) || isa<ParenExpr>(expr) || !character_value(expr)) return false;
        DynTypedNode node = DynTypedNode::create(*expr);
        const Stmt *below = expr;
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return false;
            node = parents[0];
            if (const auto *paren = node.get<ParenExpr>()) { below = paren; continue; }
            if (const auto *cast = node.get<ImplicitCastExpr>()) {
                if (cast->getCastKind() == CK_LValueToRValue || cast->getCastKind() == CK_IntegralCast) { below = cast; continue; }
                return false;
            }
            break;
        }
        if (node.get<ExplicitCastExpr>() != nullptr) return false;
        if (const auto *index = node.get<ArraySubscriptExpr>()) return index->getIdx() == below;
        if (const auto *call = node.get<CallExpr>()) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee == nullptr || callee->getIdentifier() == nullptr || call->getNumArgs() != 1 || call->getArg(0) != below) return false;
            SourceLocation declared = sm_.getSpellingLoc(callee->getLocation());
            if (declared.isInvalid() || !sm_.isInSystemHeader(declared)) return false;
            static const std::set<std::string> ctype = {"isalnum", "isalpha", "isblank", "iscntrl", "isdigit", "isgraph",
                                                        "islower", "isprint", "ispunct", "isspace", "isupper",
                                                        "isxdigit", "tolower", "toupper"};
            return ctype.count(callee->getName().str()) > 0;
        }
        return false;
    }

    // A character value: plain char, or signed char not named by a typedef
    // (int8_t, ImS8 and the like are small integers).  Constants, character
    // literals, deliberate casts and ?: between constants are left out.
    bool character_value(const Expr *operand) const {
        QualType held = operand->getType();
        if (held.isNull() || operand->isValueDependent()) return false;
        QualType canonical = held.getCanonicalType();
        bool plain = canonical->isSpecificBuiltinType(BuiltinType::Char_S);
        bool written_signed = canonical->isSpecificBuiltinType(BuiltinType::SChar) && !isa<TypedefType>(held.getTypePtr()) &&
                              held->getAs<TypedefType>() == nullptr;
        if (!plain && !written_signed) return false;
        if (isa<CharacterLiteral>(operand) || isa<ExplicitCastExpr>(operand)) return false;
        if (const auto *choice = dyn_cast<ConditionalOperator>(operand)) {
            const Expr *yes = choice->getTrueExpr()->IgnoreParenImpCasts(), *no = choice->getFalseExpr()->IgnoreParenImpCasts();
            if (yes->isIntegerConstantExpr(context_) && no->isIntegerConstantExpr(context_)) return false;
        }
        return !operand->isIntegerConstantExpr(context_);
    }

    // An explicit cast of a plain or signed char value to a wider integer type.
    bool char_cast_widened(const ExplicitCastExpr *cast) const {
        QualType target = cast->getType();
        if (target.isNull() || target->isDependentType() || !target->isIntegerType() || target->isBooleanType() ||
            target->isAnyCharacterType() || context_.getTypeSize(target) <= context_.getTypeSize(context_.CharTy)) return false;
        if (target->isEnumeralType()) return false;
        return character_value(cast->getSubExpr()->IgnoreParenImpCasts());
    }

    // Side effects other than `self` in a full expression: assignments, compound
    // assignments, other builtin ++/--, new, delete, throw, and calls of
    // functions known to have an effect (a visible body judged by
    // pure_function, a library function that is not pure).  Calls of
    // functions without a visible body outside the system headers, calls
    // through pointers and reads of volatile objects are not counted.
    // Unevaluated operands, statement expressions and lambdas are not entered.
    bool other_effect(const Stmt *stmt, const Stmt *self) {
        if (stmt == nullptr) return false;
        if (isa<UnaryExprOrTypeTraitExpr>(stmt) || isa<StmtExpr>(stmt) || isa<LambdaExpr>(stmt) ||
            isa<GenericSelectionExpr>(stmt) || isa<CXXTypeidExpr>(stmt) || isa<CXXNoexceptExpr>(stmt) ||
            isa<DeclRefExpr>(stmt)) return false;
        if (stmt != self) {
            if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) return true;
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) return true;
            }
            if (const auto *op = dyn_cast<CXXOperatorCallExpr>(stmt)) {
                if (op->isAssignmentOp()) return true;
            }
            if (isa<CXXThrowExpr>(stmt) || isa<CXXNewExpr>(stmt) || isa<CXXDeleteExpr>(stmt)) return true;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                const FunctionDecl *definition = nullptr;
                bool known = callee != nullptr && ((callee->hasBody(definition) && definition != nullptr) || callee->getBuiltinID() != 0 ||
                                                   sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation())));
                if (known && !callee->isDependentContext()) {
                    // the standard library by its contract: std::to_string(n++)
                    // changes nothing but n; push_back or getline change their objects
                    if (in_std(callee) && sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation()))) {
                        if (std_call_effect(call, nullptr) != nullptr) return true;
                    } else if (!pure_function(callee, 0)) {
                        return true;
                    }
                }
            }
        }
        for (const Stmt *child : stmt->children()) {
            if (other_effect(child, self)) return true;
        }
        return false;
    }

    // A builtin ++/-- whose full expression has another side effect (not in the
    // third clause of a for header, not in a macro of a system header).
    bool increment_with_effects(const UnaryOperator *unary) {
        if (unary->isTypeDependent() || unary->isValueDependent()) return false;
        const Expr *top = full_expression(unary);
        auto parents = context_.getParents(*top);
        if (parents.size() == 1) {
            if (const auto *loop = parents[0].get<ForStmt>()) {
                if (loop->getInc() == top) return false;
            }
        }
        return other_effect(top, unary);
    }

    // A lambda that leaves the call: returned, assigned to a member or a static
    // variable, given to std::thread, std::jthread or std::async, or added to a
    // member container.  Shapes: escaping_default (written [=] or [&]),
    // escaping_this (this captured implicitly).
    void note_lambda(const LambdaExpr *lambda, NodeRec &rec) {
        if (lambda->getCaptureDefault() == LCD_None) return;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Expr *>(lambda));
        const Expr *below = lambda;
        bool escapes = false;
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) break;
            node = parents[0];
            const Expr *outer = node.get<Expr>();
            if (outer != nullptr && (isa<ImplicitCastExpr>(outer) || isa<MaterializeTemporaryExpr>(outer) ||
                                     isa<CXXBindTemporaryExpr>(outer) || isa<ExprWithCleanups>(outer) ||
                                     isa<ParenExpr>(outer) || isa<CXXFunctionalCastExpr>(outer))) {
                below = outer;
                continue;
            }
            if (const auto *make = dyn_cast_or_null<CXXConstructExpr>(outer)) {
                if (std_class(make->getType(), "thread") || std_class(make->getType(), "jthread")) { escapes = true; break; }
                if (make->getNumArgs() >= 1 && make->getArg(0) == below) { below = outer; continue; }
                break;
            }
            if (node.get<ReturnStmt>() != nullptr) { escapes = true; break; }
            if (const auto *var = node.get<VarDecl>()) { escapes = var->hasGlobalStorage() && !var->isConstexpr(); break; }
            if (const auto *op = dyn_cast_or_null<CXXOperatorCallExpr>(outer)) {
                escapes = op->isAssignmentOp() && op->getNumArgs() == 2 && op->getArg(1) == below && stored_far(op->getArg(0));
                break;
            }
            if (const auto *binary = dyn_cast_or_null<BinaryOperator>(outer)) {
                escapes = binary->isAssignmentOp() && binary->getRHS() == below && stored_far(binary->getLHS());
                break;
            }
            if (const auto *member_call = dyn_cast_or_null<CXXMemberCallExpr>(outer)) {
                const CXXMethodDecl *method = member_call->getMethodDecl();
                static const std::set<std::string> adders = {"push_back", "emplace_back", "push_front", "emplace_front",
                                                             "insert", "emplace", "push"};
                escapes = method != nullptr && method->getIdentifier() != nullptr && adders.count(method->getName().str()) > 0 &&
                          stored_far(member_call->getImplicitObjectArgument());
                break;
            }
            if (const auto *call = dyn_cast_or_null<CallExpr>(outer)) {
                const FunctionDecl *callee = call->getDirectCallee();
                escapes = callee != nullptr && callee->getIdentifier() != nullptr && callee->getName() == "async" && callee->isInStdNamespace();
                break;
            }
            break;
        }
        if (!escapes) return;
        add_shape(rec, "escaping_default");
        for (const LambdaCapture &capture : lambda->captures()) {
            if (capture.capturesThis() && capture.isImplicit()) add_shape(rec, "escaping_this");
        }
    }

    // A member (of this or another object) or a variable with static storage.
    static bool stored_far(const Expr *target) {
        if (target == nullptr) return false;
        target = target->IgnoreParenImpCasts();
        if (isa<MemberExpr>(target)) return true;
        if (const auto *ref = dyn_cast<DeclRefExpr>(target)) {
            const auto *var = dyn_cast<VarDecl>(ref->getDecl());
            return var != nullptr && var->hasGlobalStorage();
        }
        return false;
    }

    static bool sizeof_operand(const Expr *expr) {
        const auto *size = dyn_cast<UnaryExprOrTypeTraitExpr>(expr->IgnoreParenImpCasts());
        return size != nullptr && size->getKind() == UETT_SizeOf;
    }

    // Pointer + or - (also += and -=) with an offset `n * sizeof ...` while the
    // pointee is larger than one byte (shape scaled_offset on the product).
    void note_scaled_offset(const BinaryOperator *binary) {
        BinaryOperatorKind kind = binary->getOpcode();
        if (kind != BO_Add && kind != BO_Sub && kind != BO_AddAssign && kind != BO_SubAssign) return;
        if (binary->isTypeDependent() || binary->isValueDependent()) return;
        const Expr *pointer = binary->getLHS(), *offset = binary->getRHS();
        if (!pointer->getType()->isPointerType()) std::swap(pointer, offset);
        if (!pointer->getType()->isPointerType() || !offset->getType()->isIntegerType()) return;
        QualType pointee = pointer->getType()->getPointeeType();
        if (pointee.isNull() || pointee->isVoidType() || pointee->isIncompleteType() || pointee->isFunctionType() ||
            pointee->isDependentType() || context_.getTypeSizeInChars(pointee).getQuantity() <= 1) return;
        const auto *product = dyn_cast<BinaryOperator>(offset->IgnoreParenImpCasts());
        if (product == nullptr || product->getOpcode() != BO_Mul) return;
        if (!sizeof_operand(product->getLHS()) && !sizeof_operand(product->getRHS())) return;
        add_pending(product, "scaled_offset");
    }

    // The alignment known for what a pointer expression points to: the declared
    // alignment of a variable or field it names (array decay or &), else the
    // alignment of the pointee type.
    CharUnits known_alignment(const Expr *source) const {
        const Expr *bare = source->IgnoreParenImpCasts();
        if (const auto *address = dyn_cast<UnaryOperator>(bare)) {
            if (address->getOpcode() == UO_AddrOf) bare = address->getSubExpr()->IgnoreParens();
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(bare)) {
            if (isa<VarDecl>(ref->getDecl())) return var_alignment(cast<VarDecl>(ref->getDecl()));
        }
        if (const auto *member = dyn_cast<MemberExpr>(bare)) {
            if (isa<FieldDecl>(member->getMemberDecl())) return member_alignment(member);
        }
        return type_alignment(source->getType()->getPointeeType());
    }

    // Layout queries (getTypeAlign, getDeclAlign, getFieldOffset) need a type
    // with a layout. In the pattern of a class template a member of the record
    // has a type that is not dependent itself (`AlignedCharArrayUnion<int> Storage`
    // in `template <class T> class ErrorOr`), but the record is: getDeclAlign of
    // such a field builds the layout of the dependent record, and that recurses
    // until the stack overflows (Clang 20 and 22). An unknown alignment is 0,
    // and alignment_increase reports nothing then.
    static bool layout_known(QualType type) {
        if (type.isNull() || type->isDependentType() || type->isIncompleteType() || type->isFunctionType() ||
            type->isSizelessType()) return false;
        if (const RecordDecl *record = type->getAsRecordDecl()) {
            const RecordDecl *definition = record->getDefinition();
            if (definition == nullptr || definition->isInvalidDecl() || definition->isDependentType()) return false;
        }
        return true;
    }

    static bool layout_known(const RecordDecl *record) {
        if (record == nullptr) return false;
        const RecordDecl *definition = record->getDefinition();
        return definition != nullptr && !definition->isInvalidDecl() && !definition->isDependentType() &&
               !definition->getDeclContext()->isDependentContext();
    }

    CharUnits type_alignment(QualType type) const {
        return layout_known(type) ? context_.getTypeAlignInChars(type) : CharUnits::Zero();
    }

    // The alignment a declaration states without a layout: its type's and its
    // `alignas`; 0 when `alignas(T)` has no value yet (in a template).
    CharUnits declared_alignment(const ValueDecl *decl) const {
        CharUnits best = type_alignment(decl->getType());
        if (best.isZero()) return best;
        for (const AlignedAttr *aligned : decl->specific_attrs<AlignedAttr>()) {
            if (aligned->isAlignmentDependent()) return CharUnits::Zero();
            best = std::max(best, context_.toCharUnitsFromBits(aligned->getAlignment(context_)));
        }
        return best;
    }

    CharUnits var_alignment(const VarDecl *var) const {
        if (!layout_known(var->getType())) return CharUnits::Zero();
        for (const AlignedAttr *aligned : var->specific_attrs<AlignedAttr>()) {
            if (aligned->isAlignmentDependent()) return CharUnits::Zero();
        }
        return context_.getDeclAlign(var);
    }

    // The alignment of a member object: what its offset in an aligned enclosing
    // object guarantees, at least the field's own alignment.
    CharUnits member_alignment(const MemberExpr *member) const {
        const auto *field = cast<FieldDecl>(member->getMemberDecl());
        const RecordDecl *record = field->getParent();
        // checked before getDeclAlign(field), which needs the layout of the record
        if (!layout_known(record) || !layout_known(field->getType())) return declared_alignment(field);
        CharUnits own = context_.getDeclAlign(field);
        const Expr *base = member->getBase()->IgnoreParenImpCasts();
        CharUnits outer;
        if (member->isArrow()) {
            outer = type_alignment(base->getType()->getPointeeType());
        } else if (const auto *inner = dyn_cast<MemberExpr>(base)) {
            outer = isa<FieldDecl>(inner->getMemberDecl()) ? member_alignment(inner) : type_alignment(base->getType());
        } else if (const auto *ref = dyn_cast<DeclRefExpr>(base)) {
            outer = std::max(type_alignment(base->getType()),
                             isa<VarDecl>(ref->getDecl()) && !ref->getDecl()->getType()->isReferenceType() ? var_alignment(cast<VarDecl>(ref->getDecl())) : CharUnits::One());
        } else {
            outer = type_alignment(base->getType());
        }
        uint64_t offset = context_.toCharUnitsFromBits(context_.getFieldOffset(field)).getQuantity();
        uint64_t guaranteed = static_cast<uint64_t>(outer.getQuantity());
        while (guaranteed > 1 && offset % guaranteed != 0) guaranteed /= 2;
        return std::max(own, CharUnits::fromQuantity(static_cast<int64_t>(guaranteed)));
    }

    // container_of: `(type *)((char *)ptr - offsetof(type, field))`.
    static bool container_of(const Expr *source) {
        const auto *minus = dyn_cast<BinaryOperator>(source->IgnoreParenImpCasts());
        if (minus == nullptr || minus->getOpcode() != BO_Sub) return false;
        const Expr *offset = minus->getRHS()->IgnoreParenImpCasts();
        return isa<OffsetOfExpr>(offset);
    }

    // An explicit cast between object pointers that raises the alignment the
    // pointee needs (not from void pointers, not of allocation results).
    bool alignment_increase(const ExplicitCastExpr *cast) const {
        if (isa<CXXStaticCastExpr>(cast) || isa<CXXConstCastExpr>(cast) || isa<CXXDynamicCastExpr>(cast)) return false;
        QualType target = cast->getType();
        const Expr *source = cast->getSubExpr()->IgnoreParenImpCasts();
        QualType held = source->getType();
        if (target.isNull() || held.isNull() || !target->isPointerType() || !held->isPointerType()) return false;
        QualType to = target->getPointeeType(), from = held->getPointeeType();
        for (QualType one : {to, from}) {
            if (one->isVoidType() || one->isIncompleteType() || one->isFunctionType() || one->isDependentType() ||
                one->isSizelessType()) return false;
        }
        if (allocation(source) || container_of(source)) return false;
        CharUnits known = known_alignment(source);
        return !known.isZero() && type_alignment(to) > known;
    }

    // A non-placement new whose result is not handed at once to a smart pointer
    // (constructor or reset).
    bool unmanaged_new(const CXXNewExpr *fresh) const {
        if (fresh->getNumPlacementArgs() > 0 || fresh->isTypeDependent()) return false;
        if (fresh->getOperatorNew() != nullptr && fresh->getOperatorNew()->getNumParams() > 1 && !fresh->passAlignment()) {
            // a user operator new with extra parameters (an arena) is a placement form
            return false;
        }
        DynTypedNode node = DynTypedNode::create(*static_cast<const Expr *>(fresh));
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.size() != 1) return true;
            node = parents[0];
            const Expr *outer = node.get<Expr>();
            if (outer != nullptr && (isa<ImplicitCastExpr>(outer) || isa<ParenExpr>(outer) || isa<ExprWithCleanups>(outer))) continue;
            if (const auto *make = dyn_cast_or_null<CXXConstructExpr>(outer)) {
                if (std_class(make->getType(), "unique_ptr") || std_class(make->getType(), "shared_ptr")) return false;
                // std::locale(loc, new facet) and other owners: a class with a
                // destructor of its own whose constructor takes the pointer
                const CXXRecordDecl *owner = make->getType()->getAsCXXRecordDecl();
                return !(owner != nullptr && owner->hasDefinition() && owner->getDestructor() != nullptr &&
                         !owner->getDestructor()->isTrivial() && make->getNumArgs() >= 1);
            }
            if (const auto *member_call = dyn_cast_or_null<CXXMemberCallExpr>(outer)) {
                const CXXMethodDecl *method = member_call->getMethodDecl();
                QualType object = member_call->getImplicitObjectArgument() == nullptr ? QualType() : member_call->getImplicitObjectArgument()->getType();
                bool smart = std_class(object, "unique_ptr") || std_class(object, "shared_ptr");
                return !(smart && method != nullptr && method->getIdentifier() != nullptr && method->getName() == "reset");
            }
            return true;
        }
    }

    // C: a prvalue structure (the result of a call) whose member array is
    // reached through `.` chains.
    static const Expr *without_temporaries(const Expr *expr) {
        while (true) {
            expr = expr->IgnoreParenImpCasts();
            if (const auto *held = dyn_cast<MaterializeTemporaryExpr>(expr)) { expr = held->getSubExpr(); continue; }
            return expr;
        }
    }

    static bool temporary_base(const Expr *expr) {
        expr = without_temporaries(expr);
        while (const auto *member = dyn_cast<MemberExpr>(expr)) {
            if (member->isArrow()) return false;
            expr = without_temporaries(member->getBase());
        }
        const auto *call = dyn_cast<CallExpr>(expr);
        return call != nullptr && call->getType()->isRecordType() && !call->isLValue();
    }

    // C: an array member of a temporary that decays (shape temporary_decay on the
    // member) and a write to such an array's element or to a temporary's member
    // (shape temporary_write on the assignment or ++/--).
    void note_temporary_use(const Expr *expr, NodeRec &rec) {
        if (context_.getLangOpts().CPlusPlus) return;
        const Expr *target = nullptr;
        if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
            if (binary->isAssignmentOp()) target = binary->getLHS();
        } else if (const auto *unary = dyn_cast<UnaryOperator>(expr)) {
            if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
        }
        if (target == nullptr) return;
        target = without_temporaries(target);
        if (const auto *element = dyn_cast<ArraySubscriptExpr>(target)) {
            const Expr *base = without_temporaries(element->getBase());
            if (isa<MemberExpr>(base) && temporary_base(base)) add_shape(rec, "temporary_write");
        } else if (isa<MemberExpr>(target) && temporary_base(target)) {
            add_shape(rec, "temporary_write");
        }
    }

    // C++: a non-static member or member function of the object, used through
    // this inside a handler of a constructor's or destructor's function-try-block.
    bool member_in_ctor_handler(const MemberExpr *member) const {
        const ValueDecl *used = member->getMemberDecl();
        bool instance = isa<FieldDecl>(used) || isa<IndirectFieldDecl>(used);
        if (const auto *method = dyn_cast<CXXMethodDecl>(used)) instance = !method->isStatic();
        if (!instance || !isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts())) return false;
        DynTypedNode node = DynTypedNode::create(*static_cast<const Expr *>(member));
        bool in_handler = false;
        while (true) {
            auto parents = context_.getParents(node);
            if (parents.empty()) return false;
            node = parents[0];
            if (node.get<CXXCatchStmt>() != nullptr) in_handler = true;
            if (node.get<LambdaExpr>() != nullptr) return false;
            if (const auto *attempt = node.get<CXXTryStmt>()) {
                if (!in_handler) return false;
                auto up = context_.getParents(*attempt);
                if (up.size() != 1) return false;
                const auto *fn = up[0].get<FunctionDecl>();
                return fn != nullptr && (isa<CXXConstructorDecl>(fn) || isa<CXXDestructorDecl>(fn)) && fn->getBody() == attempt;
            }
            if (node.get<FunctionDecl>() != nullptr) return false;
        }
    }

    static bool user_location(const SourceManager &sm, SourceLocation loc) {
        SourceLocation spelled = sm.getSpellingLoc(loc);
        return spelled.isValid() && !sm.isInSystemHeader(spelled);
    }

    // Variables declared directly in `stmt` (a DeclStmt) with this name.
    static const VarDecl *declares(const Stmt *stmt, const IdentifierInfo *name) {
        const auto *group = dyn_cast_or_null<DeclStmt>(stmt);
        if (group == nullptr) return nullptr;
        for (const Decl *one : group->decls()) {
            const auto *var = dyn_cast<VarDecl>(one);
            if (var != nullptr && var->getIdentifier() == name) return var;
        }
        return nullptr;
    }

    // A local or parameter of a function definition that hides a local of an
    // enclosing block, a parameter, or a variable at file or namespace scope of
    // the user's (not in macro expansions, not across lambdas).
    bool shadows_outer(const Decl *decl) const {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || var->getIdentifier() == nullptr || var->isImplicit() || var->hasExternalStorage()) return false;
        if (var->getLocation().isMacroID() || !user_location(sm_, var->getLocation())) return false;
        const IdentifierInfo *name = var->getIdentifier();
        const auto *fn = dyn_cast<FunctionDecl>(var->getDeclContext());
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody()) return false;
        if (!isa<ParmVarDecl>(var)) {
            if (!var->isLocalVarDecl() && !var->isExceptionVariable()) return false;
            DynTypedNode node = DynTypedNode::create(*static_cast<const Decl *>(var));
            const Stmt *came = nullptr;
            while (true) {
                auto parents = context_.getParents(node);
                if (parents.size() != 1) return false;
                node = parents[0];
                if (node.get<FunctionDecl>() != nullptr) break;
                if (node.get<LambdaExpr>() != nullptr || node.get<BlockDecl>() != nullptr || node.get<CXXRecordDecl>() != nullptr) return false;
                const Stmt *here = node.get<Stmt>();
                if (here == nullptr) continue;
                if (const auto *block = dyn_cast<CompoundStmt>(here)) {
                    for (const Stmt *item : block->body()) {
                        if (item == came) break;
                        if (declares(item, name) != nullptr) return true;
                    }
                } else if (const auto *loop = dyn_cast<ForStmt>(here)) {
                    if (came != loop->getInit() && declares(loop->getInit(), name) != nullptr) return true;
                    if (loop->getConditionVariable() != nullptr && loop->getConditionVariable()->getIdentifier() == name && came != loop->getConditionVariableDeclStmt()) return true;
                } else if (const auto *branch = dyn_cast<IfStmt>(here)) {
                    if (came != branch->getInit() && declares(branch->getInit(), name) != nullptr) return true;
                    const VarDecl *cond = branch->getConditionVariable();
                    if (cond != nullptr && cond != var && cond->getIdentifier() == name && came != branch->getConditionVariableDeclStmt()) return true;
                } else if (const auto *again = dyn_cast<WhileStmt>(here)) {
                    const VarDecl *cond = again->getConditionVariable();
                    if (cond != nullptr && cond != var && cond->getIdentifier() == name && came != again->getConditionVariableDeclStmt()) return true;
                } else if (const auto *choice = dyn_cast<SwitchStmt>(here)) {
                    if (came != choice->getInit() && declares(choice->getInit(), name) != nullptr) return true;
                    const VarDecl *cond = choice->getConditionVariable();
                    if (cond != nullptr && cond != var && cond->getIdentifier() == name && came != choice->getConditionVariableDeclStmt()) return true;
                } else if (const auto *range = dyn_cast<CXXForRangeStmt>(here)) {
                    const VarDecl *item = range->getLoopVariable();
                    if (item != nullptr && item != var && item->getIdentifier() == name && came == range->getBody()) return true;
                    if (came != range->getInit() && declares(range->getInit(), name) != nullptr) return true;
                } else if (const auto *handler = dyn_cast<CXXCatchStmt>(here)) {
                    const VarDecl *caught = handler->getExceptionDecl();
                    if (caught != nullptr && caught != var && caught->getIdentifier() == name) return true;
                }
                came = here;
            }
            for (const ParmVarDecl *param : fn->parameters()) {
                if (param->getIdentifier() == name) return true;
            }
        }
        // a variable at file or namespace scope (the enclosing namespaces)
        const DeclContext *scope = fn->getDeclContext();
        while (scope != nullptr) {
            if (scope->isFileContext()) {
                for (const NamedDecl *found : scope->lookup(DeclarationName(name))) {
                    const auto *global = dyn_cast<VarDecl>(found);
                    if (global != nullptr && global != var && user_location(sm_, global->getLocation()) &&
                        sm_.isBeforeInTranslationUnit(global->getLocation(), var->getLocation())) return true;
                }
            }
            if (scope->isRecord()) return false;
            scope = scope->getParent();
        }
        return false;
    }

    // Two identifiers of one scope and name space that agree in the first 63
    // characters (the later one is marked).  Scopes: a file, namespace or
    // record; for locals, the statement that holds their declaration.
    bool long_name_clash(const Decl *decl) {
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || named->getIdentifier() == nullptr || named->isImplicit()) return false;
        llvm::StringRef name = named->getName();
        if (name.size() <= 63 || !user_location(sm_, named->getLocation())) return false;
        if (isa<TemplateDecl>(named) || named->isTemplated()) return false;
        const void *scope = named->getDeclContext();
        if (const auto *var = dyn_cast<VarDecl>(named)) {
            if (var->isLocalVarDecl()) {
                auto parents = context_.getParents(*var);
                if (parents.size() != 1) return false;
                auto above = context_.getParents(parents[0]);
                if (above.size() != 1 || above[0].get<Stmt>() == nullptr) return false;
                scope = above[0].get<Stmt>();
            }
        }
        if (isa<FunctionDecl>(named) && named->getDeclContext()->isFunctionOrMethod()) return false;
        std::string space = isa<TagDecl>(named) ? "tag:" : isa<LabelDecl>(named) ? "label:" : "name:";
        std::string key = space + name.substr(0, 63).str();
        // redeclarations of one entity are no clash
        const Decl *first = named->getCanonicalDecl();
        if (first != decl) return false;
        if (long_names_.count({scope, key}) > 0) {
            return !long_names_.count({scope, "full:" + name.str()});
        }
        long_names_.insert({scope, key});
        long_names_.insert({scope, "full:" + name.str()});
        return false;
    }

    // C++: a function, variable or enumerator named like a class or enum of the
    // same scope (both the user's).
    bool type_name_clash(const Decl *decl) const {
        if (!context_.getLangOpts().CPlusPlus) return false;
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || named->getIdentifier() == nullptr || named->isImplicit()) return false;
        if (!(isa<FunctionDecl>(named) || isa<VarDecl>(named) || isa<EnumConstantDecl>(named)) || isa<CXXMethodDecl>(named)) return false;
        if (isa<ParmVarDecl>(named) || named->getDeclContext()->isFunctionOrMethod()) return false;
        if (!user_location(sm_, named->getLocation()) || named->getCanonicalDecl() != decl) return false;
        const DeclContext *scope = named->getDeclContext();
        if (isa<EnumDecl>(scope)) scope = scope->getParent();
        for (const NamedDecl *found : scope->lookup(named->getDeclName())) {
            const auto *tag = dyn_cast<TagDecl>(found);
            if (tag != nullptr && !tag->isImplicit() && user_location(sm_, tag->getLocation())) return true;
        }
        return false;
    }

    static bool same_signature(const CXXMethodDecl *one, const CXXMethodDecl *other) {
        if (one->getNumParams() != other->getNumParams()) return false;
        if (one->getMethodQualifiers() != other->getMethodQualifiers() || one->getRefQualifier() != other->getRefQualifier()) return false;
        for (unsigned at = 0; at < one->getNumParams(); ++at) {
            QualType left = one->getParamDecl(at)->getType().getCanonicalType().getUnqualifiedType();
            QualType right = other->getParamDecl(at)->getType().getCanonicalType().getUnqualifiedType();
            if (left != right) return false;
        }
        return true;
    }

    // Is there an accessible function `name` with another signature in a base
    // reached through public or protected inheritance?
    static bool base_overload(const CXXRecordDecl *record, const CXXMethodDecl *method, int depth) {
        if (depth > 16) return false;
        for (const CXXBaseSpecifier &base : record->bases()) {
            if (base.getAccessSpecifier() == AS_private) continue;
            const CXXRecordDecl *parent = base.getType()->getAsCXXRecordDecl();
            if (parent == nullptr || !parent->hasDefinition()) return false;
            parent = parent->getDefinition();
            bool found = false;
            for (const CXXMethodDecl *other : parent->methods()) {
                if (other->getDeclName() != method->getDeclName() || other->isImplicit() || other->getAccess() == AS_private) continue;
                found = true;
                if (!same_signature(other, method)) return true;
            }
            for (const Decl *inner : parent->decls()) {
                if (const auto *shared = dyn_cast<FunctionTemplateDecl>(inner)) {
                    if (shared->getDeclName() == method->getDeclName() && shared->getAccess() != AS_private) return true;
                }
            }
            if (!found && base_overload(parent, method, depth + 1)) return true;
        }
        return false;
    }

    // C++: a member function that overrides nothing and hides a base function of
    // the same name with another signature (no using-declaration for the name).
    bool hides_base_function(const Decl *decl) const {
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr || method->isImplicit() || method->getIdentifier() == nullptr || isa<CXXConstructorDecl>(method) ||
            isa<CXXDestructorDecl>(method) || isa<CXXConversionDecl>(method) || method->size_overridden_methods() > 0) return false;
        if (method->getCanonicalDecl() != method || method->isDependentContext()) return false;
        const CXXRecordDecl *record = method->getParent();
        if (record == nullptr || !record->hasDefinition() || record->isLambda()) return false;
        if (!user_location(sm_, method->getLocation())) return false;
        for (const CXXBaseSpecifier &base : record->bases()) {
            if (base.getType()->isDependentType()) return false;
        }
        for (const Decl *inner : record->decls()) {
            if (const auto *brought = dyn_cast<UsingDecl>(inner)) {
                if (brought->getDeclName() == method->getDeclName()) return false;
            }
        }
        return base_overload(record, method, 0);
    }

    // C++: a user-provided copy constructor not taking const T&, a copy
    // assignment (not by value) not taking const T& or not returning T&, a move
    // constructor or assignment that is not noexcept or takes const T&&, a move
    // assignment not returning T&.  Defaulted and deleted ones are left out.
    bool odd_special_signature(const Decl *decl) const {
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr || method->isImplicit() || method->isDeleted() || method->isDefaulted() ||
            method->isDependentContext() || method->getCanonicalDecl() != method) return false;
        if (method->getNumParams() < 1 || !user_location(sm_, method->getLocation())) return false;
        // the pre-C++11 idiom of a private member declared and never defined
        if (method->getAccess() == AS_private && !method->isDefined()) return false;
        const CXXRecordDecl *record = method->getParent();
        QualType param = method->getParamDecl(0)->getType();
        auto nothrow = [&]() {
            const auto *proto = method->getType()->getAs<FunctionProtoType>();
            return proto != nullptr && !isUnresolvedExceptionSpec(proto->getExceptionSpecType()) && proto->isNothrow();
        };
        auto returns_self = [&]() {
            QualType result = method->getReturnType();
            const CXXRecordDecl *target = result->isLValueReferenceType() ? result->getPointeeType()->getAsCXXRecordDecl() : nullptr;
            return target != nullptr && target->getCanonicalDecl() == record->getCanonicalDecl() &&
                   !result->getPointeeType().isConstQualified();
        };
        if (const auto *ctor = dyn_cast<CXXConstructorDecl>(method)) {
            if (ctor->isCopyConstructor()) return !(param->isLValueReferenceType() && param->getPointeeType().isConstQualified());
            if (ctor->isMoveConstructor()) return !nothrow() || param->getPointeeType().isConstQualified();
            return false;
        }
        if (method->isCopyAssignmentOperator()) {
            if (!param->isReferenceType()) return false;   // copy-and-swap
            return !param->getPointeeType().isConstQualified() || !returns_self();
        }
        if (method->isMoveAssignmentOperator()) {
            return !nothrow() || param->getPointeeType().isConstQualified() || !returns_self();
        }
        return false;
    }

    // A modifiable variable with static storage at file or namespace scope (not
    // const, not volatile, not an extern declaration).
    bool global_variable(const Decl *decl) const {
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || var->isImplicit() || !var->getDeclContext()->getRedeclContext()->isFileContext()) return false;
        if (isa<ParmVarDecl>(var) || var->isConstexpr() || var->isThisDeclarationADefinition() == VarDecl::DeclarationOnly) return false;
        if (var->isTemplated() || var->getType()->isDependentType() || isa<VarTemplateSpecializationDecl>(var)) return false;
        QualType held = context_.getBaseElementType(var->getType());
        if (held.isConstQualified() || held.isVolatileQualified() || var->getType()->isReferenceType()) return false;
        return user_location(sm_, var->getLocation());
    }

    // C++: a class that declares some, not all, of copy constructor, copy
    // assignment, move constructor, move assignment and destructor.
    bool partial_special_members(const Decl *decl) const {
        const auto *record = dyn_cast<CXXRecordDecl>(decl);
        if (record == nullptr || !record->isThisDeclarationADefinition() || record->isLambda() || record->isUnion() ||
            record->isImplicit() || isa<ClassTemplateSpecializationDecl>(record) || !user_location(sm_, record->getLocation())) return false;
        bool copy_ctor = false, move_ctor = false, copy_assign = false, move_assign = false;
        for (const CXXConstructorDecl *ctor : record->ctors()) {
            if (ctor->isImplicit()) continue;
            copy_ctor = copy_ctor || ctor->isCopyConstructor();
            move_ctor = move_ctor || ctor->isMoveConstructor();
        }
        for (const CXXMethodDecl *method : record->methods()) {
            if (method->isImplicit()) continue;
            copy_assign = copy_assign || method->isCopyAssignmentOperator();
            move_assign = move_assign || method->isMoveAssignmentOperator();
        }
        const CXXDestructorDecl *dtor = record->getDestructor();
        bool destructor = dtor != nullptr && !dtor->isImplicit();
        int count = copy_ctor + move_ctor + copy_assign + move_assign + destructor;
        return count > 0 && count < 5;
    }

    // C++: a member function (not operator[], *, -> or an assignment) that
    // returns a non-const pointer or reference to a data member of its object
    // (shape member_handle on the returned expression).
    void note_member_handle(const ReturnStmt *back) {
        if (!context_.getLangOpts().CPlusPlus || back->getRetValue() == nullptr) return;
        auto parents = context_.getParents(*back);
        DynTypedNode node = parents.empty() ? DynTypedNode() : parents[0];
        const CXXMethodDecl *method = nullptr;
        while (!parents.empty()) {
            if (node.get<LambdaExpr>() != nullptr) return;
            if (const auto *fn = node.get<FunctionDecl>()) { method = dyn_cast<CXXMethodDecl>(fn); break; }
            parents = context_.getParents(node);
            if (parents.empty()) return;
            node = parents[0];
        }
        if (method == nullptr || method->isStatic() || method->isDependentContext()) return;
        OverloadedOperatorKind op = method->getOverloadedOperator();
        if (op == OO_Subscript || op == OO_Star || op == OO_Arrow || op == OO_Equal || method->isCopyAssignmentOperator() ||
            method->isMoveAssignmentOperator()) return;
        QualType result = method->getReturnType();
        bool reference = result->isReferenceType(), pointer = result->isPointerType();
        if (!reference && !pointer) return;
        if (result->getPointeeType().isConstQualified() || result->getPointeeType()->isFunctionType()) return;
        const Expr *value = back->getRetValue()->IgnoreParenImpCasts();
        if (pointer) {
            const auto *address = dyn_cast<UnaryOperator>(value);
            if (address != nullptr && address->getOpcode() == UO_AddrOf) {
                value = address->getSubExpr()->IgnoreParens();
            } else if (!(value->getType()->isArrayType() || isa<MemberExpr>(value))) {
                return;
            } else if (isa<MemberExpr>(value) && !cast<MemberExpr>(value)->getType()->isArrayType()) {
                return;   // a pointer member's value is not the member itself
            }
        }
        const auto *member = dyn_cast<MemberExpr>(value);
        if (member == nullptr || !isa<FieldDecl>(member->getMemberDecl())) return;
        if (!isa<CXXThisExpr>(member->getBase()->IgnoreParenImpCasts())) return;
        if (cast<FieldDecl>(member->getMemberDecl())->getParent() != method->getParent()) return;
        add_pending(back->getRetValue()->IgnoreParenImpCasts(), "member_handle");
    }

    // Bases reached through accessible paths: virtual, non-virtual or both.
    static void collect_bases(const CXXRecordDecl *record, std::map<const CXXRecordDecl *, int> &seen, int depth) {
        if (depth > 32) return;
        for (const CXXBaseSpecifier &base : record->bases()) {
            if (base.getAccessSpecifier() == AS_private) continue;
            const CXXRecordDecl *parent = base.getType()->getAsCXXRecordDecl();
            if (parent == nullptr || !parent->hasDefinition()) continue;
            parent = parent->getDefinition()->getCanonicalDecl();
            seen[parent] |= base.isVirtual() ? 1 : 2;
            collect_bases(parent->getDefinition(), seen, depth + 1);
        }
    }

    static bool has_mixed_base(const CXXRecordDecl *record) {
        std::map<const CXXRecordDecl *, int> seen;
        collect_bases(record, seen, 0);
        for (const auto &entry : seen) {
            if (entry.second == 3) return true;
        }
        return false;
    }

    // C++: a class whose hierarchy has an accessible base both as virtual and
    // as non-virtual base (where it first comes together: no base has it).
    bool mixed_virtual_base(const Decl *decl) const {
        const auto *record = dyn_cast<CXXRecordDecl>(decl);
        if (record == nullptr || !record->isThisDeclarationADefinition() || record->isDependentType() ||
            !user_location(sm_, record->getLocation())) return false;
        if (!has_mixed_base(record)) return false;
        for (const CXXBaseSpecifier &base : record->bases()) {
            const CXXRecordDecl *parent = base.getType()->getAsCXXRecordDecl();
            if (parent != nullptr && parent->hasDefinition() && has_mixed_base(parent->getDefinition())) return false;
        }
        return true;
    }

    // C++: a virtual function defined the second time (or later) on one path
    // below its first declaration (destructors left out).
    bool repeated_overrider(const Decl *decl) const {
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr || isa<CXXDestructorDecl>(method) || method->isPureVirtual() || method->isImplicit() ||
            method->size_overridden_methods() == 0 || method->getCanonicalDecl() != method || method->isDependentContext()) return false;
        if (!user_location(sm_, method->getLocation())) return false;
        int defined = 1;
        const CXXMethodDecl *walk = *method->begin_overridden_methods();
        while (walk != nullptr && walk->size_overridden_methods() > 0) {
            if (!walk->isPureVirtual()) ++defined;
            walk = *walk->begin_overridden_methods();
        }
        return defined >= 2;
    }

    // C++: a non-member function template of a named namespace (not detail,
    // internal or impl) that declares a class or enum, whose parameters are all
    // bare template type parameters (T, T&, const T&, T&&, packs of them), with
    // no constraint.
    bool open_function_template(const Decl *decl) const {
        const auto *shared = dyn_cast<FunctionTemplateDecl>(decl);
        if (shared == nullptr || !shared->isThisDeclarationADefinition() || !user_location(sm_, shared->getLocation())) return false;
        const FunctionDecl *fn = shared->getTemplatedDecl();
        if (fn == nullptr || isa<CXXMethodDecl>(fn) || fn->getFriendObjectKind() != Decl::FOK_None) return false;
        const auto *space = dyn_cast<NamespaceDecl>(fn->getDeclContext());
        if (space == nullptr || space->isAnonymousNamespace()) return false;
        for (const DeclContext *up = space; up != nullptr; up = up->getParent()) {
            if (const auto *named = dyn_cast<NamespaceDecl>(up)) {
                llvm::StringRef word = named->getName();
                if (word == "detail" || word == "details" || word == "internal" || word == "impl") return false;
            }
        }
        bool types = false;
        for (const Decl *inner : space->decls()) {
            if (const auto *tag = dyn_cast<TagDecl>(inner)) types = types || (!tag->isImplicit() && user_location(sm_, tag->getLocation()));
            if (isa<ClassTemplateDecl>(inner)) types = true;
        }
        if (!types) return false;
        if (fn->getTrailingRequiresClause() || shared->getTemplateParameters()->getRequiresClause() != nullptr) return false;
        for (const NamedDecl *param : *shared->getTemplateParameters()) {
            if (const auto *kind = dyn_cast<TemplateTypeParmDecl>(param)) {
                if (kind->hasTypeConstraint()) return false;
            } else if (const auto *value = dyn_cast<NonTypeTemplateParmDecl>(param)) {
                std::string spelled = value->getType().getAsString();
                if (spelled.find("enable_if") != std::string::npos) return false;
            }
        }
        std::string result = fn->getReturnType().getAsString();
        if (result.find("enable_if") != std::string::npos || result.find("decltype") != std::string::npos) return false;
        bool open = false;
        for (const ParmVarDecl *param : fn->parameters()) {
            std::string spelled = param->getType().getAsString();
            if (spelled.find("enable_if") != std::string::npos) return false;
            QualType bare = param->getType().getNonReferenceType().getUnqualifiedType();
            if (const auto *expansion = bare->getAs<PackExpansionType>()) bare = expansion->getPattern().getNonReferenceType().getUnqualifiedType();
            const auto *type_param = bare->getAs<TemplateTypeParmType>();
            if (type_param == nullptr || type_param->getDepth() != shared->getTemplateParameters()->getDepth()) return false;
            open = true;
        }
        return open;
    }

    // C++: volatile on a parameter or a return type (marked on the function), or
    // on a non-static local whose address is never taken.
    bool pointless_volatile(const Decl *decl) const {
        if (!context_.getLangOpts().CPlusPlus || !user_location(sm_, decl->getLocation())) return false;
        if (const auto *fn = dyn_cast<FunctionDecl>(decl)) {
            if (fn->getCanonicalDecl() != fn || fn->isImplicit()) return false;
            if (fn->getReturnType().isVolatileQualified()) return true;
            for (const ParmVarDecl *param : fn->parameters()) {
                if (param->getType().isVolatileQualified()) return true;
            }
            return false;
        }
        const auto *var = dyn_cast<VarDecl>(decl);
        if (var == nullptr || isa<ParmVarDecl>(var) || !var->isLocalVarDecl() || var->isStaticLocal() ||
            !var->getType().isVolatileQualified()) return false;
        const auto *owner = dyn_cast<FunctionDecl>(var->getDeclContext());
        if (owner == nullptr || owner->getBody() == nullptr) return false;
        return !address_taken(owner->getBody(), var);
    }

    static bool address_taken(const Stmt *stmt, const VarDecl *var) {
        if (stmt == nullptr) return false;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_AddrOf) {
                const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParens());
                if (ref != nullptr && ref->getDecl() == var) return true;
            }
        }
        if (const auto *lambda = dyn_cast<LambdaExpr>(stmt)) {
            for (const LambdaCapture &capture : lambda->captures()) {
                if (capture.capturesVariable() && capture.getCapturedVar() == var && capture.getCaptureKind() == LCK_ByRef) return true;
            }
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            // bound to a reference or passed to a reference parameter
            (void)ref;
        }
        for (const Stmt *child : stmt->children()) {
            if (address_taken(child, var)) return true;
        }
        return false;
    }

    // The start of qualifier keywords written right before `loc` (`const int`:
    // the const), at the spelling.
    SourceLocation leading_qualifiers(SourceLocation loc) const {
        SourceLocation at = sm_.getSpellingLoc(loc);
        if (at.isInvalid()) return loc;
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(at);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(place.first, &invalid);
        if (invalid) return loc;
        unsigned start = place.second;
        while (true) {
            unsigned back = start;
            while (back > 0 && (buffer[back - 1] == ' ' || buffer[back - 1] == '\t')) --back;
            unsigned word_end = back;
            while (back > 0 && (isalnum(static_cast<unsigned char>(buffer[back - 1])) || buffer[back - 1] == '_')) --back;
            llvm::StringRef word = buffer.substr(back, word_end - back);
            if (word != "const" && word != "volatile" && word != "restrict" && word != "_Atomic") break;
            start = back;
        }
        return sm_.getComposedLoc(place.first, start);
    }

    // A mark at the spelling of `loc` (a macro body's own line), once.
    void add_spelled_mark(const char *code, SourceLocation loc) {
        SourceLocation at = sm_.getSpellingLoc(loc);
        if (at.isInvalid() || sm_.isInSystemHeader(at) || sm_.isWrittenInScratchSpace(at)) return;
        std::pair<FileID, unsigned> place = sm_.getDecomposedLoc(at);
        if (!ast_mark_seen_.insert({code, place.first, place.second}).second) return;
        add_mark(ast_marks_[place.first], code, place.first, place.second);
    }

    // _Generic: an association type that is qualified, an array, a function or
    // atomic (generic_type at the type), and a pointer controlling expression
    // that reaches `default` although an association takes it by implicit
    // conversion (generic_pointer at the _Generic).
    void note_generic_types(const GenericSelectionExpr *generic) {
        if (generic->isResultDependent() || context_.getLangOpts().CPlusPlus) return;
        bool default_picked = false;
        for (const auto association : generic->associations()) {
            const TypeSourceInfo *written = association.getTypeSourceInfo();
            if (written == nullptr) {
                default_picked = association.isSelected();
                continue;
            }
            QualType type = written->getType();
            if (type.isNull() || type->isDependentType()) continue;
            if (type.hasQualifiers() || type->isArrayType() || type->isFunctionType() || type->isAtomicType()) {
                add_spelled_mark("generic_type", leading_qualifiers(written->getTypeLoc().getBeginLoc()));
            }
        }
        if (!default_picked || !generic->isExprPredicate() || generic->getControllingExpr() == nullptr) return;
        QualType held = generic->getControllingExpr()->getType();
        if (held.isNull() || !held->isPointerType()) return;
        QualType from = held->getPointeeType();
        unsigned have = from.getCVRQualifiers();
        for (const auto association : generic->associations()) {
            const TypeSourceInfo *written = association.getTypeSourceInfo();
            if (written == nullptr || !written->getType()->isPointerType()) continue;
            QualType to = written->getType()->getPointeeType();
            unsigned want = to.getCVRQualifiers();
            bool keeps = (want & have) == have;
            bool to_void = to->isVoidType() && !from->isVoidType() && keeps;
            bool more_qualified = context_.hasSameUnqualifiedType(to, from) && keeps && want != have;
            if (to_void || more_qualified) {
                add_ast_mark("generic_pointer", generic->getBeginLoc());
                return;
            }
        }
    }

    // sizeof(...) * CHAR_BIT (either order) of an integer type.
    bool width_from_size(const BinaryOperator *product) const {
        if (product->getOpcode() != BO_Mul) return false;
        for (int side = 0; side < 2; ++side) {
            const Expr *size = (side == 0 ? product->getLHS() : product->getRHS())->IgnoreParenImpCasts();
            const Expr *bits = (side == 0 ? product->getRHS() : product->getLHS())->IgnoreParenImpCasts();
            const auto *of = dyn_cast<UnaryExprOrTypeTraitExpr>(size);
            if (of == nullptr || of->getKind() != UETT_SizeOf) continue;
            QualType measured = of->getTypeOfArgument();
            if (measured.isNull() || !measured->isIntegerType()) continue;
            if (!bits->getBeginLoc().isMacroID()) continue;
            std::string spelled = expansion_text(bits);
            if (spelled == "CHAR_BIT" || spelled == "__CHAR_BIT__") return true;
        }
        return false;
    }

    // Member names a base brings, with the record that declares each (virtual
    // bases by their canonical record, so a shared one is one origin).
    static void inherited_names(const CXXRecordDecl *record, std::map<std::string, std::set<const void *>> &names,
                                std::set<const void *> &origin_of_path, int depth) {
        if (depth > 16 || record == nullptr || !record->hasDefinition()) return;
        record = record->getDefinition();
        for (const Decl *inner : record->decls()) {
            const auto *named = dyn_cast<NamedDecl>(inner);
            if (named == nullptr || named->isImplicit() || named->getIdentifier() == nullptr) continue;
            if (!(isa<FieldDecl>(named) || isa<CXXMethodDecl>(named) || isa<FunctionTemplateDecl>(named) || isa<VarDecl>(named))) continue;
            if (isa<CXXConstructorDecl>(named) || isa<CXXDestructorDecl>(named)) continue;
            if (named->getAccess() == AS_private) continue;
            for (const void *origin : origin_of_path) names[named->getName().str()].insert(origin);
        }
        for (const CXXBaseSpecifier &base : record->bases()) {
            const CXXRecordDecl *parent = base.getType()->getAsCXXRecordDecl();
            if (parent == nullptr || base.getAccessSpecifier() == AS_private) continue;
            std::set<const void *> path = origin_of_path;
            if (base.isVirtual()) path = {parent->getCanonicalDecl()};
            inherited_names(parent, names, path, depth + 1);
        }
    }

    // C++: a class that inherits one member name from two different bases (not
    // one shared virtual base) and does not declare or bring in the name.
    bool ambiguous_inherited(const Decl *decl) const {
        const auto *record = dyn_cast<CXXRecordDecl>(decl);
        if (record == nullptr || !record->isThisDeclarationADefinition() || record->isDependentType() || record->isLambda() ||
            record->getNumBases() < 2 || !user_location(sm_, record->getLocation())) return false;
        std::map<std::string, std::set<const void *>> names;
        for (const CXXBaseSpecifier &base : record->bases()) {
            const CXXRecordDecl *parent = base.getType()->getAsCXXRecordDecl();
            if (parent == nullptr) return false;
            if (base.getAccessSpecifier() == AS_private) continue;
            std::set<const void *> path = {base.isVirtual() ? static_cast<const void *>(parent->getCanonicalDecl()) : static_cast<const void *>(&base)};
            inherited_names(parent, names, path, 0);
        }
        for (const auto &entry : names) {
            if (entry.second.size() < 2) continue;
            bool own = false;
            for (const NamedDecl *found : record->lookup(DeclarationName(&context_.Idents.get(entry.first)))) {
                own = own || found->getDeclContext() == record;
            }
            for (const Decl *inner : record->decls()) {
                if (const auto *brought = dyn_cast<UsingDecl>(inner)) own = own || brought->getName() == entry.first;
            }
            if (!own) return true;
        }
        return false;
    }

    // Can a statement throw: a throw, or a call, construction or new of
    // something not noexcept.
    bool may_throw(const Stmt *stmt) const {
        if (stmt == nullptr) return false;
        if (isa<CXXThrowExpr>(stmt) || isa<CXXNewExpr>(stmt)) return true;
        if (isa<LambdaExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt) || isa<CXXNoexceptExpr>(stmt)) return false;
        auto nothrow = [](const FunctionDecl *fn) {
            if (fn == nullptr) return false;
            const auto *proto = fn->getType()->getAs<FunctionProtoType>();
            return proto != nullptr && !isUnresolvedExceptionSpec(proto->getExceptionSpecType()) && proto->isNothrow();
        };
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (call->getBuiltinCallee() == 0 && !nothrow(call->getDirectCallee())) return true;
        }
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (!make->getConstructor()->isTrivial() && !nothrow(make->getConstructor())) return true;
        }
        for (const Stmt *child : stmt->children()) {
            if (may_throw(child)) return true;
        }
        return false;
    }

    static bool catches_all(const CXXTryStmt *attempt) {
        for (unsigned at = 0; at < attempt->getNumHandlers(); ++at) {
            if (attempt->getHandler(at)->getExceptionDecl() == nullptr) return true;
        }
        return false;
    }

    // OC-0418: [[reproducible]] and [[unsequenced]] (C23), written before the
    // declaration or after its declarator.  Clang does not know them before
    // version 21 (an ignored attribute), so the source text decides.  0 none,
    // 1 reproducible, 2 unsequenced, the strongest of all declarations.
    int claimed_purity(const FunctionDecl *fn) const {
        static const llvm::Regex unsequenced("\\[\\[[[:space:]]*(__)?unsequenced(__)?[[:space:]]*\\]\\]");
        static const llvm::Regex reproducible("\\[\\[[[:space:]]*(__)?reproducible(__)?[[:space:]]*\\]\\]");
        int best = 0;
        for (const FunctionDecl *redecl : fn->redecls()) {
            SourceLocation name = sm_.getExpansionLoc(redecl->getLocation());
            SourceLocation begin = sm_.getExpansionLoc(redecl->getBeginLoc());
            if (name.isInvalid() || begin.isInvalid() || sm_.getFileID(begin) != sm_.getFileID(name)) continue;
            bool invalid = false;
            llvm::StringRef buffer = sm_.getBufferData(sm_.getFileID(name), &invalid);
            if (invalid) continue;
            unsigned start = sm_.getFileOffset(begin);
            unsigned at = sm_.getFileOffset(name);
            if (at < start || at > buffer.size()) continue;
            unsigned from = start > 200 ? start - 200 : 0;
            std::string before = buffer.substr(from, start - from).str();
            size_t cut = before.find_last_of(";{}");
            if (cut != std::string::npos) before = before.substr(cut + 1);
            std::string after = buffer.substr(at, 400).str();
            size_t stop = after.find_first_of(";{");
            if (stop != std::string::npos) after = after.substr(0, stop);
            std::string text = before + " " + buffer.substr(start, at - start).str() + " " + after;
            if (unsequenced.match(text)) best = 2;
            else if (reproducible.match(text) && best < 1) best = 1;
        }
        return best;
    }

    // In a function that claims one: a store into an object of static storage
    // (purity_write), for [[unsequenced]] a read of a non-const one
    // (purity_read), and a call of a function without the same claim
    // (purity_call; functions of system headers and calls through pointers are
    // not judged).
    void note_claimed_purity(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || context_.getLangOpts().CPlusPlus || !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr) return;
        if (!user_location(sm_, fn->getLocation())) return;
        int claim = claimed_purity(fn);
        if (claim == 0) return;
        auto global_object = [](const Expr *expr) -> const VarDecl * {
            expr = expr->IgnoreParenCasts();
            while (true) {
                if (const auto *member = dyn_cast<MemberExpr>(expr)) {
                    if (member->isArrow()) return nullptr;
                    expr = member->getBase()->IgnoreParenCasts();
                } else if (const auto *element = dyn_cast<ArraySubscriptExpr>(expr)) {
                    expr = element->getBase()->IgnoreParenCasts();
                } else {
                    break;
                }
            }
            const auto *ref = dyn_cast<DeclRefExpr>(expr);
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            return var != nullptr && var->hasGlobalStorage() ? var : nullptr;
        };
        std::vector<std::pair<const Stmt *, bool>> work{{fn->getBody(), false}};
        while (!work.empty()) {
            auto [stmt, address] = work.back();
            work.pop_back();
            if (stmt == nullptr || isa<BlockExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt)) continue;
            const Expr *target = nullptr;
            if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
                if (unary->getOpcode() == UO_AddrOf) {
                    work.push_back({unary->getSubExpr(), true});
                    continue;
                }
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) target = binary->getLHS();
            }
            if (target != nullptr && global_object(target) != nullptr) add_ast_mark("purity_write", target->getBeginLoc());
            if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                const auto *var = dyn_cast<VarDecl>(ref->getDecl());
                if (claim == 2 && !address && var != nullptr && var->hasGlobalStorage() &&
                    !context_.getBaseElementType(var->getType()).isConstQualified()) {
                    add_ast_mark("purity_read", ref->getBeginLoc());
                }
            }
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && callee->getBuiltinID() == 0 && callee->getCanonicalDecl() != fn->getCanonicalDecl() &&
                    user_location(sm_, callee->getLocation()) && claimed_purity(callee) < claim) {
                    add_ast_mark("purity_call", call->getBeginLoc());
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back({child, false});
        }
    }

    // OC-0003: undefined behaviour that is certain and that no other rule reports:
    // a store through a cast pointer into an object defined const (ub_const_write),
    // and a call through a cast of a function to a function type it does not have
    // (ub_call_type).  The delete form and null references come from Clang's
    // diagnostics (finish_diagnostics).
    void note_certain_ub(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr || fn->isDependentContext()) return;
        if (fn->isTemplateInstantiation() || !user_location(sm_, fn->getLocation())) return;
        auto const_object = [](const Expr *target) -> bool {
            // *(T *)&object or ((T *)&object)[i] or ((T *)&object)->field
            const Expr *pointer = nullptr;
            target = target->IgnoreParens();
            if (const auto *unary = dyn_cast<UnaryOperator>(target)) {
                if (unary->getOpcode() == UO_Deref) pointer = unary->getSubExpr();
            } else if (const auto *element = dyn_cast<ArraySubscriptExpr>(target)) {
                pointer = element->getBase();
            }
            if (pointer == nullptr) return false;
            const auto *cast = dyn_cast<ExplicitCastExpr>(pointer->IgnoreParenImpCasts());
            if (cast == nullptr) return false;
            const auto *address = dyn_cast<UnaryOperator>(cast->getSubExpr()->IgnoreParenImpCasts());
            if (address == nullptr || address->getOpcode() != UO_AddrOf) return false;
            const auto *ref = dyn_cast<DeclRefExpr>(address->getSubExpr()->IgnoreParens());
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            if (var == nullptr || isa<ParmVarDecl>(var) || var->getType()->isReferenceType()) return false;
            return var->getType().isConstQualified();
        };
        std::vector<const Stmt *> work{fn->getBody()};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr || isa<LambdaExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt)) continue;
            const Expr *target = nullptr;
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) target = binary->getLHS();
            } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) target = unary->getSubExpr();
            }
            if (target != nullptr && const_object(target)) add_ast_mark("ub_const_write", target->getBeginLoc());
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const Expr *callee = call->getCallee()->IgnoreParens();
                const auto *cast = dyn_cast<ExplicitCastExpr>(callee);
                if (cast != nullptr) {
                    const Expr *inner = cast->getSubExpr()->IgnoreParenImpCasts();
                    if (const auto *address = dyn_cast<UnaryOperator>(inner)) {
                        if (address->getOpcode() == UO_AddrOf) inner = address->getSubExpr()->IgnoreParens();
                    }
                    const auto *ref = dyn_cast<DeclRefExpr>(inner);
                    const auto *function = ref != nullptr ? dyn_cast<FunctionDecl>(ref->getDecl()) : nullptr;
                    const auto *pointer = cast->getType()->getAs<PointerType>();
                    if (function != nullptr && pointer != nullptr && pointer->getPointeeType()->isFunctionType()) {
                        // a noexcept difference is allowed
                        QualType called = context_.getFunctionTypeWithExceptionSpec(pointer->getPointeeType(), EST_None);
                        QualType real = context_.getFunctionTypeWithExceptionSpec(function->getType(), EST_None);
                        bool same = context_.getLangOpts().CPlusPlus ? context_.hasSameType(called, real)
                                                                     : context_.typesAreCompatible(called, real);
                        if (!same) add_ast_mark("ub_call_type", call->getBeginLoc());
                    }
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
    }

    // C++ with exceptions: a main whose statements that can throw are not all
    // inside a try block with a catch (...) handler.
    bool unguarded_main(const Decl *decl) const {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !context_.getLangOpts().CPlusPlus || !context_.getLangOpts().CXXExceptions || !fn->isMain() ||
            !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr) return false;
        if (const auto *whole = dyn_cast<CXXTryStmt>(fn->getBody())) return !catches_all(whole);
        const auto *body = dyn_cast<CompoundStmt>(fn->getBody());
        if (body == nullptr) return false;
        for (const Stmt *item : body->body()) {
            if (const auto *attempt = dyn_cast<CXXTryStmt>(item)) {
                if (catches_all(attempt)) continue;
            }
            if (may_throw(item)) return true;
        }
        return false;
    }

    // C++: a declaration in a namespace after a using-declaration of its name
    // from that namespace (the using-declaration does not see it).
    bool straddled_by_using(const Decl *decl) {
        if (!context_.getLangOpts().CPlusPlus) return false;
        if (const auto *brought = dyn_cast<UsingDecl>(decl)) {
            if (user_location(sm_, brought->getLocation())) usings_.push_back(brought);
            return false;
        }
        const auto *named = dyn_cast<NamedDecl>(decl);
        if (named == nullptr || named->getIdentifier() == nullptr || named->isImplicit() || !user_location(sm_, named->getLocation())) return false;
        if (!(isa<FunctionDecl>(named) || isa<FunctionTemplateDecl>(named))) return false;
        const auto *space = dyn_cast<NamespaceDecl>(named->getDeclContext());
        if (space == nullptr) return false;
        for (const UsingDecl *brought : usings_) {
            if (brought->getDeclName() != named->getDeclName()) continue;
            const NamespaceDecl *target = nullptr;
            for (const UsingShadowDecl *shadow : brought->shadows()) {
                target = dyn_cast<NamespaceDecl>(shadow->getTargetDecl()->getDeclContext());
                if (target != nullptr) break;
            }
            if (target != nullptr && target->getCanonicalDecl() == space->getCanonicalDecl() &&
                sm_.isBeforeInTranslationUnit(brought->getLocation(), named->getLocation())) return true;
        }
        return false;
    }

    // C++: in an implicit instantiation, a named non-member call whose function
    // (its first declaration, the user's) comes after the template's definition
    // (mark late_call at the call).
    void note_late_calls(const Decl *decl) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !context_.getLangOpts().CPlusPlus || fn->getTemplateSpecializationKind() != TSK_ImplicitInstantiation) return;
        const FunctionDecl *pattern = fn->getTemplateInstantiationPattern();
        if (pattern == nullptr || fn->getBody() == nullptr || !user_location(sm_, pattern->getLocation())) return;
        late_calls_in(fn->getBody(), pattern->getLocation());
    }

    void late_calls_in(const Stmt *stmt, SourceLocation defined) {
        if (stmt == nullptr) return;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee != nullptr && !isa<CXXOperatorCallExpr>(call) && !isa<CXXMemberCallExpr>(call) && !isa<CXXMethodDecl>(callee) &&
                callee->getIdentifier() != nullptr) {
                const FunctionDecl *first = callee->getCanonicalDecl();
                if (const FunctionTemplateDecl *primary = callee->getPrimaryTemplate()) first = primary->getCanonicalDecl()->getTemplatedDecl();
                SourceLocation declared = first->getLocation();
                if (declared.isValid() && user_location(sm_, declared) && call->getBeginLoc().isValid() &&
                    sm_.isBeforeInTranslationUnit(defined, declared)) {
                    add_named_mark("late_call", call->getBeginLoc(), callee->getName());
                }
            }
        }
        for (const Stmt *child : stmt->children()) late_calls_in(child, defined);
    }

    // OC-0425: what a C call passes, for the comparison with the definition in
    // phase 2 (NodeRec::call_args).
    std::string call_args(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || callee->getBuiltinID() != 0 || !callee->hasExternalFormalLinkage()) return "";
        if (sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation()))) return "";
        PrintingPolicy policy(context_.getLangOpts());
        policy.SuppressTagKeyword = false;
        std::string text = callee->hasPrototype() ? "P;" : "N;";
        Pos first = call->getNumArgs() > 0 ? pos_of(sm_.getExpansionLoc(call->getArg(0)->getBeginLoc()))
                                           : pos_of(sm_.getExpansionLoc(call->getBeginLoc()));
        text += std::to_string(first.line) + ";" + std::to_string(first.column) + ";";
        text += callee->getType().getCanonicalType().getAsString(policy) + ";";
        for (unsigned index = 0; index < call->getNumArgs(); ++index) {
            const Expr *arg = call->getArg(index)->IgnoreParenImpCasts();
            QualType type = arg->getType();
            if (type.isNull() || type->isDependentType()) return "";
            if (type->isArrayType() || type->isFunctionType()) type = context_.getDecayedType(type);
            if (context_.isPromotableIntegerType(type)) type = context_.getPromotedIntegerType(type);
            if (const auto *builtin = type->getAs<BuiltinType>()) {
                if (builtin->getKind() == BuiltinType::Float) type = context_.DoubleTy;
            }
            if (index > 0) text += "|";
            text += type.getCanonicalType().getUnqualifiedType().getAsString(policy);
        }
        return text;
    }

    // The end of a statement for automatic fixes (src/fix): the position after its
    // last token and, when a `;` ends it, after the `;`.  Left 0 unless begin and
    // end are written in one file and in no macro.
    void note_fix_end(const Stmt *stmt, NodeRec &rec) {
        SourceLocation begin = stmt->getBeginLoc();
        SourceLocation end = stmt->getEndLoc();
        if (begin.isInvalid() || end.isInvalid() || begin.isMacroID() || end.isMacroID()) return;
        if (sm_.getFileID(begin) != sm_.getFileID(end)) return;
        const LangOptions &lang = context_.getLangOpts();
        SourceLocation after = Lexer::getLocForEndOfToken(end, 0, sm_, lang);
        if (after.isInvalid()) return;
        bool invalid = false;
        const char *last = sm_.getCharacterData(end, &invalid);
        if (invalid) return;
        if (!isa<NullStmt>(stmt) && *last != ';') {
            SourceLocation semi = Lexer::findLocationAfterToken(end, tok::semi, sm_, lang, false);
            if (semi.isValid()) after = semi;
        }
        if (after.isMacroID() || sm_.getFileID(after) != sm_.getFileID(begin)) return;
        rec.end_line = static_cast<int>(sm_.getSpellingLineNumber(after));
        rec.end_column = static_cast<int>(sm_.getSpellingColumnNumber(after));
    }

    // Interns one statement or expression (NodeCollector).
    int node_of(const Stmt *stmt, int parent_uid, int function_uid) {
        NodeRec rec;
        rec.uid = static_cast<int>(nodes.size());
        rec.kind = stmt->getStmtClassName();
        rec.pos = src_range_pos(stmt->getBeginLoc(), stmt->getEndLoc());
        rec.from_macro = stmt->getBeginLoc().isMacroID();
        SourceLocation spelled = sm_.getSpellingLoc(stmt->getBeginLoc());
        rec.in_system_header = spelled.isValid() && sm_.isInSystemHeader(spelled);
        rec.parent_uid = parent_uid;
        rec.function_uid = function_uid;
        auto role = roles_.find(stmt);
        if (role != roles_.end()) rec.role = role->second;
        note_roles(stmt);
        if (isa<IntegerLiteral>(stmt) || isa<FloatingLiteral>(stmt) || isa<CharacterLiteral>(stmt) ||
            isa<StringLiteral>(stmt)) {
            rec.spelling = literal_spelling(stmt);
        }
        if (isa<NullStmt>(stmt)) rec.before = char_before(stmt->getBeginLoc());
        if (!rec.role.empty() && !isa<CompoundStmt>(stmt)) note_fix_end(stmt, rec);
        if (context_.getLangOpts().CPlusPlus) note_cast_fix(stmt);
        rec.errno_write = errno_write(stmt);
        if (const auto *list = dyn_cast<InitListExpr>(stmt)) note_init_list(list, rec);
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            note_move(call);
            note_array_decay(call);
            if (unused_result(call)) {
                add_shape(rec, "unused_result");
                note_discard_fix(call);
            }
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) note_precedence(binary);
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (flexible_copy(binary)) add_shape(rec, "flexible_copy");
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) note_atomic_refs(ref);
        if (const auto *call = dyn_cast<CallExpr>(stmt)) note_thread_calls(call);
        if (const auto *call = dyn_cast<CallExpr>(stmt)) note_library_calls(call);
        if (const auto *call = dyn_cast<CallExpr>(stmt)) note_signal_calls(call);
        note_fgets_index(stmt);
        note_process_calls(stmt);
        note_stream_positions(stmt);
        note_batch35(stmt);
        if (const auto *block = dyn_cast<CompoundStmt>(stmt)) note_dead_statements(block);
        note_batch37(stmt);
        note_batch39(stmt);
        note_batch40(stmt);
        note_batch41(stmt);
        note_batch42(stmt);
        note_batch43(stmt);
        note_batch44(stmt);
        note_batch45(stmt);
        note_batch46(stmt);
        note_batch47(stmt);
        note_batch48(stmt);
        note_batch55(stmt);
        note_batch57(stmt);
        note_batch58(stmt);
        note_batch59(stmt);
        note_batch61(stmt);
        note_batch64_stmt(stmt);
        note_batch66(stmt);
        note_batch72(stmt);
        note_batch74(stmt);
        note_batch75(stmt);
        note_batch76(stmt);
        note_batch77(stmt);
        note_batch78(stmt);
        note_batch83(stmt);
        note_batch84(stmt);
        note_batch85(stmt);
        note_batch86(stmt);
        if (rec.function_uid < 0 || rec.function_uid >= static_cast<int>(decls.size()) || !decls[rec.function_uid].origin.instantiated) {
            note_batch73(stmt);
            note_batch80(stmt);
            note_batch81(stmt);
            note_batch90(stmt);
            note_batch91(stmt);
            note_batch93(stmt);
            note_batch94(stmt);
            note_batch95(stmt);
            note_batch96(stmt);
            note_batch97(stmt);
            if (const auto *explicit_cast = dyn_cast<ExplicitCastExpr>(stmt)) note_batch99(explicit_cast);
            note_batch101(stmt);
            note_batch102(stmt);
            note_batch103(stmt);
            note_batch107(stmt);
            note_batch109(stmt);
            note_batch110(stmt);
            note_batch115(stmt);
            note_batch119(stmt);
        }
        if (const auto *compare = dyn_cast<BinaryOperator>(stmt)) note_eof_compare(compare);
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (std_class(make->getType(), "thread") || std_class(make->getType(), "jthread")) creates_threads_ = true;
        }
        if (const auto *atomic = dyn_cast<AtomicExpr>(stmt)) {
            if (atomic->getOp() == AtomicExpr::AO__c11_atomic_compare_exchange_weak && !inside_loop(atomic)) {
                add_ast_mark("unlooped_wait", atomic->getBeginLoc());
            }
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp() && increment_with_effects(unary)) add_shape(rec, "busy_increment");
        }
        if (const auto *small = dyn_cast<Expr>(stmt)) {
            if (small_bitwise(small)) add_shape(rec, "small_bitwise");
        }
        if (const auto *lambda = dyn_cast<LambdaExpr>(stmt)) note_lambda(lambda, rec);
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) note_member_handle(back);
        if (const auto *generic = dyn_cast<GenericSelectionExpr>(stmt)) note_generic_types(generic);
        if (const auto *product = dyn_cast<BinaryOperator>(stmt)) {
            if (width_from_size(product)) add_shape(rec, "width_from_size");
        }
        if (const auto *generic = dyn_cast<GenericSelectionExpr>(stmt)) {
            if (!generic->getBeginLoc().isMacroID()) {
                add_shape(rec, "written_generic");
                const Expr *control = generic->isExprPredicate() ? generic->getControllingExpr() : nullptr;
                if (control != nullptr && control->HasSideEffects(context_)) add_pending(control, "generic_side_effect");
            }
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) note_scaled_offset(binary);
        if (const auto *explicit_cast = dyn_cast<ExplicitCastExpr>(stmt)) {
            if (alignment_increase(explicit_cast)) add_shape(rec, "align_increase");
        }
        if (const auto *fresh = dyn_cast<CXXNewExpr>(stmt)) {
            if (unmanaged_new(fresh)) add_shape(rec, "unmanaged_new");
        }
        if (const auto *expr = dyn_cast<Expr>(stmt)) note_temporary_use(expr, rec);
        if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            if (member_in_ctor_handler(member)) add_shape(rec, "handler_member");
        }
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            if (char_widened(expr)) add_shape(rec, "char_widened");
        }
        if (const auto *widen = dyn_cast<ExplicitCastExpr>(stmt)) {
            if (char_cast_widened(widen)) {
                SourceLocation written = sm_.getSpellingLoc(widen->getBeginLoc());
                if (written.isValid() && sm_.isInSystemHeader(written)) {
                    add_pending(widen->getSubExpr()->IgnoreParenImpCasts(), "char_widened");
                } else {
                    add_shape(rec, "char_widened");
                }
            }
        }
        note_float_counter(stmt);
        if (isa<IntegerLiteral>(stmt) || isa<GNUNullExpr>(stmt)) {
            if (const char *null = null_shape(cast<Expr>(stmt))) rec.shape = null;
        }
        if (const auto *explicit_cast = dyn_cast<ExplicitCastExpr>(stmt)) note_cast(explicit_cast, rec);
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) note_member_compare(binary, rec);
        if (const auto *explicit_cast = dyn_cast<ExplicitCastExpr>(stmt)) note_pointer_casts(explicit_cast, rec);
        auto shaped = pending_shape_.find(stmt);
        if (shaped != pending_shape_.end()) add_shape(rec, shaped->second);
        if (const auto *attempt = dyn_cast<CXXTryStmt>(stmt)) note_shadowed_handlers(attempt);
        SourceLocation key = stmt->getBeginLoc();
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) key = binary->getOperatorLoc();
        if (const auto *choice = dyn_cast<AbstractConditionalOperator>(stmt)) key = choice->getQuestionLoc();
        rec.macro_body = in_macro_body(key);
        for (const Stmt *child : stmt->children()) {
            if (child != nullptr) ++rec.child_count;
        }
        if (isa<SwitchStmt>(stmt) || isa<IfStmt>(stmt) || parent_uid < 0) {
            rec.has_skipped_code = skips_inside(stmt->getSourceRange());
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            rec.detail = binary->getOpcodeStr().str();
            // The operator written in a macro body, its operands passed as macro
            // arguments: the operator belongs to the macro, the node is placed there.
            SourceLocation op_loc = binary->getOperatorLoc();
            if (op_loc.isMacroID() && !sm_.isMacroArgExpansion(op_loc)) {
                rec.pos = src_pos_of(op_loc);
                rec.from_macro = true;
                rec.in_system_header = sm_.isInSystemHeader(sm_.getSpellingLoc(op_loc));
            }
        } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            rec.detail = UnaryOperator::getOpcodeStr(unary->getOpcode()).str();
        } else if (const auto *named = dyn_cast<CXXNamedCastExpr>(stmt)) {
            rec.detail = named->getCastName();
        } else if (const auto *jump = dyn_cast<GotoStmt>(stmt)) {
            rec.detail = jump->getLabel()->getName().str();
            rec.ref_uid = decl_of(jump->getLabel());
        } else if (const auto *label = dyn_cast<LabelStmt>(stmt)) {
            rec.detail = label->getName();
            rec.ref_uid = decl_of(label->getDecl());
        } else if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            rec.ref_uid = decl_of(ref->getDecl());
        } else if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            rec.ref_uid = decl_of(member->getMemberDecl());
            rec.detail = member->isArrow() ? "->" : ".";
        } else if (const auto *lookup = dyn_cast<OverloadExpr>(stmt)) {
            // UnresolvedLookupExpr, UnresolvedMemberExpr: the name a template calls,
            // resolved only at instantiation (a use for phase 2)
            if (lookup->getName().isIdentifier()) rec.detail = lookup->getName().getAsString();
        } else if (const auto *literal = dyn_cast<IntegerLiteral>(stmt)) {
            rec.detail = llvm::toString(literal->getValue(), 10, false);
        } else if (const auto *text = dyn_cast<StringLiteral>(stmt)) {
            rec.detail = built_name_pattern(text);
        } else if (const auto *fresh = dyn_cast<CXXNewExpr>(stmt)) {
            rec.detail = placement_new(fresh) ? "placement" : "";
        } else if (const auto *member_call = dyn_cast<CXXMemberCallExpr>(stmt)) {
            rec.detail = member_call->getMethodDecl() != nullptr && isa<CXXDestructorDecl>(member_call->getMethodDecl()) ? "destructor" : "";
        } else if (const auto *op_call = dyn_cast<CXXOperatorCallExpr>(stmt)) {
            rec.detail = getOperatorSpelling(op_call->getOperator());
        } else if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            rec.detail = branch->getElse() != nullptr ? "else" : "";
        } else if (const auto *address = dyn_cast<AddrLabelExpr>(stmt)) {
            rec.ref_uid = decl_of(address->getLabel());
        } else if (const auto *handler = dyn_cast<CXXCatchStmt>(stmt)) {
            rec.detail = handler->getExceptionDecl() == nullptr ? "..." : "";
            if (const VarDecl *caught = handler->getExceptionDecl()) {
                rec.ref_uid = decl_of(caught);
                rec.type_uid = type_of(handler->getCaughtType());
                if (shadowed_handlers_.count(handler) > 0) {
                    rec.detail = "shadowed";
                    SourceLocation name = caught_name_loc(caught);
                    if (name.isValid()) decls[static_cast<size_t>(rec.ref_uid)].type_pos = pos_of(sm_.getExpansionLoc(name));
                }
            }
        } else if (const auto *trait = dyn_cast<UnaryExprOrTypeTraitExpr>(stmt)) {
            if (trait->getKind() == UETT_SizeOf) rec.detail = trait->isArgumentType() ? "sizeof_type" : "sizeof";
            if (!trait->isArgumentType() && !trait->getArgumentExpr()->isInstantiationDependent() &&
                !trait->getArgumentExpr()->getType()->isVariablyModifiedType()) {
                rec.side_effect = trait->getArgumentExpr()->HasSideEffects(context_, false);
            }
        } else if (const auto *typeid_expr = dyn_cast<CXXTypeidExpr>(stmt)) {
            rec.detail = typeid_expr->isTypeOperand() ? "type"
                       : !typeid_expr->isValueDependent() && typeid_expr->isPotentiallyEvaluated() ? "polymorphic" : "expr";
        } else if (const auto *removal = dyn_cast<CXXDeleteExpr>(stmt)) {
            add_shape(rec, "raw_delete");
            QualType destroyed = removal->getDestroyedType();
            if (!destroyed.isNull() && !destroyed->isDependentType() && destroyed->isRecordType() &&
                destroyed->isIncompleteType()) {
                rec.detail = "incomplete";
            }
        } else if (const auto *choice = dyn_cast<SwitchStmt>(stmt)) {
            note_switch(choice, rec);
        } else if (isa<DefaultStmt>(stmt)) {
            auto known = default_order_.find(stmt);
            rec.detail = known != default_order_.end() ? known->second : "";
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (!context_.getLangOpts().CPlusPlus) rec.call_args = call_args(call);
            if (rec.ref_uid < 0 && !isa<CXXMemberCallExpr>(call) && !isa<CXXOperatorCallExpr>(call) && call->getDirectCallee() != nullptr) {
                rec.ref_uid = decl_of(call->getDirectCallee());
            }
            const auto *callee = dyn_cast_or_null<FunctionDecl>(call->getCalleeDecl());
            if (callee != nullptr && !isa<CXXOperatorCallExpr>(call)) {
                OverloadedOperatorKind op = callee->getOverloadedOperator();
                if (op == OO_New || op == OO_Delete || op == OO_Array_New || op == OO_Array_Delete) rec.detail = "operator_new_delete";
            }
        }
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            rec.type_uid = type_of(expr->getType());
            rec.is_dependent = expr->isTypeDependent() || expr->isValueDependent();
        }
        if (const auto *generic = dyn_cast<GenericSelectionExpr>(stmt)) {
            rec.detail = generic->getNumAssocs() == 1 && generic->getAssociation(0).getTypeSourceInfo() == nullptr ? "default_only" : "";
        }
        nodes.push_back(rec);
        // A smart pointer made from a raw pointer: a marker node at that argument
        // (OC-0371 no_raw_smart_pointer_ctor).
        if (const Expr *raw = raw_smart_pointer_arg(stmt)) {
            NodeRec arg;
            arg.uid = static_cast<int>(nodes.size());
            arg.kind = "RawSmartPointer";
            arg.pos = src_pos_of(raw->getBeginLoc());
            arg.from_macro = raw->getBeginLoc().isMacroID();
            arg.in_system_header = rec.in_system_header;
            arg.parent_uid = rec.uid;
            arg.function_uid = function_uid;
            nodes.push_back(arg);
            return rec.uid;
        }
        // The range of a range-based for: a marker node at its start that counts the
        // function calls in it (OC-0345 simple_range_initializer).
        if (const auto *loop = dyn_cast<CXXForRangeStmt>(stmt)) {
            if (const Expr *range = loop->getRangeInit()) {
                NodeRec calls;
                calls.uid = static_cast<int>(nodes.size());
                calls.kind = "RangeInitCalls";
                calls.detail = std::to_string(count_calls(range));
                calls.pos = src_pos_of(range->getBeginLoc());
                calls.from_macro = range->getBeginLoc().isMacroID();
                calls.in_system_header = rec.in_system_header;
                calls.parent_uid = rec.uid;
                calls.function_uid = function_uid;
                nodes.push_back(calls);
            }
            return rec.uid;
        }
        // A default association between others: a marker node at `default`
        // (OC-0234 generic_default_position).
        if (const auto *generic = dyn_cast<GenericSelectionExpr>(stmt)) {
            unsigned count = generic->getNumAssocs();
            for (unsigned at = 1; at + 1 < count; ++at) {
                if (generic->getAssociation(at).getTypeSourceInfo() != nullptr) continue;
                NodeRec middle;
                middle.uid = static_cast<int>(nodes.size());
                middle.kind = "GenericDefaultMiddle";
                middle.pos = src_pos_of(generic->getDefaultLoc());
                middle.from_macro = generic->getDefaultLoc().isMacroID();
                middle.in_system_header = rec.in_system_header;
                middle.parent_uid = rec.uid;
                middle.function_uid = function_uid;
                nodes.push_back(middle);
            }
            return rec.uid;
        }
        // An `else if` whose `if` has no `else`: the chain is open.  A marker node at
        // the `else` keyword of the outer if (OC-0110 final_else).
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            const auto *inner = dyn_cast_or_null<IfStmt>(branch->getElse());
            if (inner != nullptr && inner->getElse() == nullptr) {
                NodeRec open;
                open.uid = static_cast<int>(nodes.size());
                open.kind = "OpenElseIfChain";
                open.pos = src_pos_of(branch->getElseLoc());
                open.from_macro = branch->getElseLoc().isMacroID();
                open.in_system_header = rec.in_system_header;
                open.parent_uid = rec.uid;
                open.function_uid = function_uid;
                open.has_skipped_code = rec.has_skipped_code;
                nodes.push_back(open);
                return rec.uid;
            }
        }
        return rec.uid;
    }

    // Placement new other than the non-allocating nothrow form.
    static bool placement_new(const CXXNewExpr *fresh) {
        if (fresh->getNumPlacementArgs() == 0) return false;
        if (fresh->getNumPlacementArgs() == 1) {
            QualType arg = fresh->getPlacementArg(0)->IgnoreParenImpCasts()->getType();
            const CXXRecordDecl *record = arg.isNull() ? nullptr : arg->getAsCXXRecordDecl();
            if (record != nullptr && record->getIdentifier() != nullptr && record->getName() == "nothrow_t") return false;
        }
        return true;
    }

    static bool smart_pointer_class(const CXXRecordDecl *record) {
        if (record == nullptr || record->getIdentifier() == nullptr) return false;
        if (record->getName() != "shared_ptr" && record->getName() != "unique_ptr") return false;
        return record->isInStdNamespace();
    }

    // The raw pointer argument of a std::shared_ptr or std::unique_ptr constructor
    // or reset call, if there is one.
    static const Expr *raw_smart_pointer_arg(const Stmt *stmt) {
        const Expr *arg = nullptr;
        if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            if (make->getNumArgs() >= 1 && smart_pointer_class(make->getConstructor()->getParent())) arg = make->getArg(0);
        } else if (const auto *call = dyn_cast<CXXMemberCallExpr>(stmt)) {
            const CXXMethodDecl *method = call->getMethodDecl();
            if (method != nullptr && method->getIdentifier() != nullptr && method->getName() == "reset" && call->getNumArgs() >= 1 &&
                smart_pointer_class(method->getParent())) {
                arg = call->getArg(0);
            }
        }
        if (arg == nullptr || isa<CXXDefaultArgExpr>(arg)) return nullptr;
        const Expr *bare = arg->IgnoreParenImpCasts();
        if (bare->isTypeDependent() || !bare->getType()->isPointerType()) return nullptr;
        if (released_by_smart_pointer(bare)) return nullptr;
        return bare;
    }

    // The pointer comes from release() of another smart pointer, also through casts:
    // ownership moves from smart pointer to smart pointer.
    static bool released_by_smart_pointer(const Expr *expr) {
        const auto *call = dyn_cast<CXXMemberCallExpr>(expr->IgnoreParenCasts());
        if (call == nullptr) return false;
        const CXXMethodDecl *method = call->getMethodDecl();
        return method != nullptr && method->getIdentifier() != nullptr && method->getName() == "release" &&
               smart_pointer_class(method->getParent());
    }

    // The function calls written in an expression: calls of functions, members and
    // overloaded operators; implicit conversion functions and lambda bodies do not
    // count.
    static int count_calls(const Stmt *stmt) {
        if (stmt == nullptr || isa<LambdaExpr>(stmt)) return 0;
        int count = 0;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const auto *member = dyn_cast<CXXMemberCallExpr>(call);
            bool conversion = member != nullptr && member->getMethodDecl() != nullptr &&
                              isa<CXXConversionDecl>(member->getMethodDecl());
            if (!conversion) ++count;
        }
        for (const Stmt *child : stmt->children()) count += count_calls(child);
        return count;
    }

    // The token at `loc` comes from a macro body (also of a macro called in a macro
    // argument), not from the file or from an argument written there.
    bool in_macro_body(SourceLocation loc) const {
        while (loc.isMacroID()) {
            if (!sm_.isMacroArgExpansion(loc)) return true;
            loc = sm_.getImmediateSpellingLoc(loc);
        }
        return loc.isValid() && sm_.isWrittenInScratchSpace(loc);
    }

    // The labels of a switch: how many, how many clauses (a top-level label of the
    // body starts a clause; `case 1: case 2:` nests and is one clause), and where
    // its default label sits in source order (first, last, middle, only).
    void note_switch(const SwitchStmt *choice, NodeRec &rec) {
        std::vector<const SwitchCase *> labels;
        for (const SwitchCase *label = choice->getSwitchCaseList(); label != nullptr;
             label = label->getNextSwitchCase()) {
            labels.push_back(label);
        }
        std::sort(labels.begin(), labels.end(), [this](const SwitchCase *left, const SwitchCase *right) {
            return sm_.isBeforeInTranslationUnit(left->getBeginLoc(), right->getBeginLoc());
        });
        rec.label_count = static_cast<int>(labels.size());
        for (size_t at = 0; at < labels.size(); ++at) {
            if (!isa<DefaultStmt>(labels[at])) continue;
            const char *where = labels.size() == 1 ? "only"
                              : at == 0 ? "first"
                              : at + 1 == labels.size() ? "last" : "middle";
            default_order_[labels[at]] = where;
            rec.detail = "default";
        }
        int clauses = 0;
        const Stmt *body = choice->getBody();
        if (const auto *block = dyn_cast_or_null<CompoundStmt>(body)) {
            for (const Stmt *item : block->body()) {
                if (isa<SwitchCase>(item)) ++clauses;
            }
        } else if (body != nullptr && isa<SwitchCase>(body)) {
            clauses = 1;
        }
        rec.clause_count = clauses;
        if (!skips_inside(choice->getSourceRange())) note_switch_clauses(choice, labels);
    }

    // Can control leave this statement at its end?  Unknown shapes (loops,
    // nested switches, try) count as no, so that nothing is reported for them.
    bool may_fall(const Stmt *stmt) const {
        if (stmt == nullptr) return true;
        if (isa<BreakStmt>(stmt) || isa<ReturnStmt>(stmt) || isa<ContinueStmt>(stmt) || isa<GotoStmt>(stmt) ||
            isa<IndirectGotoStmt>(stmt) || isa<CXXThrowExpr>(stmt)) {
            return false;
        }
        if (const auto *expr = dyn_cast<Expr>(stmt)) {
            const Expr *plain = expr->IgnoreParenImpCasts();
            if (isa<CXXThrowExpr>(plain)) return false;
            if (const auto *call = dyn_cast<CallExpr>(plain)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && (callee->isNoReturn() || callee->getBuiltinID() == Builtin::BI__builtin_unreachable)) return false;
            }
            return true;
        }
        if (const auto *block = dyn_cast<CompoundStmt>(stmt)) {
            // an empty statement after the end (`return x; ;`) is never reached
            const Stmt *end = nullptr;
            for (const Stmt *item : block->body()) {
                if (!isa<NullStmt>(item) || end == nullptr) end = item;
            }
            return end == nullptr || may_fall(end);
        }
        if (const auto *branch = dyn_cast<IfStmt>(stmt)) {
            return branch->getElse() == nullptr || may_fall(branch->getThen()) || may_fall(branch->getElse());
        }
        if (const auto *attributed = dyn_cast<AttributedStmt>(stmt)) return may_fall(attributed->getSubStmt());
        if (isa<DeclStmt>(stmt) || isa<NullStmt>(stmt)) return true;
        return false;
    }

    // OC-0111: the first part of a switch that breaks its structure
    // (switch_structure: a statement before the first label, a label nested in
    // another statement, a body that is no compound statement).  OC-0113: a label
    // that the clause before it falls into (fallthrough).
    void note_switch_clauses(const SwitchStmt *choice, const std::vector<const SwitchCase *> &labels) {
        const auto *block = dyn_cast_or_null<CompoundStmt>(choice->getBody());
        if (block == nullptr) {
            if (choice->getBody() != nullptr) pending_shape_[choice->getBody()] = "switch_structure";
            return;
        }
        std::set<const SwitchCase *> top;
        for (const Stmt *item : block->body()) {
            for (const auto *label = dyn_cast<SwitchCase>(item); label != nullptr;
                 label = dyn_cast<SwitchCase>(label->getSubStmt())) {
                top.insert(label);
            }
        }
        const Stmt *broken = nullptr;
        if (!block->body_empty() && !isa<SwitchCase>(block->body_front())) broken = block->body_front();
        if (broken == nullptr) {
            for (const SwitchCase *label : labels) {
                if (top.count(label) == 0) {
                    broken = label;
                    break;
                }
            }
        }
        if (broken != nullptr) {
            pending_shape_[broken] = "switch_structure";
            return;
        }
        const Stmt *last = nullptr;
        bool has_statements = false;
        for (const Stmt *item : block->body()) {
            if (const auto *label = dyn_cast<SwitchCase>(item)) {
                if (has_statements && may_fall(last)) {
                    std::string &pending = pending_shape_[label];
                    pending = pending.empty() ? "fallthrough" : pending + ",fallthrough";
                }
                const Stmt *inner = label->getSubStmt();
                while (const auto *chained = dyn_cast_or_null<SwitchCase>(inner)) inner = chained->getSubStmt();
                last = inner;
                has_statements = inner != nullptr;
            } else if (!(isa<NullStmt>(item) && has_statements)) {
                // `case 1: { return 0; };` the `;` after the block is never reached
                last = item;
                has_statements = true;
            }
        }
    }

    // A base specifier of a class definition, as a node of kind CXXBaseSpecifier
    // (detail "virtual" for a virtual base), parented to nothing; ref_uid is the class.
    // spelling: "derived|base", qualified names without template arguments ("?" for
    // a dependent base), for the class hierarchy of phase 2 (OC-0278).
    void base_node(const CXXBaseSpecifier &base, int class_uid, const CXXRecordDecl *record) {
        NodeRec rec;
        rec.uid = static_cast<int>(nodes.size());
        rec.kind = "CXXBaseSpecifier";
        rec.detail = base.isVirtual() ? "virtual" : "";
        rec.pos = src_pos_of(base.getBeginLoc());
        rec.from_macro = base.getBeginLoc().isMacroID();
        SourceLocation spelled = sm_.getSpellingLoc(base.getBeginLoc());
        rec.in_system_header = spelled.isValid() && sm_.isInSystemHeader(spelled);
        rec.ref_uid = class_uid;
        QualType base_type = base.getType();
        std::string base_name = "?";
        if (!base_type.isNull() && !base_type->isDependentType()) {
            if (const CXXRecordDecl *target = base_type->getAsCXXRecordDecl()) {
                if (const auto *special = dyn_cast<ClassTemplateSpecializationDecl>(target)) {
                    base_name = special->getSpecializedTemplate()->getQualifiedNameAsString();
                } else {
                    base_name = target->getQualifiedNameAsString();
                }
            }
        }
        if (!record->isLambda()) rec.spelling = record->getQualifiedNameAsString() + "|" + base_name;
        nodes.push_back(rec);
    }

    std::vector<NodeRec> nodes;
    std::vector<MacroRec> macros;

private:
    // The first token of code in the file that no guard block protects (invalid
    // if there is none).  A guard block is a top-level `#ifndef NAME` or
    // `#if !defined NAME` whose next directive is `#define NAME`, up to its
    // `#endif`; an `#else` or `#elif` of it is not protected.
    SourceLocation unguarded_code(FileID fid, const LangOptions &lang) const {
        Lexer lexer(fid, sm_.getBufferOrFake(fid), sm_, lang);
        Token tok;
        lexer.LexFromRawLexer(tok);
        int depth = 0;
        bool guarded = false;
        std::string pending;   // guard name waiting for its #define
        while (tok.isNot(tok::eof)) {
            if (tok.is(tok::hash) && tok.isAtStartOfLine()) {
                std::vector<std::string> words;
                lexer.LexFromRawLexer(tok);
                while (tok.isNot(tok::eof) && !tok.isAtStartOfLine()) {
                    words.push_back(tok.is(tok::raw_identifier) ? tok.getRawIdentifier().str()
                                                                 : std::string(tok::getPunctuatorSpelling(tok.getKind()) ? tok::getPunctuatorSpelling(tok.getKind()) : ""));
                    lexer.LexFromRawLexer(tok);
                }
                std::string name = words.empty() ? "" : words[0];
                if (!pending.empty()) {
                    guarded = name == "define" && words.size() > 1 && words[1] == pending;
                    pending.clear();
                }
                if (name == "if" || name == "ifdef" || name == "ifndef") {
                    if (depth == 0) {
                        guarded = false;
                        if (name == "ifndef" && words.size() > 1) {
                            pending = words[1];
                        } else if (name == "if" && words.size() > 3 && words[1] == "!" && words[2] == "defined") {
                            pending = words[3] == "(" && words.size() > 4 ? words[4] : words[3];
                        }
                    }
                    ++depth;
                } else if (name == "endif") {
                    if (depth > 0) --depth;
                    if (depth == 0) guarded = false;
                } else if ((name == "else" || name == "elif") && depth == 1) {
                    guarded = false;
                }
                continue;
            }
            if (!(depth > 0 && guarded) && !offset_skipped(fid, sm_.getFileOffset(tok.getLocation()))) {
                return tok.getLocation();
            }
            lexer.LexFromRawLexer(tok);
        }
        return SourceLocation();
    }

    // Does `include_loc` lie inside a declaration of the TU (looking through
    // extern "C" blocks, which wrap ordinary includes)?
    bool included_in_declaration(SourceLocation include_loc) const {
        if (include_loc.isInvalid()) return false;
        std::vector<const DeclContext *> todo{context_.getTranslationUnitDecl()};
        while (!todo.empty()) {
            const DeclContext *scope = todo.back();
            todo.pop_back();
            for (const Decl *decl : scope->decls()) {
                if (const auto *linkage = dyn_cast<LinkageSpecDecl>(decl)) {
                    if (linkage->hasBraces()) {
                        todo.push_back(linkage);
                        continue;
                    }
                }
                SourceLocation first = sm_.getExpansionLoc(decl->getBeginLoc());
                SourceLocation last = sm_.getExpansionLoc(decl->getEndLoc());
                if (first.isInvalid() || last.isInvalid()) continue;
                if (sm_.isBeforeInTranslationUnit(first, include_loc) &&
                    sm_.isBeforeInTranslationUnit(include_loc, last)) {
                    return true;
                }
            }
        }
        return false;
    }

    // The record of a #define or #undef: its name and where its # is.
    MacroRec directive_rec(const char *kind, Preprocessor &pp, const Token &name) {
        MacroRec rec;
        rec.uid = static_cast<int>(macros.size());
        rec.kind = kind;
        rec.name = pp.getSpelling(name);
        SourceLocation loc = name.getLocation();
        rec.loc = loc;
        rec.name_pos = pos_of(loc);
        rec.pos = rec.name_pos;
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(loc);
        llvm::StringRef buffer = sm_.getBufferData(at.first);
        for (unsigned back = at.second; back > 0; --back) {
            char ch = buffer[back - 1];
            if (ch == '\n') break;
            if (ch == '#') {
                rec.pos = pos_of(loc.getLocWithOffset(-static_cast<int>(at.second - back + 1)));
                break;
            }
        }
        return rec;
    }

    // The type specifiers as written: is the declared type spelled as a builtin
    // type, and was `signed` or `unsigned` written?  Plain `int` and `signed int`
    // are the same type, only the spelling tells them apart.
    void note_class_shape(const NamedDecl *decl, DeclRec &rec) {
        const auto *record = dyn_cast<CXXRecordDecl>(decl);
        if (record == nullptr || !record->isThisDeclarationADefinition() || !record->hasDefinition()) return;
        if (!record->isDependentType() && record->isAbstract()) {
            for (const CXXMethodDecl *method : record->methods()) {
                if (method->isCopyAssignmentOperator() && method->getAccess() == AS_public && !method->isDeleted()) {
                    rec.abstract_public_copy = true;
                }
            }
        }
        bool template_ctor = false;
        bool template_assign = false;
        for (const Decl *member : record->decls()) {
            const auto *pattern = dyn_cast<FunctionTemplateDecl>(member);
            if (pattern == nullptr) continue;
            const FunctionDecl *fn = pattern->getTemplatedDecl();
            if (fn->getNumParams() < 1 || fn->getMinRequiredArguments() > 1) continue;
            if (isa<CXXConstructorDecl>(fn)) template_ctor = true;
            if (fn->getOverloadedOperator() == OO_Equal && fn->getNumParams() == 1) template_assign = true;
        }
        rec.template_ctor_no_copy = template_ctor && !record->hasUserDeclaredCopyConstructor();
        rec.template_assign_no_copy = template_assign && !record->hasUserDeclaredCopyAssignment();
    }

    // Spelled noexcept (noexcept, noexcept(true), throw()), and known.
    static bool spelled_noexcept(const FunctionDecl *fn) {
        const auto *proto = fn->getType()->getAs<FunctionProtoType>();
        if (proto == nullptr) return false;
        ExceptionSpecificationType spec = proto->getExceptionSpecType();
        return spec == EST_BasicNoexcept || spec == EST_NoexceptTrue || spec == EST_DynamicNone ||
               spec == EST_DependentNoexcept || spec == EST_Unevaluated || spec == EST_Uninstantiated ||
               spec == EST_Unparsed;
    }

    static bool same_class_param(const FunctionDecl *fn, unsigned at, const CXXRecordDecl *owner) {
        QualType type = fn->getParamDecl(at)->getType().getNonReferenceType();
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        return record != nullptr && owner != nullptr && record->getCanonicalDecl() == owner->getCanonicalDecl();
    }

    void note_must_not_throw(const NamedDecl *decl, DeclRec &rec) {
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || fn->isDefaulted() || fn->isDeleted() || fn->isImplicit() || fn->isDependentContext()) return;
        const auto *proto = fn->getType()->getAs<FunctionProtoType>();
        if (proto == nullptr) return;
        if (isa<CXXDestructorDecl>(fn)) {
            rec.may_throw = proto->getExceptionSpecType() == EST_NoexceptFalse;
            return;
        }
        bool must = false;
        const auto *method = dyn_cast<CXXMethodDecl>(fn);
        if (const auto *ctor = dyn_cast<CXXConstructorDecl>(fn)) must = ctor->isMoveConstructor();
        if (method != nullptr && method->isMoveAssignmentOperator()) must = true;
        if (fn->getIdentifier() != nullptr && fn->getName() == "swap") {
            if (method != nullptr && !method->isStatic() && fn->getNumParams() == 1) {
                must = same_class_param(fn, 0, method->getParent());
            } else if (method == nullptr && fn->getNumParams() == 2) {
                QualType left = fn->getParamDecl(0)->getType().getNonReferenceType().getUnqualifiedType();
                QualType right = fn->getParamDecl(1)->getType().getNonReferenceType().getUnqualifiedType();
                must = context_.hasSameType(left, right) && left->isRecordType() &&
                       fn->getParamDecl(0)->getType()->isLValueReferenceType();
            }
        }
        if (method != nullptr && method->getOverloadedOperator() == OO_Call) {
            const CXXRecordDecl *owner = method->getParent();
            if (owner->getIdentifier() != nullptr && owner->getName() == "hash" && owner->isInStdNamespace()) must = true;
        }
        rec.may_throw = must && !spelled_noexcept(fn);
    }

    // The = before `loc` (white space between), else `loc` itself.
    SourceLocation equal_before(SourceLocation loc) const {
        std::pair<FileID, unsigned> at = sm_.getDecomposedLoc(loc);
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(at.first, &invalid);
        if (invalid) return loc;
        unsigned offset = at.second;
        while (offset > 0) {
            char ch = buffer[offset - 1];
            if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
                --offset;
                continue;
            }
            if (ch == '=') return loc.getLocWithOffset(static_cast<int>(offset) - 1 - static_cast<int>(at.second));
            break;
        }
        return loc;
    }

    // An overrider whose default argument differs in value from the overridden
    // function's, or that adds one; values that are not constants are left alone.
    void note_override_defaults(const NamedDecl *decl, DeclRec &rec) {
        const auto *method = dyn_cast<CXXMethodDecl>(decl);
        if (method == nullptr) return;
        rec.pure_overrides_impl = false;
        for (const CXXMethodDecl *base : method->overridden_methods()) {
            if (method->isPureVirtual() && !base->isPureVirtual()) rec.pure_overrides_impl = true;
            if (base->getNumParams() != method->getNumParams()) continue;
            for (unsigned at = 0; at < method->getNumParams(); ++at) {
                const ParmVarDecl *mine = method->getParamDecl(at);
                if (!mine->hasDefaultArg() || mine->hasUnparsedDefaultArg() || mine->hasUninstantiatedDefaultArg()) continue;
                const ParmVarDecl *theirs = base->getParamDecl(at);
                bool differs = !theirs->hasDefaultArg();
                if (!differs) {
                    if (theirs->hasUnparsedDefaultArg() || theirs->hasUninstantiatedDefaultArg()) continue;
                    Expr::EvalResult left;
                    Expr::EvalResult right;
                    const Expr *own = mine->getDefaultArg();
                    const Expr *other = theirs->getDefaultArg();
                    if (own == nullptr || other == nullptr || own->isValueDependent() || other->isValueDependent()) continue;
                    if (!own->EvaluateAsRValue(left, context_) || !other->EvaluateAsRValue(right, context_)) continue;
                    if (left.HasSideEffects || right.HasSideEffects) continue;
                    if (left.Val.isInt() && right.Val.isInt()) {
                        differs = llvm::APSInt::compareValues(left.Val.getInt(), right.Val.getInt()) != 0;
                    } else if (left.Val.isFloat() && right.Val.isFloat()) {
                        differs = !left.Val.getFloat().bitwiseIsEqual(right.Val.getFloat());
                    } else {
                        continue;
                    }
                }
                if (differs && rec.default_arg_pos.file < 0) {
                    const Expr *own = mine->getDefaultArg();
                    if (own != nullptr) rec.default_arg_pos = pos_of(equal_before(sm_.getExpansionLoc(own->getBeginLoc())));
                }
            }
        }
    }

    // The identifiers written in a function body, from the raw tokens of the file
    // between its braces (macros not expanded, skipped code included).
    const std::map<std::string, int> &body_names(const FunctionDecl *fn) {
        auto known = body_names_.find(fn);
        if (known != body_names_.end()) return known->second;
        std::map<std::string, int> &names = body_names_[fn];
        const Stmt *body = fn->getBody();
        SourceLocation open = sm_.getExpansionLoc(body->getBeginLoc());
        SourceLocation close = sm_.getExpansionRange(body->getEndLoc()).getEnd();
        if (open.isInvalid() || close.isInvalid()) return names;
        std::pair<FileID, unsigned> first = sm_.getDecomposedLoc(open);
        std::pair<FileID, unsigned> last = sm_.getDecomposedLoc(close);
        if (first.first != last.first || first.second > last.second) return names;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(first.first, &invalid);
        if (invalid) return names;
        Lexer lexer(sm_.getLocForStartOfFile(first.first), context_.getLangOpts(), buffer.begin(),
                    buffer.begin() + first.second, buffer.end());
        Token tok;
        while (true) {
            lexer.LexFromRawLexer(tok);
            if (tok.is(tok::eof)) break;
            if (sm_.getFileOffset(tok.getLocation()) > last.second) break;
            if (tok.is(tok::raw_identifier)) ++names[tok.getRawIdentifier().str()];
        }
        return names;
    }

    // The identifiers written in code of a function body that the preprocessor
    // skipped (an #if branch not taken in this build).  A variable named there
    // may be modified in another configuration of the same source.
    const std::set<std::string> &skipped_body_names(const FunctionDecl *fn) {
        auto known = skipped_body_names_.find(fn);
        if (known != skipped_body_names_.end()) return known->second;
        std::set<std::string> &names = skipped_body_names_[fn];
        const Stmt *body = fn->getBody();
        if (body == nullptr) return names;
        SourceLocation open = sm_.getExpansionLoc(body->getBeginLoc());
        SourceLocation close = sm_.getExpansionRange(body->getEndLoc()).getEnd();
        if (open.isInvalid() || close.isInvalid()) return names;
        std::pair<FileID, unsigned> first = sm_.getDecomposedLoc(open);
        std::pair<FileID, unsigned> last = sm_.getDecomposedLoc(close);
        auto ranges = skipped_.find(first.first);
        if (first.first != last.first || first.second > last.second || ranges == skipped_.end()) return names;
        std::vector<std::pair<unsigned, unsigned>> inside;
        for (const auto &range : ranges->second) {
            if (range.second >= first.second && range.first <= last.second) inside.push_back(range);
        }
        if (inside.empty()) return names;
        bool invalid = false;
        llvm::StringRef buffer = sm_.getBufferData(first.first, &invalid);
        if (invalid) return names;
        for (const auto &range : inside) {
            unsigned from = std::max(range.first, first.second);
            Lexer lexer(sm_.getLocForStartOfFile(first.first), context_.getLangOpts(), buffer.begin(),
                        buffer.begin() + from, buffer.end());
            Token tok;
            while (true) {
                lexer.LexFromRawLexer(tok);
                if (tok.is(tok::eof)) break;
                unsigned at = sm_.getFileOffset(tok.getLocation());
                if (at > range.second || at > last.second) break;
                if (tok.is(tok::raw_identifier)) names.insert(tok.getRawIdentifier().str());
            }
        }
        return names;
    }

    // The * of the outermost pointer of the written type.
    void note_pointer(TypeLoc loc, DeclRec &rec) {
        for (;;) {
            if (auto qualified = loc.getAs<QualifiedTypeLoc>()) {
                loc = qualified.getUnqualifiedLoc();
            } else if (auto paren = loc.getAs<ParenTypeLoc>()) {
                loc = paren.getInnerLoc();
            } else if (auto attributed = loc.getAs<AttributedTypeLoc>()) {
                loc = attributed.getModifiedLoc();
            } else {
                break;
            }
        }
        if (auto pointer = loc.getAs<PointerTypeLoc>()) {
            rec.pointer_pos = pos_of(sm_.getExpansionLoc(pointer.getStarLoc()));
        }
    }

    // A parameter written as an array, and where a `static` in its brackets is.
    void note_array_param(TypeLoc loc, DeclRec &rec) {
        while (auto paren = loc.getAs<ParenTypeLoc>()) loc = paren.getInnerLoc();
        auto array = loc.getAs<ArrayTypeLoc>();
        if (!array) return;
        rec.array_param = true;
        if (array.getTypePtr()->getSizeModifier() != ArraySizeModifier::Static) return;
        SourceLocation at = array.getLBracketLoc();
        for (int step = 0; step < 4 && at.isValid(); ++step) {
            std::optional<Token> next = Lexer::findNextToken(at, sm_, context_.getLangOpts());
            if (!next || next->is(tok::r_square)) return;
            if (next->is(tok::raw_identifier) && next->getRawIdentifier() == "static") {
                rec.static_array_pos = pos_of(sm_.getExpansionLoc(next->getLocation()));
                return;
            }
            at = next->getLocation();
        }
    }

    static void note_written(TypeLoc loc, DeclRec &rec) {
        for (;;) {
            if (auto qualified = loc.getAs<QualifiedTypeLoc>()) {
                loc = qualified.getUnqualifiedLoc();
            } else if (auto paren = loc.getAs<ParenTypeLoc>()) {
                loc = paren.getInnerLoc();
            } else if (auto attributed = loc.getAs<AttributedTypeLoc>()) {
                loc = attributed.getModifiedLoc();
            } else {
                break;
            }
        }
        if (auto builtin = loc.getAs<BuiltinTypeLoc>()) {
            rec.written_builtin = true;
            if (builtin.needsExtraLocalData()) {
                TypeSpecifierSign sign = builtin.getWrittenSignSpec();
                if (sign == TypeSpecifierSign::Signed) {
                    rec.sign_written = "signed";
                } else if (sign == TypeSpecifierSign::Unsigned) {
                    rec.sign_written = "unsigned";
                }
            }
        }
    }

    ASTContext &context_;
    // mutated_in_function: answers per variable, the analyzer of the last scope
    std::unordered_map<const VarDecl *, bool> mutated_;
    const Stmt *mutation_scope_ = nullptr;
    std::unique_ptr<ExprMutationAnalyzer> mutation_analyzer_;
    std::unique_ptr<MangleContext> mangler_;
    SourceManager &sm_;
    FlowFacts flow_{context_};
    std::map<FileID, int> file_ids_;
    std::map<const Type *, int> type_ids_;
    std::map<const NamedDecl *, int> decl_ids_;
    std::map<std::pair<const void *, unsigned>, int> groups_;
    std::map<const FunctionDecl *, std::map<std::string, int>> body_names_;
    std::map<const FunctionDecl *, std::set<std::string>> skipped_body_names_;
    std::map<const Stmt *, std::string> roles_;
    std::map<const Stmt *, std::string> default_order_;
    std::map<FileID, std::vector<std::pair<unsigned, unsigned>>> skipped_;
    std::set<const VarDecl *> errno_saved_;
    std::set<const Stmt *> shadowed_handlers_;
    std::map<const Stmt *, std::string> pending_shape_;
    std::map<FileID, std::string> ast_marks_;
    std::map<FileID, std::string> macro_marks_;           // FileRec.macro_marks
    std::map<FileID, std::string> fix_marks_;             // FileRec.fix_marks
    mutable std::map<unsigned, SourceLocation> macro_origin_;  // used_at: file location -> macro location
    std::set<std::pair<FileID, unsigned>> macro_place_seen_;
    std::map<unsigned, SourceLocation> decl_begins_;
    std::set<std::pair<const void *, std::string>> long_names_;
    std::vector<const UsingDecl *> usings_;
    std::vector<SourceLocation> unsafe_calls_;
    bool creates_threads_ = false;
    std::vector<SourceLocation> signal_calls_;
    std::map<const FunctionDecl *, bool> throwing_memo_;
    std::map<const FunctionDecl *, bool> pure_memo_;
    std::map<std::pair<const FunctionDecl *, unsigned>, bool> param_memo_;
    std::set<const InitListExpr *> init_lists_seen_;
    std::set<std::string> macro_names_;
    std::set<std::string> system_macro_names_;
    std::set<std::string> system_undefined_;
    std::vector<std::pair<const MacroInfo *, SourceLocation>> main_macros_;
    std::set<const MacroInfo *> used_macros_;
    std::set<std::string> guard_candidates_;
    std::vector<const FunctionDecl *> graph_functions_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> stream_uses_;
    std::set<unsigned> ctype_args_;
    std::map<std::string, std::string> macro_prefixes_;
    std::map<std::string, std::string> external_prefixes_;
    std::map<const VarDecl *, std::set<const Decl *>> static_users_;   // nullptr: used outside a function
    std::set<const VarDecl *> static_escapes_;
    std::map<SourceLocation, SourceLocation> operator_rhs_;
    std::vector<std::pair<const ParmVarDecl *, SourceLocation>> parameter_divisors_;
    std::set<const ParmVarDecl *> checked_params_;
    struct AtomicUse {
        unsigned offset = 0;
        bool read = false;
        bool looped = false;
        SourceLocation loc;
    };
    std::map<const VarDecl *, std::vector<AtomicUse>> atomic_uses_;
    std::vector<std::pair<const VarDecl *, SourceLocation>> const_writes_through_;
    std::set<const VarDecl *> reassigned_locals_;
    struct VaOp {
        int kind = 0;      // OC-0454: 1 start or copy, 2 va_arg, 3 va_end; OC-0206: the buffer family
        unsigned offset = 0;
        const Stmt *stmt = nullptr;
        const Decl *home = nullptr;
        SourceLocation mark;
    };
    std::map<const VarDecl *, std::vector<VaOp>> va_ops_;
    std::vector<VaOp> buffer_calls_;
    std::map<const VarDecl *, std::vector<VaOp>> buffer_values_;
    std::map<const VarDecl *, std::vector<VaOp>> buffer_reads_;
    std::vector<std::pair<const ParmVarDecl *, SourceLocation>> vla_sizes_;
    struct FileEvent {
        unsigned offset = 0;
        int direction = 0;     // 0 fclose or freopen, 1 read, 2 write
        std::string path;
        const CallExpr *call = nullptr;
        const Decl *home = nullptr;
    };
    std::vector<FileEvent> file_events_;
    std::set<const FunctionDecl *> decayed_functions_;
    std::vector<const FunctionDecl *> defined_functions_;
    struct ErrnoEntryTest {
        const FunctionDecl *function;
        SourceLocation at;
    };
    std::vector<ErrnoEntryTest> errno_entry_tests_;      // OC-0216, decided in finish_errno_helpers
    std::map<const CallExpr *, bool> errno_fresh_calls_;  // errno fresh right before the call
    std::map<const FunctionDecl *, bool> errno_helpers_;  // see errno_helper
    struct MutexOp {
        int kind = 0;   // 1 lock, 2 unlock, 3 destroy, 4 call of a function that locks
        std::pair<const ValueDecl *, bool> key;   // the variable and whether it was written as &variable
        const Stmt *stmt = nullptr;
        bool c11 = false;
    };
    std::vector<MutexOp> mutex_ops_;
    std::vector<const ReturnStmt *> returns_;
    std::vector<std::pair<const FunctionDecl *, const CallExpr *>> user_calls_;
    std::map<const FunctionDecl *, std::set<const ValueDecl *>> function_locks_;
    std::set<const ValueDecl *> recursive_mutexes_;
    std::map<const ValueDecl *, int> stream_modes_;   // 1 opened read-only only, 2 otherwise
    std::vector<std::pair<const ValueDecl *, const Expr *>> stream_puts_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> aligned_writes_;   // second: the aligned_alloc call
    std::vector<std::pair<const ValueDecl *, const CallExpr *>> reallocs_;
    std::vector<std::pair<const ValueDecl *, const CallExpr *>> thread_ops_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> thread_writes_;
    std::map<const ValueDecl *, int> mutex_kinds_;   // 1 plain only, 2 timed or unknown
    std::vector<std::pair<const ValueDecl *, const Expr *>> timed_locks_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> stream_closes_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> stream_writes_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> buffer_writes_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> readlinks_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> string_reads_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> path_checks_;
    std::vector<std::tuple<std::string, std::string, const Expr *>> cond_waits_;
    struct SyncUse {
        std::string key;
        const VarDecl *var;
        const Expr *arg;
        bool key_use;
    };
    std::vector<SyncUse> sync_uses_;
    std::set<const FunctionDecl *> thread_entries_;
    std::vector<std::pair<std::string, const WhileStmt *>> waits_by_condition_;
    std::vector<std::pair<std::string, const CallExpr *>> signals_;
    std::set<std::string> sync_initialized_;
    std::vector<std::pair<const ValueDecl *, const Stmt *>> path_opens_;
    struct PositionUse {
        const ValueDecl *position;
        const ValueDecl *stream;
        SourceLocation where;
    };
    std::vector<PositionUse> position_sets_;
    std::vector<std::pair<const ValueDecl *, const ValueDecl *>> position_gets_;
    std::vector<const CallExpr *> uid_calls_;
    std::vector<const CallExpr *> gid_calls_;
    std::vector<const CallExpr *> env_calls_;
    std::vector<const DeclRefExpr *> envp_refs_;
    std::set<const ValueDecl *> fields_checked_;
    std::vector<std::pair<const ValueDecl *, SourceLocation>> asctime_args_;
    std::set<const VarDecl *> literal_pointers_;
    std::set<const ValueDecl *> literal_unsure_;
    std::vector<std::pair<const ValueDecl *, SourceLocation>> literal_writes_;
    std::set<const FunctionDecl *> signal_handlers_;
    std::set<const FunctionDecl *> fault_handlers_;
    std::set<const FunctionDecl *> exit_handlers_;
    std::set<const ValueDecl *> fgets_buffers_;
    std::set<const ValueDecl *> length_checked_;
    std::vector<std::pair<const ValueDecl *, SourceLocation>> fgets_indexes_;
    std::set<std::tuple<std::string, FileID, unsigned>> ast_mark_seen_;  // once per code and place
    std::map<FileID, std::vector<std::pair<unsigned, unsigned>>> argument_ranges_;
    struct ScopeRange {
        FileID fid;
        unsigned begin;
        unsigned end;
        const char *kind;
    };
    std::vector<ScopeRange> scopes_;
    std::set<std::string> call_site_macros_;
};

// Feeds the preprocessor's events into the tables.
class MacroCollector : public PPCallbacks {
public:
    MacroCollector(std::shared_ptr<Tables> tables, Preprocessor &pp) : tables_(std::move(tables)), pp_(pp) {}

    void FileChanged(SourceLocation loc, FileChangeReason reason, SrcMgr::CharacteristicKind,
                     FileID) override {
        if (reason == EnterFile) tables_->note_entered(loc);
    }
    void MacroDefined(const Token &name, const MacroDirective *directive) override {
        tables_->note_define(pp_, name, directive);
        tables_->note_main_define(name, directive != nullptr ? directive->getMacroInfo() : nullptr);
        tables_->note_macro_prefix(name);
        tables_->note_macro_params(name, directive != nullptr ? directive->getMacroInfo() : nullptr);
        tables_->note_macro_name(name, directive != nullptr ? directive->getMacroInfo() : nullptr);
        tables_->note_fn_macro(name, directive != nullptr ? directive->getMacroInfo() : nullptr);
    }
    void MacroUndefined(const Token &name, const MacroDefinition &definition,
                        const MacroDirective *) override {
        tables_->note_undef(pp_, name, definition);
        tables_->note_macro_name_undef(name);
        tables_->note_macro_use(definition);
    }
    void Defined(const Token &, const MacroDefinition &definition, SourceRange) override { tables_->note_macro_use(definition); }
    void Ifdef(SourceLocation, const Token &, const MacroDefinition &definition) override { tables_->note_macro_use(definition); }
    void Ifndef(SourceLocation, const Token &name, const MacroDefinition &definition) override { tables_->note_ifndef(name, definition); }
    void Elifdef(SourceLocation, const Token &, const MacroDefinition &definition) override { tables_->note_macro_use(definition); }
    void Elifndef(SourceLocation, const Token &, const MacroDefinition &definition) override { tables_->note_macro_use(definition); }
    void MacroExpands(const Token &name, const MacroDefinition &definition, SourceRange range,
                      const MacroArgs *args) override {
        tables_->note_macro_use(definition);
        tables_->note_user_expansion(name, definition);
        tables_->note_expansion(pp_, name, definition, args);
        tables_->note_argument_range(definition, range);
        tables_->note_fn_macro_use(pp_, definition, range, args);
        tables_->note_unsafe_macro_args(definition, args);
    }
    void PragmaDirective(SourceLocation loc, PragmaIntroducerKind) override {
        tables_->note_pragma(loc);
    }
    void SourceRangeSkipped(SourceRange range, SourceLocation) override {
        tables_->note_skipped(range);
    }
    void If(SourceLocation loc, SourceRange condition, ConditionValueKind value) override {
        if (value != CVK_NotEvaluated) tables_->note_condition(pp_, loc, condition);
    }
    void Elif(SourceLocation loc, SourceRange condition, ConditionValueKind value, SourceLocation) override {
        if (value != CVK_NotEvaluated) tables_->note_condition(pp_, loc, condition);
    }

private:
    std::shared_ptr<Tables> tables_;
    Preprocessor &pp_;
};

class Collector : public RecursiveASTVisitor<Collector> {
public:
    explicit Collector(Tables &tables, SourceManager &sm) : tables_(tables), sm_(sm) {}

    // Instantiations are visited too: a rule decides per instantiation, and the
    // records carry origin.instantiated and the point of instantiation.
    bool shouldVisitTemplateInstantiations() const { return true; }

    bool VisitNamedDecl(NamedDecl *decl) {
        if (isa<TranslationUnitDecl>(decl)) {
            return true;
        }
        SourceLocation loc = decl->getLocation();
        if (loc.isValid() && sm_.isInSystemHeader(sm_.getExpansionLoc(loc))) {
            return true;   // added on demand, see Tables::decl_of
        }
        tables_.decl_of(decl);
        tables_.note_scope(decl);
        return true;
    }

private:
    Tables &tables_;
    SourceManager &sm_;
};

// Records the statements and expressions with their parents.  Template
// instantiations and implicit code are not visited (the template is), declarations
// of system headers are skipped as a whole, implicit casts are left out for now.
class NodeCollector : public RecursiveASTVisitor<NodeCollector> {
public:
    explicit NodeCollector(Tables &tables, SourceManager &sm) : tables_(tables), sm_(sm) {}

    bool TraverseDecl(Decl *decl) {
        if (decl == nullptr) {
            return true;
        }
        if (!isa<TranslationUnitDecl>(decl)) {
            SourceLocation loc = decl->getLocation();
            if (loc.isValid() && sm_.isInSystemHeader(sm_.getExpansionLoc(loc))) {
                return true;
            }
        }
        const auto *fn = dyn_cast<FunctionDecl>(decl);
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody()) {
            return RecursiveASTVisitor::TraverseDecl(decl);
        }
        int outer = function_;
        std::vector<int> outer_stack;
        outer_stack.swap(stack_);
        function_ = tables_.decl_of(fn);
        bool result = RecursiveASTVisitor::TraverseDecl(decl);
        function_ = outer;
        stack_.swap(outer_stack);
        return result;
    }

    bool VisitCXXRecordDecl(CXXRecordDecl *record) {
        if (record->isThisDeclarationADefinition() && record->hasDefinition()) {
            int class_uid = tables_.decl_of(record);
            for (const CXXBaseSpecifier &base : record->bases()) {
                tables_.base_node(base, class_uid, record);
            }
        }
        return true;
    }

    bool VisitTemplateSpecializationTypeLoc(TemplateSpecializationTypeLoc loc) {
        tables_.note_vector_bool(loc);
        return true;
    }

    bool VisitTypeOfExprTypeLoc(TypeOfExprTypeLoc loc) {
        tables_.note_batch70_type(loc);
        return true;
    }

    bool VisitTypeOfTypeLoc(TypeOfTypeLoc loc) {
        tables_.note_batch70_type(loc);
        return true;
    }

    bool VisitBitIntTypeLoc(BitIntTypeLoc loc) {
        tables_.note_batch70_type(loc);
        return true;
    }

    bool VisitTagTypeLoc(TagTypeLoc loc) {
        tables_.note_tag_use(loc);
        return true;
    }

    bool VisitTypedefTypeLoc(TypedefTypeLoc loc) {
        tables_.note_type_ref(loc.getTypePtr()->getDecl());
        return true;
    }

    bool VisitDeclRefExpr(DeclRefExpr *ref) {
        if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) tables_.note_var_ref(var, ref);
        if (const auto *constant = dyn_cast<EnumConstantDecl>(ref->getDecl())) {
            tables_.note_type_ref(dyn_cast<EnumDecl>(constant->getDeclContext()));
        }
        return true;
    }

    bool dataTraverseStmtPre(Stmt *stmt) {
        int parent = stack_.empty() ? -1 : stack_.back();
        SourceLocation loc = stmt->getBeginLoc();
        bool skipped = isa<ImplicitCastExpr>(stmt) ||
                       (loc.isValid() && sm_.isInSystemHeader(sm_.getExpansionLoc(loc)));
        if (const auto *implicit = dyn_cast<ImplicitCastExpr>(stmt)) {
            if (!(loc.isValid() && sm_.isInSystemHeader(sm_.getExpansionLoc(loc)))) {
                tables_.note_implicit_cast(implicit);
                tables_.note_batch40(implicit);
                tables_.note_batch72(implicit);
                tables_.note_batch82(implicit);
                tables_.note_batch97(implicit);
                tables_.note_batch99(implicit);
            }
        }
        stack_.push_back(skipped ? parent : tables_.node_of(stmt, parent, function_));
        return true;
    }

    bool dataTraverseStmtPost(Stmt *) {
        if (!stack_.empty()) stack_.pop_back();
        return true;
    }

private:
    Tables &tables_;
    SourceManager &sm_;
    int function_ = -1;
    std::vector<int> stack_;
};

// Counts the compile errors and keeps the first one; prints nothing.  Oculus
// reports units that did not compile cleanly, because a rule then sees only what
// Clang recovered.
class CountingDiagConsumer : public DiagnosticConsumer {
public:
    void HandleDiagnostic(DiagnosticsEngine::Level level, const Diagnostic &info) override {
        note_seen(level, info);
        if (level < DiagnosticsEngine::Error) {
            return;
        }
        llvm::SmallString<256> message;
        info.FormatDiagnostic(message);
        // Driver flags of another compiler (GCC's -fno-reorder-functions and the
        // like): remembered, the caller drops them and parses again.
        static const llvm::Regex unknown("unknown argument:? '([^']+)'");
        llvm::SmallVector<llvm::StringRef, 2> groups;
        if (unknown.match(message.str(), &groups)) {
            unknown_args.push_back(groups[1].str());
            return;
        }
        ++errors;
        if (first.empty()) {
            llvm::SmallString<256> text;
            info.FormatDiagnostic(text);
            if (info.getLocation().isValid() && info.hasSourceManager()) {
                const SourceManager &sm = info.getSourceManager();
                PresumedLoc where = sm.getPresumedLoc(sm.getExpansionLoc(info.getLocation()));
                if (where.isValid()) {
                    first = std::string(where.getFilename()) + ":" + std::to_string(where.getLine()) + ": ";
                }
            }
            first += text.str().str();
        }
    }
    // Keeps the diagnostics rules report (DiagSeen); a jump error is marked
    // when one of its notes names a try block or handler.
    void note_seen(DiagnosticsEngine::Level level, const Diagnostic &info) {
        unsigned id = info.getID();
        if (level == DiagnosticsEngine::Note) {
            if (last_jump && (id == diag::note_protected_by_cxx_try || id == diag::note_protected_by_cxx_catch)) seen.back().try_scope = true;
            if (!seen.empty() && seen.back().id == diag::warn_sometimes_uninit_var && id == diag::note_uninit_var_use && seen.back().use.isInvalid()) seen.back().use = info.getLocation();
            return;
        }
        last_jump = false;
        if (!kept_diagnostic(id)) return;
        DiagSeen one;
        one.id = id;
        one.loc = info.getLocation();
        one.error = level >= DiagnosticsEngine::Error;
        if (id == diag::err_pp_file_not_found && info.getNumArgs() > 0 && info.getArgKind(0) == DiagnosticsEngine::ak_std_string) {
            llvm::StringRef name = info.getArgStdStr(0);
            one.odd_name = name.contains('\'') || name.contains('\\') || name.contains('"') || name.contains("/*") || name.contains("//");
        }
        if (id == diag::err_undeclared_var_use) {
            llvm::SmallString<128> text;
            info.FormatDiagnostic(text);
            llvm::StringRef message(text);
            for (const char *name : {"'assert'", "'errno'", "'setjmp'", "'va_start'", "'va_arg'", "'va_end'", "'va_copy'", "'math_errhandling'"}) {
                one.macro_name = one.macro_name || message.ends_with(name);
            }
            if (!one.macro_name) return;
        }
        if (id == diag::err_atomic_specifier_bad_type) {
            llvm::SmallString<128> text;
            info.FormatDiagnostic(text);
            llvm::StringRef message = llvm::StringRef(text).rtrim();
            one.atomic_void = message.ends_with(" 'void'") || message.ends_with(" void'");
        }
        seen.push_back(one);
        last_jump = id == diag::err_goto_into_protected_scope || id == diag::err_switch_into_protected_scope;
    }
    int errors = 0;
    std::string first;
    std::vector<std::string> unknown_args;
    std::vector<DiagSeen> seen;
    bool last_jump = false;
};

// Exactly the one command Oculus was given, no lookup.
class SingleCommandDatabase : public tooling::CompilationDatabase {
public:
    explicit SingleCommandDatabase(tooling::CompileCommand command) : command_(std::move(command)) {}
    std::vector<tooling::CompileCommand> getCompileCommands(llvm::StringRef) const override {
        return {command_};
    }
    std::vector<std::string> getAllFiles() const override { return {command_.Filename}; }

private:
    tooling::CompileCommand command_;
};

std::vector<std::string> default_argv(const std::string &file) {
    llvm::StringRef name(file);
    bool cpp = name.ends_with(".cpp") || name.ends_with(".cc") || name.ends_with(".cxx") ||
               name.ends_with(".hpp");
    return {cpp ? "clang++" : "clang", "-c", file};
}


// One parsed translation unit, as records.  `problem` is set when Clang could not
// parse it at all; compile errors do not stop the analysis (the rules see what
// Clang recovered), they are counted.
struct UnitResult {
    std::string language;
    std::string standard;
    std::string problem;
    int compile_errors = 0;
    std::string first_error;
    std::vector<std::string> dropped;
    std::vector<FileRec> files;
    std::vector<TypeRec> types;
    std::vector<DeclRec> decls;
    std::vector<NodeRec> nodes;
    std::vector<MacroRec> macros;
    bool parsed = false;   // the AST was built (with or without compile errors)
};

// The argv of a `command` string of compile_commands.json.
inline std::vector<std::string> tokenize_command(const std::string &line) {
    llvm::BumpPtrAllocator alloc;
    llvm::StringSaver saver(alloc);
    llvm::SmallVector<const char *, 32> pieces;
    llvm::cl::TokenizeGNUCommandLine(line, saver, pieces);
    std::vector<std::string> argv;
    for (const char *piece : pieces) argv.emplace_back(piece);
    return argv;
}

// Copies the AST into the tables once Sema is done with the unit (template
// instantiation at the end of the TU included); the AST is freed afterwards.
class UnitConsumer : public ASTConsumer {
public:
    UnitConsumer(std::shared_ptr<Tables> tables, Preprocessor &pp, UnitResult &result)
        : tables_(std::move(tables)), pp_(pp), result_(result) {}

    void HandleTranslationUnit(ASTContext &context) override {
        const LangOptions &lang = context.getLangOpts();
        result_.language = lang.CPlusPlus ? "c++" : "c";
        result_.standard = LangStandard::getLangStandardForKind(lang.LangStd).getName();
        Tables &tables = *tables_;
        tables.finish_files(pp_);
        Collector collector(tables, context.getSourceManager());
        collector.TraverseDecl(context.getTranslationUnitDecl());
        NodeCollector node_collector(tables, context.getSourceManager());
        node_collector.TraverseDecl(context.getTranslationUnitDecl());
        tables.finish_lines(lang);
        tables.finish_scopes();
        result_.files = std::move(tables.files);
        result_.types = std::move(tables.types);
        result_.decls = std::move(tables.decls);
        result_.nodes = std::move(tables.nodes);
        result_.macros = std::move(tables.macros);
        result_.parsed = true;
    }

private:
    std::shared_ptr<Tables> tables_;
    Preprocessor &pp_;
    UnitResult &result_;
};

// Parses the unit with the macro collector attached to the preprocessor.
class UnitAction : public ASTFrontendAction {
public:
    explicit UnitAction(UnitResult &result) : result_(result) {}

protected:
    std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &instance, llvm::StringRef) override {
        auto tables = std::make_shared<Tables>(instance.getASTContext());
        Preprocessor &pp = instance.getPreprocessor();
        pp.addPPCallbacks(std::make_unique<MacroCollector>(tables, pp));
        return std::make_unique<UnitConsumer>(tables, pp, result_);
    }

private:
    UnitResult &result_;
};

class UnitActionFactory : public tooling::FrontendActionFactory {
public:
    explicit UnitActionFactory(UnitResult &result) : result_(result) {}
    std::unique_ptr<FrontendAction> create() override { return std::make_unique<UnitAction>(result_); }

private:
    UnitResult &result_;
};

// Parses FILE in DIRECTORY with the compiler argv of its compile command (argv[0]
// is the compiler; empty: a plain `clang -c FILE`).  Flags Clang does not know are
// dropped and the unit parsed again (a database written by a GCC build has some).
inline UnitResult parse_unit(const std::string &directory, const std::string &file,
                             std::vector<std::string> command_argv) {
    UnitResult result;
    if (command_argv.empty()) {
        command_argv = default_argv(file);
    }
    std::string resource_dir = OCULUS_RESOURCE_DIR;
    if (!resource_dir.empty()) {
        command_argv.insert(command_argv.begin() + 1, "-resource-dir=" + resource_dir);
    }
    CountingDiagConsumer quiet;
    std::vector<std::string> dropped;
    for (int attempt = 0; attempt < 4; ++attempt) {
        result = UnitResult();
        quiet = CountingDiagConsumer();
        diag_sink = &quiet.seen;
        SingleCommandDatabase database(tooling::CompileCommand(directory, file, command_argv, ""));
        tooling::ClangTool tool(database, {file});
        tool.appendArgumentsAdjuster(tooling::getClangStripOutputAdjuster());
        tool.appendArgumentsAdjuster(tooling::getClangStripDependencyFileAdjuster());
        tool.appendArgumentsAdjuster(rule_warning_adjuster());
        tool.setDiagnosticConsumer(&quiet);
        tool.setPrintErrorMessage(false);
        UnitActionFactory factory(result);
        tool.run(&factory);
        diag_sink = nullptr;
        if (quiet.unknown_args.empty()) {
            break;
        }
        for (const std::string &flag : quiet.unknown_args) {
            auto at = std::find(command_argv.begin() + 1, command_argv.end(), flag);
            if (at != command_argv.end()) {
                command_argv.erase(at);
                dropped.push_back(flag);
            }
        }
    }
    result.dropped = dropped;
    if (!result.parsed) {
        result = UnitResult();
        result.dropped = dropped;
        result.problem = "clang could not parse " + file;
        return result;
    }
    result.compile_errors = std::max(0, quiet.errors - rule_errors(quiet.seen));
    result.first_error = quiet.first;
    return result;
}

}  // namespace oculus
