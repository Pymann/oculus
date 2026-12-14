// oculus-clang: the JSON worker of Oculus.
//
// Parses one translation unit with Clang (LibTooling, unit_tables.h) and writes
// Oculus' RuleInformation for it as one JSON document to stdout.  The document is
// read by src/frontend/clang_frontend.aiml with sys.deserialize; its shape is the
// models in src/ir/ (doc/ir.md).  `oculus --frontend json` uses it; the default is
// the in-process shim (doc/inprocess_frontend.md), which fills the same records.
//
// Usage:
//   oculus-clang DIRECTORY FILE [-- COMPILER ARGV...]
//   oculus-clang DIRECTORY FILE --command "COMMAND LINE"
// The compiler argv is the one of compile_commands.json (argv[0] is the compiler).
// Exit code: 0 the document was written (it may still carry a problem), 2 usage.

#include "unit_tables.h"

#include "llvm/Support/JSON.h"

using namespace clang;
using namespace oculus;

namespace {

// Lean JSON: a field whose value is the default of its model field in src/ir/ is
// left out, and so is a position or origin that is all defaults. sys.deserialize
// gives a missing field its declared default, in nested models too (aiml
// spec/29 F29-16, F29-23), so the reader sees the same RuleInformation. Most
// fields of most records hold their default: on a unit that includes the LLVM
// headers this cuts the document to about a third (AIML's builtin_registry.cpp:
// 317 MB before), and with it the time to write, read and deserialize it.
// The defaults here must be the ones of the models; the end-to-end tests run
// both frontends against the same expectations.
void put_bool(llvm::json::OStream &out, const char *key, bool value, bool fallback) {
    if (value != fallback) out.attribute(key, value);
}

void put_num(llvm::json::OStream &out, const char *key, int64_t value, int64_t fallback) {
    if (value != fallback) out.attribute(key, value);
}

void put_text(llvm::json::OStream &out, const char *key, const std::string &value) {
    if (!value.empty()) out.attribute(key, value);
}

bool default_pos(const Pos &pos) { return pos.file == -1 && pos.line == 0 && pos.column == 0; }

void put_pos(llvm::json::OStream &out, const char *key, const Pos &pos) {
    if (default_pos(pos)) return;
    out.attributeObject(key, [&] {
        put_num(out, "file_uid", pos.file, -1);
        put_num(out, "line", static_cast<int64_t>(pos.line), 0);
        put_num(out, "column", static_cast<int64_t>(pos.column), 0);
    });
}

void put_src_pos(llvm::json::OStream &out, const char *key, const SrcPos &pos) {
    if (default_pos(pos.spelling) && default_pos(pos.expansion) && !pos.from_macro && pos.macro.empty()) return;
    out.attributeObject(key, [&] {
        put_pos(out, "spelling", pos.spelling);
        put_pos(out, "expansion", pos.expansion);
        put_bool(out, "from_macro", pos.from_macro, false);
        put_text(out, "macro", pos.macro);
    });
}

void put_origin(llvm::json::OStream &out, const char *key, const Origin &origin) {
    if (!origin.in_system_header && !origin.from_macro && !origin.from_macro_arg && !origin.implicit && !origin.instantiated) return;
    out.attributeObject(key, [&] {
        put_bool(out, "in_system_header", origin.in_system_header, false);
        put_bool(out, "from_macro", origin.from_macro, false);
        put_bool(out, "from_macro_arg", origin.from_macro_arg, false);
        put_bool(out, "implicit", origin.implicit, false);
        put_bool(out, "instantiated", origin.instantiated, false);
    });
}

void write_document(llvm::raw_ostream &stream, const UnitResult &unit) {
    const UnitResult *tables = &unit;
    llvm::json::OStream out(stream);
    out.object([&] {
        out.attribute("frontend", "clang " CLANG_VERSION_STRING);
        out.attribute("language", unit.language);
        out.attribute("standard", unit.standard);
        out.attribute("problem", unit.problem);
        out.attribute("compile_errors", unit.compile_errors);
        out.attribute("first_error", unit.first_error);
        out.attributeArray("dropped_flags", [&] {
            for (const std::string &flag : unit.dropped) out.value(flag);
        });
        out.attributeArray("files", [&] {
            for (const FileRec &file : tables->files) {
                out.object([&] {
                    put_num(out, "uid", file.uid, -1);
                    put_text(out, "path", file.path);
                    put_text(out, "kind", file.kind);
                    put_bool(out, "is_main", file.is_main, false);
                    put_bool(out, "include_guarded", file.include_guarded, true);
                    put_num(out, "first_line", file.first_line, 0);
                    put_num(out, "first_column", file.first_column, 0);
                    put_bool(out, "included_in_declaration", file.included_in_declaration, false);
                    put_text(out, "line_classes", file.line_classes);
                    put_text(out, "lexical_marks", file.lexical_marks);
                    put_text(out, "macro_marks", file.macro_marks);
                    put_text(out, "fix_marks", file.fix_marks);
                });
            }
        });
        out.attributeArray("types", [&] {
            for (const TypeRec &type : tables->types) {
                out.object([&] {
                    put_num(out, "uid", type.uid, -1);
                    put_text(out, "kind", type.kind);
                    put_text(out, "name", type.name);
                    put_num(out, "canonical_uid", type.canonical_uid, -1);
                    put_num(out, "sugar_uid", type.sugar_uid, -1);
                    put_num(out, "decl_uid", type.decl_uid, -1);
                    put_bool(out, "is_typedef", type.is_typedef, false);
                    put_bool(out, "is_builtin", type.is_builtin, false);
                    put_bool(out, "is_bool", type.is_bool, false);
                    put_bool(out, "is_integer", type.is_integer, false);
                    put_bool(out, "int_signed", type.int_signed, false);
                    put_num(out, "int_width", type.int_width, 0);
                    put_bool(out, "plain_char", type.plain_char, false);
                    put_bool(out, "is_enum", type.is_enum, false);
                    put_bool(out, "is_record", type.is_record, false);
                    put_bool(out, "is_dependent", type.is_dependent, false);
                    put_num(out, "enum_underlying_uid", type.enum_underlying_uid, -1);
                    put_text(out, "array_kind", type.array_kind);
                    put_num(out, "array_size", type.array_size, -1);
                    put_num(out, "element_uid", type.element_uid, -1);
                    put_bool(out, "is_pointer", type.is_pointer, false);
                });
            }
        });
        out.attributeArray("decls", [&] {
            for (const DeclRec &decl : tables->decls) {
                out.object([&] {
                    put_num(out, "uid", decl.uid, -1);
                    put_text(out, "kind", decl.kind);
                    put_text(out, "name", decl.name);
                    put_src_pos(out, "pos", decl.pos);
                    put_pos(out, "name_pos", decl.name_pos);
                    put_origin(out, "origin", decl.origin);
                    put_pos(out, "instantiation_pos", decl.instantiation_pos);
                    put_num(out, "type_uid", decl.type_uid, -1);
                    put_num(out, "parent_uid", decl.parent_uid, -1);
                    put_bool(out, "is_definition", decl.is_definition, false);
                    put_bool(out, "is_bit_field", decl.is_bit_field, false);
                    put_num(out, "bit_width", decl.bit_width, -1);
                    put_bool(out, "written_builtin", decl.written_builtin, false);
                    put_text(out, "sign_written", decl.sign_written);
                    put_text(out, "tag", decl.tag);
                    put_text(out, "storage", decl.storage);
                    put_bool(out, "is_inline", decl.is_inline, false);
                    put_bool(out, "is_local", decl.is_local, false);
                    put_bool(out, "is_param", decl.is_param, false);
                    put_num(out, "param_count", decl.param_count, -1);
                    put_num(out, "virtual_bases", decl.virtual_bases, 0);
                    put_bool(out, "is_scoped", decl.is_scoped, false);
                    put_bool(out, "is_fixed", decl.is_fixed, false);
                    put_bool(out, "has_init", decl.has_init, false);
                    put_bool(out, "constant_init", decl.constant_init, false);
                    put_num(out, "overrides", decl.overrides, 0);
                    put_bool(out, "override_written", decl.override_written, false);
                    put_bool(out, "is_noreturn", decl.is_noreturn, false);
                    put_bool(out, "returns_void", decl.returns_void, false);
                    put_bool(out, "explicit_specialization", decl.explicit_specialization, false);
                    put_bool(out, "has_restrict", decl.has_restrict, false);
                    put_bool(out, "in_extern_c", decl.in_extern_c, false);
                    put_bool(out, "is_main", decl.is_main, false);
                    put_num(out, "group_uid", decl.group_uid, -1);
                    put_num(out, "field_index", decl.field_index, -1);
                    put_num(out, "field_count", decl.field_count, -1);
                    put_text(out, "target", decl.target);
                    put_bool(out, "in_instantiation", decl.in_instantiation, false);
                    put_bool(out, "array_size_literal", decl.array_size_literal, false);
                    put_bool(out, "is_mutated", decl.is_mutated, false);
                    put_bool(out, "is_first_decl", decl.is_first_decl, true);
                    put_bool(out, "virtual_written", decl.virtual_written, false);
                    put_bool(out, "template_specialization", decl.template_specialization, false);
                    put_bool(out, "external_linkage", decl.external_linkage, false);
                    put_bool(out, "internal_linkage", decl.internal_linkage, false);
                    put_bool(out, "first_decl_static", decl.first_decl_static, false);
                    put_bool(out, "odr_definition", decl.odr_definition, false);
                    put_bool(out, "paren_declarator", decl.paren_declarator, false);
                    put_bool(out, "is_explicit", decl.is_explicit, false);
                    put_bool(out, "is_deleted", decl.is_deleted, false);
                    put_bool(out, "is_defaulted", decl.is_defaulted, false);
                    put_num(out, "min_args", decl.min_args, -1);
                    put_num(out, "body_tokens", decl.body_tokens, -1);
                    put_pos(out, "def_begin", decl.def_begin);
                    put_pos(out, "body_end", decl.body_end);
                    put_bool(out, "array_param", decl.array_param, false);
                    put_pos(out, "static_array_pos", decl.static_array_pos);
                    put_bool(out, "copy_or_move", decl.copy_or_move, false);
                    put_num(out, "align_count", decl.align_count, 0);
                    put_pos(out, "second_align_pos", decl.second_align_pos);
                    put_pos(out, "zero_align_pos", decl.zero_align_pos);
                    put_pos(out, "pointer_pos", decl.pointer_pos);
                    put_text(out, "ref_qualifier", decl.ref_qualifier);
                    put_text(out, "returns_kind", decl.returns_kind);
                    put_bool(out, "is_referenced", decl.is_referenced, false);
                    put_bool(out, "maybe_unused", decl.maybe_unused, false);
                    put_bool(out, "named_in_body", decl.named_in_body, false);
                    put_num(out, "name_count", decl.name_count, -1);
                    put_bool(out, "special_local", decl.special_local, false);
                    put_bool(out, "abstract_public_copy", decl.abstract_public_copy, false);
                    put_bool(out, "template_ctor_no_copy", decl.template_ctor_no_copy, false);
                    put_bool(out, "template_assign_no_copy", decl.template_assign_no_copy, false);
                    put_bool(out, "may_throw", decl.may_throw, false);
                    put_bool(out, "pure_overrides_impl", decl.pure_overrides_impl, false);
                    put_text(out, "enum_value", decl.enum_value);
                    put_bool(out, "designated_array", decl.designated_array, false);
                    put_bool(out, "missing_base_init", decl.missing_base_init, false);
                    put_text(out, "link_name", decl.link_name);
                    put_text(out, "type_key", decl.type_key);
                    put_bool(out, "is_weak", decl.is_weak, false);
                    put_bool(out, "outside_use", decl.outside_use, false);
                    put_bool(out, "tentative", decl.tentative, false);
                    put_num(out, "flow_attrs", decl.flow_attrs, 0);
                    put_text(out, "template_state", decl.template_state);
                    put_text(out, "flow", decl.flow);
                    put_text(out, "cfg", decl.cfg);
                    put_text(out, "access", decl.access);
                    put_text(out, "virtuality", decl.virtuality);
                    put_text(out, "template_args", decl.template_args);
                    put_text(out, "shape", decl.shape);
                    put_pos(out, "default_arg_pos", decl.default_arg_pos);
                    put_pos(out, "type_pos", decl.type_pos);
                    put_pos(out, "restrict_pos", decl.restrict_pos);
                    put_pos(out, "declarator_pos", decl.declarator_pos);
                });
            }
        });
        out.attributeArray("nodes", [&] {
            for (const NodeRec &node : tables->nodes) {
                out.object([&] {
                    put_num(out, "uid", node.uid, -1);
                    put_text(out, "kind", node.kind);
                    put_text(out, "detail", node.detail);
                    put_src_pos(out, "pos", node.pos);
                    put_bool(out, "in_system_header", node.in_system_header, false);
                    put_bool(out, "from_macro", node.from_macro, false);
                    put_num(out, "parent_uid", node.parent_uid, -1);
                    put_num(out, "function_uid", node.function_uid, -1);
                    put_num(out, "ref_uid", node.ref_uid, -1);
                    put_num(out, "child_count", node.child_count, 0);
                    put_num(out, "type_uid", node.type_uid, -1);
                    put_bool(out, "is_dependent", node.is_dependent, false);
                    put_num(out, "label_count", node.label_count, -1);
                    put_num(out, "clause_count", node.clause_count, -1);
                    put_bool(out, "has_skipped_code", node.has_skipped_code, false);
                    put_text(out, "spelling", node.spelling);
                    put_text(out, "role", node.role);
                    put_text(out, "before", node.before);
                    put_num(out, "end_line", node.end_line, 0);
                    put_num(out, "end_column", node.end_column, 0);
                    put_bool(out, "macro_body", node.macro_body, false);
                    put_bool(out, "side_effect", node.side_effect, false);
                    put_bool(out, "errno_write", node.errno_write, false);
                    put_text(out, "shape", node.shape);
                    put_text(out, "call_args", node.call_args);
                });
            }
        });
        out.attributeArray("macros", [&] {
            for (const MacroRec &macro : tables->macros) {
                out.object([&] {
                    put_num(out, "uid", macro.uid, -1);
                    put_text(out, "kind", macro.kind);
                    put_text(out, "name", macro.name);
                    put_text(out, "body", macro.body);
                    put_pos(out, "pos", macro.pos);
                    put_pos(out, "name_pos", macro.name_pos);
                    put_bool(out, "function_like", macro.function_like, false);
                    put_bool(out, "variadic", macro.variadic, false);
                    put_num(out, "param_count", macro.param_count, 0);
                    put_num(out, "stringize_count", macro.stringize_count, 0);
                    put_num(out, "paste_count", macro.paste_count, 0);
                    put_pos(out, "first_operator", macro.first_operator);
                    put_pos(out, "second_operator", macro.second_operator);
                    put_pos(out, "stringize_paste", macro.stringize_paste);
                    put_pos(out, "splice_pos", macro.splice_pos);
                    put_text(out, "scope", macro.scope);
                    put_pos(out, "argument_pos", macro.argument_pos);
                    put_bool(out, "uses_call_site", macro.uses_call_site, false);
                    put_num(out, "line_count", macro.line_count, 1);
                    put_num(out, "defined_file_uid", macro.defined_file_uid, -1);
                });
            }
        });
    });
    stream << "\n";
}

}  // namespace

int main(int argc, char **argv) {
    if (argc < 3) {
        llvm::errs() << "usage: oculus-clang DIRECTORY FILE [-- ARGV... | --command LINE]\n";
        return 2;
    }
    std::string directory = argv[1];
    std::string file = argv[2];
    std::vector<std::string> command_argv;
    if (argc > 4 && std::string(argv[3]) == "--command") {
        command_argv = tokenize_command(argv[4]);
    } else if (argc > 3 && std::string(argv[3]) == "--") {
        for (int idx = 4; idx < argc; ++idx) command_argv.emplace_back(argv[idx]);
    }
    write_document(llvm::outs(), parse_unit(directory, file, command_argv));
    return 0;
}
