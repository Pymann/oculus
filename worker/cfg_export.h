// The control flow graph of one function for the flow analyses of Oculus
// (doc/ir.md section 6): Clang builds it, this file only writes it down.  The
// analyses themselves run on the AIML side (src/flow).  Included by unit_tables.h;
// one text per function definition, one line per record, fields separated by ';':
//
//   C;blocks;entry;exit;scoped   the graph: number of blocks and the two end blocks;
//                                scoped: the blocks that hold only the ends of
//                                lifetimes (the builder adds them for L lines)
//   V;index;decl;kind;type;pos   a local variable or parameter the events name:
//                                its index in this function (0, 1, ...), its
//                                declaration (uid in the unit's table), p
//                                (parameter), l (local) or a (a field behind
//                                that pointer variable), and its type: p a
//                                pointer, i an integer, f another scalar; pos
//                                the position of a parameter of this function
//                                (0, 1, ...), else -1
//   X;key;purity;var,...;op;left;right
//                                an expression some block branches on: purity 1
//                                when it reads only the listed variables, 2 when
//                                it also reads other memory.  When it compares
//                                two variables: op 1 <, 2 <=, 3 >, 4 >=, 5 ==,
//                                6 != and the two variables; op 7 (==) and 8
//                                (!=): the pointer variable `left` against
//                                something that is not a variable; else op 0
//   B;id;succ,succ,...           a block and the blocks control may go to next;
//                                the events that follow belong to it, in the
//                                order they are evaluated
//   D;var;line;col;class;arg     the variable gets a value (initialiser,
//                                assignment, ++ and --).  class 0: any value,
//                                1: the integer constant `arg` (a null pointer
//                                is 0), 2: the result of a call to declaration
//                                `arg` (-1 unknown), 3: the value of variable
//                                `arg`, 4: an address, never null, 5: a pointer
//                                that is null in some cases (a dynamic_cast, a
//                                conditional with a null arm), 6: none (a
//                                declaration without an initialiser), 7: the
//                                address of a named object or a string literal,
//                                8: the pointer moved (++, --, +=, -=)
//                                9: the result of a new expression that
//                                allocates and does not return null,
//                                10: the address of the local object `arg`
//                                (a key of the L lines) of this function
//   U;var;line;col               its value is read
//   A;var;line;col               it escapes: its address is taken, it is bound
//                                to a reference or captured by reference
//   R;var;line;col;vline;vcol    the pointer is dereferenced (`*`, `->`, `[]`);
//                                vline, vcol: where the variable is named
//   F;var;line;col               the pointer is the operand of delete
//   E;var;line;col               the value of the pointer goes somewhere the
//                                events do not follow: stored in an object,
//                                part of a computation, an operand of a
//                                constructor
//   Q;var;line;col               the function returns here (a return statement,
//                                or the closing brace when control runs off the
//                                end); `var` is the variable it returns, -1 for
//                                anything else; then class and arg of the
//                                returned value as in a D line
//   O;-1;line;col;class;callee   what the statement does to errno: 1 sets it to
//                                zero, 2 writes another value, 3 a library call
//                                that sets it, 4 a library call that keeps it,
//                                5 another library call, 6 a call of the project
//                                or through a pointer (callee: its declaration
//                                or -1), 7 reads it, 8 tests it
//   M;var;line;col;line;col      as R, where the dereference is the left side of a
//                                plain assignment: the object is written, not read
//   N;var;line;col;callee;index  the address of the variable is an argument of a call
//   K;var;line;col;form;other    a signed operation of int width with the variable
//                                as an operand: form 1 +, 2 -, 3 *, 4 unary -
//                                (also +=, -=, *=); plus 8 when the variable is
//                                the right operand, plus 16 when `other` is a
//                                variable, else it is the constant other operand
//   I;var;line;col;size          the variable indexes an array of `size` elements
//   Y;arr;line;col;index;what    a store into the local char array `arr`: at
//                                `index` (-1 unknown) a null (what % 4 == 0), not
//                                a null (1) or anything (2); index -2: strncpy may
//                                leave it without a terminator, -3: it gets one,
//                                -4: every element is set and none is null;
//                                what / 4 is the size of the array
//   a;ptr;line;col;text          the pointer gets memory of strlen(text) bytes
//                                from malloc (no room for the null)
//   c;ptr;line;col;text          a call copies the string `text` with its null to
//                                where the pointer points (strcpy, memcpy of
//                                strlen(text) + 1)
//   k;index;line;col;callee;value  argument `index` of a call of `callee` (a
//                                function of the unit) is the integer constant
//                                `value`
//   J;arr;line;col               the call reads the char array as a string
//   L;-1;line;col;key            the lifetime of the local object `key` ends here
//                                (its block is left); only objects whose address
//                                the function takes have a key (0, 1, ...)
//   Z;-1;line;col;callee         the right operand of an integer division or
//                                remainder is the result of a call of `callee`
//   S;-1;line;col;width;callee   the same for the right operand of a shift
//   Z;var;line;col               the variable is the right operand of an integer
//                                `/`, `%`, `/=` or `%=`
//   S;var;line;col;width         the variable is the right operand of a shift
//                                whose promoted left operand has `width` bits
// A callee is named by its definition when the unit has one.
//   P;var;line;col;callee;arg    the variable is argument `arg` (0, 1, ...) of a
//                                call to declaration `callee` (-1 unknown)
//   H;project;line;col;callee    memory may change here: a store that is not a D
//                                (project 0), a call to a function of a system
//                                header (0) or to any other function (1);
//                                callee: the called declaration, -1 if none
//   T;true;false;form;ref;value;line;col
//                                the block ends in a branch on a condition (written at line, col): the
//                                successor when it holds and when it does not
//                                (-1: dead).  form 1: variable `ref` is not
//                                zero; 2: it equals `value`; 3: it is less than
//                                `value`; 4: it is greater; 5: the expression
//                                with key `ref` holds; 6: any member of group
//                                `ref` holds (`a || b`); 7: all do (`a && b`)
//   G;group;form;ref;value;not   a member of a group: a condition of form 1 to 5
//                                (as in T), negated when `not` is 1.  Members
//                                nothing can be said about are left out.
//   W;var;block:value,...;other;line;col
//                                the block ends in a switch on the variable (written at line, col): the
//                                successor of each case constant, and the one
//                                for every other value (-1: none)
//
// The value of `c ? a : b` assigned to a variable is a D in the block of each
// arm, so the paths stay apart.
//
// Only variables of scalar type (numbers, enumerations, pointers) with automatic
// storage are named; a compound assignment and ++ or -- are a U followed by a D.
// A scalar field `var.field` of an automatic struct or class variable is named
// like a variable of its own (a V line with the declaration of `var`) when the
// function uses the record only field by field (see below for `var->field`): a record that is named as a
// whole anywhere (copied, assigned, passed, its address taken, a member
// function called) has no fields here.  Its declaration gives every field it
// uses a D: class 6 without an initialiser, the values of a brace list, class
// 0 after any other initialiser.
// A scalar field `var->field` behind a pointer variable is named too (V kind a)
// in a function that names at most 16 such fields.  What is known of it ends
// with a D of class 0: for every such field at a store through memory and at a
// call into the project or to an unknown function, for the fields behind a
// pointer when the pointer gets a value or is given to a library function, and
// for the same field behind other pointers when one of them is stored to.
// Edges that Clang proves dead (`if (0)`) are left out.
// Code of an unevaluated
// operand (sizeof) and the body of a lambda are not part of the graph; the lambda's
// call operator has a graph of its own.  A negated condition (`!p`, `p == NULL`)
// is written as the plain one with the two successors swapped.

#pragma once

class CfgExport {
    // What the events name: a variable, or one scalar field of a record variable
    // (`field` set).
    struct Slot {
        const VarDecl *var = nullptr;
        const FieldDecl *field = nullptr;
        // the field is behind the pointer `var` (`var->field`)
        bool arrow = false;
        QualType type;
        QualType getType() const { return type; }
    };

public:
    explicit CfgExport(ASTContext &context) : context_(context), sm_(context.getSourceManager()) {}

    // How statements are classified for errno (O lines); unset: no O lines.
    void set_errno(std::function<int(const Stmt *)> classify) { errno_of_ = std::move(classify); }

    template <typename DeclUid>
    std::string function_cfg(const FunctionDecl *fn, DeclUid decl_uid) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr || fn->isDependentContext()) return "";
        if (fn->isImplicit() || fn->isDefaulted() || fn->isDeleted() || fn->isInvalidDecl()) return "";
        // a unit that does not compile has no reliable graph (and the builder asserts on broken records)
        if (context_.getDiagnostics().hasUncompilableErrorOccurred()) return "";
        SourceLocation where = sm_.getSpellingLoc(fn->getLocation());
        if (where.isInvalid() || sm_.isInSystemHeader(where) || sm_.isInSystemHeader(sm_.getExpansionLoc(fn->getLocation()))) return "";
        // the ends of lifetimes only where a pointer variable takes the address of
        // a local object: elsewhere the graph stays as it was
        lifetimes_.clear();
        find_lifetimes(fn->getBody());
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.AddLifetime = !lifetimes_.empty();
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return "";
        reads_.clear();
        targets_.clear();
        slots_.clear();
        whole_.clear();
        used_.clear();
        arrows_.clear();
        resetting_ = false;
        vars_.clear();
        order_.clear();
        keys_.clear();
        conditions_.clear();
        classify(fn->getBody());
        changed_.clear();
        find_changed(fn->getBody());
        elements_.clear();
        arms_.clear();
        groups_ = 0;
        split_.clear();
        for (const CFGBlock *block : *cfg) {
            if (block == nullptr) continue;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) elements_.insert(item->getStmt());
            }
        }
        split_conditionals(fn->getBody());
        decl_uid_ = [&decl_uid](const NamedDecl *named) { return decl_uid(named); };
        std::string blocks;
        int scoped = 0;
        for (const CFGBlock *block : *cfg) {
            if (block == nullptr) continue;
            bool ends_only = !block->empty();
            for (const CFGElement &element : *block) {
                if (!element.getAs<CFGLifetimeEnds>()) ends_only = false;
            }
            if (ends_only) scoped++;
            blocks += "B;" + std::to_string(block->getBlockID()) + ";";
            bool first = true;
            for (const CFGBlock::AdjacentBlock &next : block->succs()) {
                const CFGBlock *to = next.getReachableBlock();
                if (to == nullptr) continue;
                if (!first) blocks += ",";
                blocks += std::to_string(to->getBlockID());
                first = false;
            }
            blocks += "\n";
            const Stmt *last = nullptr;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGLifetimeEnds> end = element.getAs<CFGLifetimeEnds>()) {
                    lifetime_end(*end, blocks);
                    continue;
                }
                std::optional<CFGStmt> item = element.getAs<CFGStmt>();
                if (!item) continue;
                events(item->getStmt(), blocks);
                last = item->getStmt();
            }
            // control runs off the end of the body: a return at the closing brace
            if (block != &cfg->getEntry() && !block->hasNoReturnElement() && block->getTerminatorStmt() == nullptr &&
                (last == nullptr || !isa<ReturnStmt>(last)) && (last == nullptr || !isa<CXXThrowExpr>(last))) {
                for (const CFGBlock::AdjacentBlock &next : block->succs()) {
                    if (next.getReachableBlock() == &cfg->getExit()) {
                        blocks += "Q;-1;" + place(fn->getBody()->getEndLoc()) + "\n";
                        break;
                    }
                }
            }
            branch(block, blocks);
        }
        std::string text = "C;" + std::to_string(cfg->getNumBlockIDs()) + ";" + std::to_string(cfg->getEntry().getBlockID()) + ";" +
                           std::to_string(cfg->getExit().getBlockID()) + ";" + std::to_string(scoped) + "\n";
        for (const Slot *slot : order_) {
            QualType type = slot->type;
            const auto *param = dyn_cast<ParmVarDecl>(slot->var);
            // a field is not the parameter itself: it has no position
            bool whole = param != nullptr && slot->field == nullptr && param->getDeclContext() == fn;
            text += "V;" + std::to_string(vars_[slot]) + ";" + std::to_string(decl_uid(slot->var)) + (slot->arrow ? ";a;" : param != nullptr ? ";p;" : ";l;") +
                    (type->isAnyPointerType() ? "p" : type->isIntegralOrEnumerationType() ? "i" : "f") + ";" +
                    std::to_string(whole ? static_cast<int>(param->getFunctionScopeIndex()) : -1) + "\n";
        }
        decl_uid_ = nullptr;
        return text + conditions_ + blocks;
    }

private:
    // A variable the events name: scalar, automatic, of this function or a block
    // inside it.
    const Slot *tracked(const Expr *expr) const {
        if (expr == nullptr) return nullptr;
        const Expr *plain = expr->IgnoreParens();
        if (const auto *member = dyn_cast<MemberExpr>(plain)) {
            if (member->isArrow()) return tracked_arrow(member);
            return tracked_field(record_var(member), dyn_cast<FieldDecl>(member->getMemberDecl()));
        }
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        if (ref == nullptr || ref->refersToEnclosingVariableOrCapture()) return nullptr;
        return tracked_var(dyn_cast<VarDecl>(ref->getDecl()));
    }

    static bool scalar(QualType type) {
        return !type.isNull() && !type->isDependentType() && !type->isReferenceType() && type->isScalarType() && !type.isVolatileQualified();
    }

    const Slot *slot_of(const VarDecl *var, const FieldDecl *field, QualType type) const {
        Slot &slot = slots_[{var, field}];
        slot.var = var;
        slot.field = field;
        slot.type = type;
        return &slot;
    }

    const Slot *tracked_var(const VarDecl *var) const {
        if (var == nullptr || !var->hasLocalStorage() || var->isInvalidDecl() || !scalar(var->getType())) return nullptr;
        return slot_of(var, nullptr, var->getType());
    }

    // The record variable of `var.field`: automatic, a struct or class by value.
    const VarDecl *record_var(const MemberExpr *member) const {
        if (member == nullptr || member->isArrow() || !isa<FieldDecl>(member->getMemberDecl())) return nullptr;
        const auto *ref = dyn_cast<DeclRefExpr>(member->getBase()->IgnoreParens());
        if (ref == nullptr || ref->refersToEnclosingVariableOrCapture()) return nullptr;
        const auto *var = dyn_cast<VarDecl>(ref->getDecl());
        if (var == nullptr || !var->hasLocalStorage() || var->isInvalidDecl()) return nullptr;
        QualType type = var->getType();
        if (type.isNull() || type->isDependentType() || type.isVolatileQualified() || !type->isRecordType() || type->isUnionType()) return nullptr;
        return var;
    }

    // The pointer variable of `var->field`: a tracked pointer to a struct or class.
    const VarDecl *arrow_var(const MemberExpr *member) const {
        if (member == nullptr || !member->isArrow()) return nullptr;
        const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
        if (field == nullptr || field->isBitField() || !scalar(field->getType())) return nullptr;
        const auto *ref = dyn_cast<DeclRefExpr>(member->getBase()->IgnoreParenImpCasts());
        if (ref == nullptr || ref->refersToEnclosingVariableOrCapture()) return nullptr;
        const auto *var = dyn_cast<VarDecl>(ref->getDecl());
        if (var == nullptr || !var->hasLocalStorage() || var->isInvalidDecl() || !scalar(var->getType()) || !var->getType()->isPointerType()) return nullptr;
        QualType pointee = var->getType()->getPointeeType();
        if (pointee.isNull() || pointee->isDependentType() || pointee.isVolatileQualified() || !pointee->isRecordType() || pointee->isUnionType()) return nullptr;
        return var;
    }

    // A scalar field behind a pointer variable, in a function that names few
    // enough of them (arrows_ is empty otherwise).
    const Slot *tracked_arrow(const MemberExpr *member) const {
        const VarDecl *var = arrow_var(member);
        if (var == nullptr) return nullptr;
        const auto *field = cast<FieldDecl>(member->getMemberDecl());
        if (arrows_.count({var, field}) == 0) return nullptr;
        Slot &slot = slots_[{var, field}];
        slot.var = var;
        slot.field = field;
        slot.arrow = true;
        slot.type = field->getType();
        return &slot;
    }

    // What is known of fields behind pointers ends here: of the fields behind
    // `base` (null: every pointer), of field `field` behind other pointers than
    // `keep` when `field` is set.
    void forget_arrows(std::string &text, SourceLocation loc, const VarDecl *base, const FieldDecl *field = nullptr, const Slot *keep = nullptr) {
        if (arrows_.empty() || resetting_) return;
        resetting_ = true;
        for (const auto &one : arrows_) {
            if (base != nullptr && one.first != base) continue;
            if (field != nullptr && one.second != field) continue;
            Slot &slot = slots_[one];
            slot.var = one.first;
            slot.field = one.second;
            slot.arrow = true;
            slot.type = one.second->getType();
            if (&slot != keep) event(text, 'D', &slot, loc, ";0;0");
        }
        resetting_ = false;
    }

    // A scalar field of a record variable that is only ever used field by field
    // in this function: nothing else can change it.
    const Slot *tracked_field(const VarDecl *var, const FieldDecl *field) const {
        if (var == nullptr || field == nullptr || whole_.count(var) > 0 || field->isBitField() || !scalar(field->getType())) return nullptr;
        return slot_of(var, field, field->getType());
    }

    // The pointer variable an expression reads directly (`p` of `*p`, `p->x`, `p[i]`).
    const Slot *pointer_read(const Expr *expr) const {
        const Slot *var = tracked(expr != nullptr ? expr->IgnoreParenImpCasts() : nullptr);
        return var != nullptr && var->getType()->isAnyPointerType() ? var : nullptr;
    }

    // Which references are plain reads (under an lvalue-to-rvalue conversion) and
    // which are the target of an assignment, ++ or --; every other reference lets
    // the variable escape.
    static const Expr *named(const Expr *expr) {
        const Expr *plain = expr->IgnoreParens();
        return isa<DeclRefExpr>(plain) || isa<MemberExpr>(plain) ? plain : nullptr;
    }

    void classify(const Stmt *root) {
        std::vector<const Stmt *> work{root};
        std::set<const DeclRefExpr *> bases;
        std::vector<const DeclRefExpr *> records;
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *convert = dyn_cast<ImplicitCastExpr>(stmt)) {
                if (convert->getCastKind() == CK_LValueToRValue) {
                    if (const Expr *ref = named(convert->getSubExpr())) reads_.insert(ref);
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) {
                    if (const Expr *ref = named(binary->getLHS())) targets_.insert(ref);
                }
            } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) {
                    if (const Expr *ref = named(unary->getSubExpr())) targets_.insert(ref);
                }
            } else if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
                if (const VarDecl *var = record_var(member)) {
                    bases.insert(cast<DeclRefExpr>(member->getBase()->IgnoreParens()));
                    used_.insert({var, cast<FieldDecl>(member->getMemberDecl())});
                } else if (const VarDecl *pointer = arrow_var(member)) {
                    arrows_.insert({pointer, cast<FieldDecl>(member->getMemberDecl())});
                }
            } else if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
                if (!ref->getType().isNull() && ref->getType()->isRecordType()) records.push_back(ref);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        // a function that names many fields behind pointers follows none of them
        if (arrows_.size() > 16) arrows_.clear();
        // a record variable named as a whole anywhere is not followed field by field
        for (const DeclRefExpr *ref : records) {
            if (bases.count(ref) > 0) continue;
            if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) whole_.insert(var);
        }
    }

    // The fields of a record variable at its declaration: unset without an
    // initialiser, the values of a brace list, anything after another initialiser.
    void record_fields(std::string &text, const VarDecl *var) {
        if (var == nullptr || !var->hasLocalStorage() || var->isInvalidDecl() || isa<ParmVarDecl>(var) || whole_.count(var) > 0) return;
        QualType type = var->getType();
        if (type.isNull() || type->isDependentType() || type.isVolatileQualified() || !type->isRecordType() || type->isUnionType()) return;
        const RecordDecl *record = type->getAsRecordDecl();
        if (record == nullptr || record->getDefinition() == nullptr) return;
        record = record->getDefinition();
        const auto *cxx = dyn_cast<CXXRecordDecl>(record);
        const Expr *init = var->getInit();
        const auto *list = init != nullptr ? dyn_cast<InitListExpr>(init->IgnoreParenImpCasts()) : nullptr;
        if (list != nullptr && (cxx != nullptr && cxx->getNumBases() > 0)) list = nullptr;
        bool unset = init == nullptr;
        if (const auto *built = init != nullptr ? dyn_cast<CXXConstructExpr>(init) : nullptr) {
            unset = built->getNumArgs() == 0 && built->getConstructor()->isTrivial() && !built->requiresZeroInitialization();
        }
        unsigned index = 0;
        for (const FieldDecl *field : record->fields()) {
            unsigned at = index++;
            if (used_.count({var, field}) == 0) continue;
            const Slot *slot = tracked_field(var, field);
            if (slot == nullptr) continue;
            if (unset && !field->hasInClassInitializer()) {
                event(text, 'D', slot, var->getLocation(), ";6;0");
            } else if (list != nullptr && at < list->getNumInits()) {
                const Expr *value = list->getInit(at);
                if (isa<ImplicitValueInitExpr>(value)) event(text, 'D', slot, var->getLocation(), ";1;0");
                else define(text, slot, var->getLocation(), value);
            } else {
                event(text, 'D', slot, var->getLocation(), ";0;0");
            }
        }
    }

    // `var = c ? a : b` and `T var = c ? a : b` where both arms are elements of
    // the graph: the arms become the definitions (arms_).
    void split_conditionals(const Stmt *root) {
        std::vector<const Stmt *> work{root};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            const Slot *var = nullptr;
            const Expr *value = nullptr;
            SourceLocation loc;
            if (const auto *decls = dyn_cast<DeclStmt>(stmt)) {
                if (decls->isSingleDecl()) {
                    var = tracked_var(dyn_cast<VarDecl>(decls->getSingleDecl()));
                    if (var != nullptr) {
                        value = var->var->getInit();
                        loc = var->var->getLocation();
                    }
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt); binary != nullptr && binary->getOpcode() == BO_Assign) {
                var = tracked(binary->getLHS());
                value = binary->getRHS();
                loc = binary->getOperatorLoc();
            }
            if (var != nullptr && value != nullptr) {
                if (const auto *choice = dyn_cast<ConditionalOperator>(value->IgnoreParenImpCasts())) {
                    const Stmt *first = choice->getTrueExpr()->IgnoreParens();
                    const Stmt *second = choice->getFalseExpr()->IgnoreParens();
                    if (first != second && elements_.count(first) > 0 && elements_.count(second) > 0 && arms_.count(first) == 0 &&
                        arms_.count(second) == 0) {
                        arms_[first] = {var, loc};
                        arms_[second] = {var, loc};
                        split_.insert(stmt);
                    }
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
    }

    int index_of(const Slot *var) {
        auto known = vars_.find(var);
        if (known != vars_.end()) return known->second;
        int index = static_cast<int>(vars_.size());
        vars_[var] = index;
        order_.push_back(var);
        return index;
    }

    std::string place(SourceLocation loc) const {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid()) return "0;0";
        return std::to_string(sm_.getExpansionLineNumber(at)) + ";" + std::to_string(sm_.getExpansionColumnNumber(at));
    }

    void event(std::string &text, char kind, const Slot *var, SourceLocation loc, const std::string &more = "") {
        text += kind;
        text += ";" + std::to_string(index_of(var)) + ";" + place(loc) + more + "\n";
        if (kind != 'D') return;
        // the pointer has another value: its fields are other fields; a store to
        // a field may be a store to the same field behind another pointer
        if (var->field == nullptr) forget_arrows(text, loc, var->var);
        else if (var->arrow) forget_arrows(text, loc, nullptr, var->field, var);
    }

    void havoc(std::string &text, bool project, SourceLocation loc, int callee = -1) {
        text += project ? "H;1;" : "H;0;";
        text += place(loc) + ";" + std::to_string(callee) + "\n";
        // a store through memory, a call into the project or to an unknown function
        if (project || callee < 0) forget_arrows(text, loc, nullptr);
    }

    // An integer constant that fits 32 bits; a null pointer constant is 0.
    bool constant(const Expr *expr, long long &value) const {
        if (expr == nullptr || expr->isValueDependent() || expr->getType().isNull()) return false;
        const Expr *plain = expr->IgnoreParenCasts();
        if (plain->isNullPointerConstant(context_, Expr::NPC_ValueDependentIsNotNull) != Expr::NPCK_NotNull) {
            value = 0;
            return true;
        }
        if (!plain->getType()->isIntegralOrEnumerationType()) return false;
        Expr::EvalResult result;
        if (!plain->EvaluateAsInt(result, context_, Expr::SE_NoSideEffects) || !result.Val.isInt()) return false;
        llvm::APSInt number = result.Val.getInt();
        if (!number.isRepresentableByInt64()) return false;
        value = number.getExtValue();
        return value > -2000000000LL && value < 2000000000LL;
    }

    static bool address(const Expr *plain) {
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) return unary->getOpcode() == UO_AddrOf;
        if (isa<StringLiteral>(plain) || isa<CXXThisExpr>(plain)) return true;
        if (const auto *fresh = dyn_cast<CXXNewExpr>(plain)) return !fresh->shouldNullCheckAllocation();
        return plain->getType()->isArrayType() || plain->getType()->isFunctionType();
    }

    // The address of a named object or of a string literal: `&var`, `&var.field`,
    // an array variable or array member of a variable, "text".  Nothing an
    // allocation function returned.
    static bool fixed_object(const Expr *plain) {
        return isa<StringLiteral>(plain) || named_object(plain) != nullptr;
    }

    // The variable whose address `plain` is: `&var`, `&var.field`, an array
    // variable or array member of a variable; nullptr for anything else.
    static const VarDecl *named_object(const Expr *plain) {
        const Expr *object = nullptr;
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_AddrOf) object = unary->getSubExpr()->IgnoreParens();
        } else if (plain->getType()->isArrayType()) {
            object = plain;
        }
        while (object != nullptr) {
            if (const auto *member = dyn_cast<MemberExpr>(object)) {
                if (member->isArrow() || !isa<FieldDecl>(member->getMemberDecl())) return nullptr;
                object = member->getBase()->IgnoreParens();
            } else if (const auto *ref = dyn_cast<DeclRefExpr>(object)) {
                const auto *var = dyn_cast<VarDecl>(ref->getDecl());
                return var != nullptr && !var->getType()->isReferenceType() ? var : nullptr;
            } else {
                return nullptr;
            }
        }
        return nullptr;
    }

    // The key of an automatic object of a block whose address `plain` is, -1 for
    // anything else.
    int local_key(const Expr *plain) const {
        const VarDecl *var = named_object(plain);
        auto found = var != nullptr ? lifetimes_.find(var) : lifetimes_.end();
        return found != lifetimes_.end() ? found->second : -1;
    }

    // The automatic objects (not parameters) whose address a pointer variable
    // takes get a key: `p = &var`, `p = &var.field`, `p = array` and the same in
    // an initialiser.
    void find_lifetimes(const Stmt *body) {
        std::vector<const Stmt *> work{body};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *store = dyn_cast<BinaryOperator>(stmt); store != nullptr && store->getOpcode() == BO_Assign) key_local(store->getRHS());
            if (const auto *decls = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *one : decls->decls()) {
                    const auto *local = dyn_cast<VarDecl>(one);
                    if (local != nullptr && local->getType()->isAnyPointerType()) key_local(local->getInit());
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
    }

    // A key for the automatic object whose address `value` is.
    void key_local(const Expr *value) {
        if (value == nullptr || !value->getType()->isAnyPointerType()) return;
        const VarDecl *var = named_object(value->IgnoreParenCasts());
        if (var == nullptr || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || lifetimes_.count(var) != 0) return;
        int key = static_cast<int>(lifetimes_.size());
        lifetimes_[var] = key;
    }

    // An L line where the lifetime of a keyed object ends.
    void lifetime_end(const CFGLifetimeEnds &end, std::string &text) const {
        auto found = lifetimes_.find(end.getVarDecl());
        if (found == lifetimes_.end()) return;
        const Stmt *trigger = end.getTriggerStmt();
        SourceLocation loc = end.getVarDecl()->getLocation();
        if (const auto *block = dyn_cast_or_null<CompoundStmt>(trigger)) {
            loc = block->getRBracLoc();
        } else if (trigger != nullptr) {
            loc = trigger->getBeginLoc();
        }
        text += "L;-1;" + place(loc) + ";" + std::to_string(found->second) + ";0\n";
    }

    // A pointer expression that is null in some cases by itself: a dynamic_cast
    // to a pointer, a conditional with a null arm.
    bool sometimes_null(const Expr *shown) const {
        if (shown->isValueDependent() || shown->isTypeDependent() || !shown->getType()->isAnyPointerType()) return false;
        if (isa<CXXDynamicCastExpr>(shown)) return true;
        if (const auto *choice = dyn_cast<ConditionalOperator>(shown)) {
            long long number = 0;
            return (constant(choice->getTrueExpr(), number) && number == 0) || (constant(choice->getFalseExpr(), number) && number == 0);
        }
        return false;
    }

    // The declaration a call names, as the events write it: the definition when
    // the unit has one (its graph gives the summary), -1 for an unknown callee.
    int callee_of(const CallExpr *call) {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || !decl_uid_) return -1;
        if (const FunctionDecl *defined = callee->getDefinition()) callee = defined;
        return decl_uid_(callee);
    }

    // A local char array whose terminator the events follow (Y and J lines);
    // its size, 0 for any other variable.
    uint64_t string_size(const VarDecl *var) const {
        if (var == nullptr || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || var->isInvalidDecl() || var->getType().isVolatileQualified()) return 0;
        const ConstantArrayType *array = context_.getAsConstantArrayType(var->getType());
        if (array == nullptr || !array->getElementType()->isCharType()) return 0;
        uint64_t size = array->getSize().getZExtValue();
        return size <= 1000000 ? size : 0;
    }

    // The first null of the initialiser of a string array when every element
    // from there on is null (the padding), -1 without a null, -2 unknown.
    long long first_null(const VarDecl *var, uint64_t size) const {
        const Expr *init = var->getInit();
        if (init == nullptr) return -2;
        init = init->IgnoreParenImpCasts();
        if (const auto *list = dyn_cast<InitListExpr>(init); list != nullptr && list->getNumInits() == 1 && isa<StringLiteral>(list->getInit(0)->IgnoreParenImpCasts())) {
            init = list->getInit(0)->IgnoreParenImpCasts();
        }
        if (const auto *literal = dyn_cast<StringLiteral>(init)) {
            if (literal->getCharByteWidth() != 1) return -2;
            llvm::StringRef bytes = literal->getString();
            if (bytes.find('\0') != llvm::StringRef::npos) return -2;
            return bytes.size() < size ? static_cast<long long>(bytes.size()) : -1;
        }
        const auto *list = dyn_cast<InitListExpr>(init);
        if (list == nullptr) return -2;
        for (unsigned index = 0; index < list->getNumInits(); ++index) {
            long long value = 0;
            if (!constant(list->getInit(index), value) || value == 0) return -2;
        }
        return list->getNumInits() < size ? static_cast<long long>(list->getNumInits()) : -1;
    }

    // The library function a call names, "" for another call.
    std::string library_name(const CallExpr *call) const {
        const FunctionDecl *callee = call->getDirectCallee();
        if (callee == nullptr || !callee->getDeclName().isIdentifier()) return "";
        SourceLocation where = callee->getCanonicalDecl()->getLocation();
        if (!sm_.isInSystemHeader(where) && callee->getBuiltinID() == 0) return "";
        return callee->getName().str();
    }

    // The arguments a printf-like format reads as strings without a precision.
    static std::set<unsigned> format_strings(const CallExpr *call, unsigned format) {
        std::set<unsigned> strings;
        if (format >= call->getNumArgs()) return strings;
        const auto *literal = dyn_cast<StringLiteral>(call->getArg(format)->IgnoreParenImpCasts());
        if (literal == nullptr || literal->getCharByteWidth() != 1) return strings;
        llvm::StringRef text = literal->getString();
        unsigned arg = format + 1;
        for (size_t pos = 0; pos < text.size(); ++pos) {
            if (text[pos] != '%') continue;
            ++pos;
            if (pos < text.size() && text[pos] == '%') continue;
            while (pos < text.size() && llvm::StringRef("-+ #0'").contains(text[pos])) ++pos;
            if (pos < text.size() && text[pos] == '*') { ++arg; ++pos; }
            while (pos < text.size() && isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
            bool precision = false;
            if (pos < text.size() && text[pos] == '.') {
                precision = true;
                ++pos;
                if (pos < text.size() && text[pos] == '*') { ++arg; ++pos; }
                while (pos < text.size() && isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
            }
            while (pos < text.size() && llvm::StringRef("hlLqjzt").contains(text[pos])) ++pos;
            if (pos >= text.size()) break;
            if (text[pos] == 's' && !precision) strings.insert(arg);
            ++arg;
        }
        return strings;
    }

    // What a call does with string array argument `index` (`size` elements):
    // 'J' it reads it as a string; a store code for a Y line (-2 strncpy may
    // leave it without a terminator, -3 it gets one, -4 every element is filled
    // and none is null, -1 anything); 'A' unknown.
    int string_call(const CallExpr *call, unsigned index, uint64_t size) const {
        std::string name = library_name(call);
        static const std::set<std::string> readers = {"strlen", "strchr", "strrchr", "strdup", "puts", "atoi", "atol", "atoll", "atof",
                                                      "strtol", "strtoul", "strtoll", "strtoull", "strtod", "strtof", "strtold", "fputs"};
        static const std::set<std::string> second = {"strcpy", "strcat", "stpcpy"};
        static const std::set<std::string> both = {"strcmp", "strstr", "strspn", "strcspn", "strpbrk", "strcoll"};
        static const std::map<std::string, unsigned> formats = {{"printf", 0}, {"fprintf", 1}, {"sprintf", 1}, {"snprintf", 2}, {"dprintf", 1}};
        static const std::set<std::string> terminating = {"strcpy", "strcat", "stpcpy", "sprintf", "snprintf", "fgets", "strncat", "vsnprintf", "vsprintf"};
        if (name.empty()) return 'A';
        if ((readers.count(name) > 0 && index == 0) || (second.count(name) > 0 && index == 1) || both.count(name) > 0) return 'J';
        auto format = formats.find(name);
        if (format != formats.end() && format_strings(call, format->second).count(index) > 0) return 'J';
        if (index == 0 && terminating.count(name) > 0) return -3;
        long long count = 0;
        bool known = call->getNumArgs() == 3 && constant(call->getArg(2), count);
        if (index == 0 && name == "strncpy") return known && count >= static_cast<long long>(size) ? -2 : -1;
        if (index == 0 && (name == "memcpy" || name == "memmove")) {
            const auto *literal = dyn_cast<StringLiteral>(call->getArg(1)->IgnoreParenImpCasts());
            if (!known || literal == nullptr || literal->getCharByteWidth() != 1) return -1;
            llvm::StringRef bytes = literal->getString();
            size_t zero = bytes.find('\0');
            if (zero == llvm::StringRef::npos) zero = bytes.size();
            if (static_cast<long long>(zero) < count) return -3;
            return count == static_cast<long long>(size) ? -4 : -1;
        }
        if (index == 0 && name == "memset") {
            long long fill = 0;
            if (!known || call->getNumArgs() != 3 || !constant(call->getArg(1), fill)) return -1;
            if (fill == 0) return count > 0 ? -3 : -1;
            return count == static_cast<long long>(size) ? -4 : -1;
        }
        static const std::set<std::string> bounded = {"memcmp", "memchr", "strncmp", "strnlen", "fwrite", "write", "send"};
        if (bounded.count(name) > 0) return 0;
        return 'A';
    }

    // The events of a string array: its initialiser (D, class 1: the first
    // null, -1 none), stores into it (Y), reads as a string (J), other uses (A).
    void string_events(const Stmt *stmt, std::string &text) {
        if (const auto *decls = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : decls->decls()) {
                const auto *var = dyn_cast<VarDecl>(one);
                uint64_t size = string_size(var);
                if (size == 0) continue;
                long long first = first_null(var, size);
                if (first == -2) continue;
                event(text, 'D', slot_of(var, nullptr, var->getType()), var->getLocation(), ";1;" + std::to_string(first));
            }
            return;
        }
        const auto *ref = dyn_cast<DeclRefExpr>(stmt);
        if (ref == nullptr || ref->refersToEnclosingVariableOrCapture()) return;
        const auto *var = dyn_cast<VarDecl>(ref->getDecl());
        uint64_t size = string_size(var);
        if (size == 0) return;
        const Slot *slot = slot_of(var, nullptr, var->getType());
        // the user of the array, past parentheses and the decay
        const Expr *self = ref;
        const Stmt *user = nullptr;
        for (int guard = 0; guard < 8; ++guard) {
            auto parents = context_.getParents(*self);
            if (parents.empty()) break;
            user = parents[0].get<Stmt>();
            const auto *decay = dyn_cast_or_null<ImplicitCastExpr>(user);
            if (!isa_and_nonnull<ParenExpr>(user) && (decay == nullptr || (decay->getCastKind() != CK_ArrayToPointerDecay && decay->getCastKind() != CK_NoOp && decay->getCastKind() != CK_BitCast))) break;
            self = cast<Expr>(user);
            user = nullptr;
        }
        std::string where = ";" + std::to_string(size);
        if (const auto *element = dyn_cast_or_null<ArraySubscriptExpr>(user); element != nullptr && element->getBase()->IgnoreParenImpCasts() == ref) {
            auto parents = context_.getParents(*element);
            const Stmt *above = parents.empty() ? nullptr : parents[0].get<Stmt>();
            const auto *store = dyn_cast_or_null<BinaryOperator>(above);
            bool plain_store = store != nullptr && store->getOpcode() == BO_Assign && store->getLHS() == element;
            bool other_store = (store != nullptr && store->isCompoundAssignmentOp() && store->getLHS() == element) ||
                               (isa_and_nonnull<UnaryOperator>(above) && cast<UnaryOperator>(above)->isIncrementDecrementOp());
            if (isa_and_nonnull<UnaryOperator>(above) && cast<UnaryOperator>(above)->getOpcode() == UO_AddrOf) {
                event(text, 'A', slot, ref->getBeginLoc());
                return;
            }
            if (!plain_store && !other_store) return;
            long long index = -1;
            if (!constant(element->getIdx(), index) || index < 0 || index >= static_cast<long long>(size)) index = -1;
            long long value = 0;
            int kind = 2;
            if (plain_store && constant(store->getRHS(), value)) kind = value == 0 ? 0 : 1;
            text += "Y;" + std::to_string(index_of(slot)) + ";" + place(element->getBeginLoc()) + ";" + std::to_string(index) + ";" + std::to_string(kind + 4 * static_cast<long long>(size)) + "\n";
            return;
        }
        if (const auto *call = dyn_cast_or_null<CallExpr>(user)) {
            for (unsigned index = 0; index < call->getNumArgs(); ++index) {
                if (call->getArg(index)->IgnoreParenImpCasts() != ref) continue;
                int what = string_call(call, index, size);
                if (what == 0) return;
                if (what == 'J') {
                    event(text, 'J', slot, ref->getBeginLoc());
                } else if (what == 'A') {
                    event(text, 'A', slot, ref->getBeginLoc());
                } else {
                    text += "Y;" + std::to_string(index_of(slot)) + ";" + place(ref->getBeginLoc()) + ";" + std::to_string(what) + ";" + std::to_string(2 + 4 * static_cast<long long>(size)) + "\n";
                }
                return;
            }
        }
        if (isa_and_nonnull<UnaryExprOrTypeTraitExpr>(user)) return;
        event(text, 'A', slot, ref->getBeginLoc());
    }

    // The string variable whose strlen `expr` is: `strlen(s)`, or a local
    // integer set once to that and never changed; nullptr for anything else.
    const Slot *strlen_of(const Expr *expr, int depth = 0) const {
        if (expr == nullptr || depth > 2) return nullptr;
        const Expr *plain = expr->IgnoreParenImpCasts();
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            if (call->getNumArgs() != 1 || library_name(call) != "strlen") return nullptr;
            return tracked(call->getArg(0)->IgnoreParenCasts());
        }
        const auto *ref = dyn_cast<DeclRefExpr>(plain);
        const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
        if (var == nullptr || !var->hasLocalStorage() || isa<ParmVarDecl>(var) || var->getInit() == nullptr || !var->getType()->isIntegerType()) return nullptr;
        if (changed_.count(var) > 0) return nullptr;
        return strlen_of(var->getInit(), depth + 1);
    }

    // The local variables a statement of the body assigns, increments or
    // takes the address of (strlen_of leaves them out).
    void find_changed(const Stmt *body) {
        std::vector<const Stmt *> work{body};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            const Expr *target = nullptr;
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt); binary != nullptr && binary->isAssignmentOp()) target = binary->getLHS();
            if (const auto *unary = dyn_cast<UnaryOperator>(stmt); unary != nullptr && (unary->isIncrementDecrementOp() || unary->getOpcode() == UO_AddrOf)) target = unary->getSubExpr();
            if (const auto *ref = target != nullptr ? dyn_cast<DeclRefExpr>(target->IgnoreParenImpCasts()) : nullptr) {
                if (const auto *var = dyn_cast<VarDecl>(ref->getDecl())) changed_.insert(var);
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
    }

    // An `a` line where a pointer variable gets memory of strlen(s) bytes from
    // malloc, a `c` line where a call copies the string s with its null into
    // what a pointer variable points to (strcpy, memcpy of strlen(s) + 1).
    void length_events(const Stmt *stmt, std::string &text) {
        const Expr *value = nullptr;
        const Slot *target = nullptr;
        if (const auto *decls = dyn_cast<DeclStmt>(stmt); decls != nullptr && decls->isSingleDecl()) {
            const auto *var = dyn_cast<VarDecl>(decls->getSingleDecl());
            if (var != nullptr && var->getType()->isAnyPointerType()) {
                target = tracked_var(var);
                value = var->getInit();
            }
        } else if (const auto *store = dyn_cast<BinaryOperator>(stmt); store != nullptr && store->getOpcode() == BO_Assign) {
            target = tracked(store->getLHS());
            value = store->getRHS();
        }
        if (target != nullptr && value != nullptr) {
            const auto *call = dyn_cast<CallExpr>(value->IgnoreParenCasts());
            const Slot *text_var = call != nullptr && call->getNumArgs() == 1 && library_name(call) == "malloc" ? strlen_of(call->getArg(0)) : nullptr;
            if (text_var != nullptr) text += "a;" + std::to_string(index_of(target)) + ";" + place(stmt->getBeginLoc()) + ";" + std::to_string(index_of(text_var)) + ";0\n";
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr || call->getNumArgs() < 2) return;
        std::string name = library_name(call);
        const Slot *dest = tracked(call->getArg(0)->IgnoreParenCasts());
        const Slot *source = tracked(call->getArg(1)->IgnoreParenCasts());
        if (dest == nullptr || source == nullptr) return;
        bool whole = name == "strcpy" && call->getNumArgs() == 2;
        if ((name == "memcpy" || name == "memmove") && call->getNumArgs() == 3) {
            const auto *sum = dyn_cast<BinaryOperator>(call->getArg(2)->IgnoreParenImpCasts());
            long long one = 0;
            whole = sum != nullptr && sum->getOpcode() == BO_Add && constant(sum->getRHS(), one) && one == 1 && strlen_of(sum->getLHS()) == source;
        }
        if (whole) text += "c;" + std::to_string(index_of(dest)) + ";" + place(call->getArg(0)->getBeginLoc()) + ";" + std::to_string(index_of(source)) + ";0\n";
    }

    // An integer constant of the range of a 32-bit int (constant() keeps a margin).
    bool int_constant(const Expr *expr, long long &value) const {
        if (expr == nullptr || expr->isValueDependent() || expr->getType().isNull()) return false;
        const Expr *plain = expr->IgnoreParenCasts();
        if (!plain->getType()->isIntegralOrEnumerationType()) return false;
        Expr::EvalResult result;
        if (!plain->EvaluateAsInt(result, context_, Expr::SE_NoSideEffects) || !result.Val.isInt()) return false;
        llvm::APSInt number = result.Val.getInt();
        if (!number.isRepresentableByInt64()) return false;
        value = number.getExtValue();
        return value >= -2147483648LL && value <= 2147483647LL;
    }

    // A K line: a signed operation of int width (+, -, *, their compound
    // assignments, unary -) with a tracked variable as an operand and a constant
    // or another tracked variable as the other.
    void arithmetic(const Stmt *stmt, std::string &text) {
        const auto *expr = dyn_cast<Expr>(stmt);
        if (expr == nullptr || expr->isValueDependent() || expr->isTypeDependent()) return;
        QualType type = expr->getType();
        const Expr *left = nullptr;
        const Expr *right = nullptr;
        int form = 0;
        if (const auto *binary = dyn_cast<BinaryOperator>(expr)) {
            BinaryOperatorKind code = binary->getOpcode();
            if (code == BO_Add || code == BO_AddAssign) form = 1;
            if (code == BO_Sub || code == BO_SubAssign) form = 2;
            if (code == BO_Mul || code == BO_MulAssign) form = 3;
            if (const auto *compound = dyn_cast<CompoundAssignOperator>(binary)) type = compound->getComputationResultType();
            left = binary->getLHS();
            right = binary->getRHS();
        } else if (const auto *unary = dyn_cast<UnaryOperator>(expr); unary != nullptr && unary->getOpcode() == UO_Minus) {
            form = 4;
            left = unary->getSubExpr();
        }
        if (form == 0 || type.isNull() || !type->isSignedIntegerType() || context_.getTypeSize(type) != 32) return;
        if (!left->getType()->isIntegerType() || (right != nullptr && !right->getType()->isIntegerType())) return;
        const Slot *one = tracked(left->IgnoreParenImpCasts());
        const Slot *two = right != nullptr ? tracked(right->IgnoreParenImpCasts()) : nullptr;
        long long number = 0;
        std::string line;
        if (one != nullptr && right == nullptr) {
            line = std::to_string(index_of(one)) + ";" + place(expr->getBeginLoc()) + ";" + std::to_string(form) + ";0";
        } else if (one != nullptr && two != nullptr) {
            line = std::to_string(index_of(one)) + ";" + place(expr->getBeginLoc()) + ";" + std::to_string(form + 16) + ";" + std::to_string(index_of(two));
        } else if (one != nullptr && int_constant(right, number)) {
            line = std::to_string(index_of(one)) + ";" + place(expr->getBeginLoc()) + ";" + std::to_string(form) + ";" + std::to_string(number);
        } else if (two != nullptr && right != nullptr && int_constant(left, number)) {
            line = std::to_string(index_of(two)) + ";" + place(expr->getBeginLoc()) + ";" + std::to_string(form + 8) + ";" + std::to_string(number);
        }
        if (!line.empty()) text += "K;" + line + "\n";
    }

    // A D event with the class of the assigned value (nullptr: any value).
    void define(std::string &text, const Slot *var, SourceLocation loc, const Expr *value) {
        event(text, 'D', var, loc, value_class(value));
    }

    // ";class;arg" of a value as a D line has it.
    std::string value_class(const Expr *value) {
        long long number = 0;
        const Expr *plain = value != nullptr ? value->IgnoreParenCasts() : nullptr;
        std::string more = ";0;0";
        if (plain == nullptr) {
            more = ";0;0";
        } else if (sometimes_null(value->IgnoreParenImpCasts())) {
            more = ";5;0";
        } else if (constant(value, number) || int_constant(value, number)) {
            more = ";1;" + std::to_string(number);
        } else if (const auto *fresh = dyn_cast<CXXNewExpr>(plain); fresh != nullptr && fresh->getNumPlacementArgs() == 0 && !fresh->shouldNullCheckAllocation()) {
            more = ";9;0";
        } else if (const auto *call = dyn_cast<CallExpr>(plain)) {
            more = ";2;" + std::to_string(callee_of(call));
        } else if (const Slot *from = tracked(plain)) {
            more = ";3;" + std::to_string(index_of(from));
        } else if (int key = local_key(plain); key >= 0) {
            more = ";10;" + std::to_string(key);
        } else if (fixed_object(plain)) {
            more = ";7;0";
        } else if (address(plain)) {
            more = ";4;0";
        }
        return more;
    }

    void events(const Stmt *stmt, std::string &text) {
        if (stmt == nullptr) return;
        arithmetic(stmt, text);
        string_events(stmt, text);
        plain_events(stmt, text);
        length_events(stmt, text);
        if (errno_of_) {
            int what = errno_of_(stmt);
            if (what > 0) {
                int callee = -1;
                if (const auto *call = dyn_cast<CallExpr>(stmt)) callee = callee_of(call);
                text += "O;-1;" + place(stmt->getBeginLoc()) + ";" + std::to_string(what) + ";" + std::to_string(callee) + "\n";
            }
        }
        auto arm = arms_.find(stmt);
        if (arm != arms_.end()) define(text, arm->second.first, arm->second.second, cast<Expr>(stmt));
    }

    void plain_events(const Stmt *stmt, std::string &text) {
        if (const auto *decls = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : decls->decls()) {
                const auto *local = dyn_cast<VarDecl>(one);
                const Slot *var = tracked_var(local);
                if (var != nullptr && local->hasInit() && split_.count(stmt) == 0) define(text, var, local->getLocation(), local->getInit());
                if (var != nullptr && !local->hasInit() && !isa<ParmVarDecl>(local)) event(text, 'D', var, local->getLocation(), ";6;0");
                if (var == nullptr) record_fields(text, local);
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            BinaryOperatorKind opcode = binary->getOpcode();
            if ((opcode == BO_Div || opcode == BO_Rem || opcode == BO_DivAssign || opcode == BO_RemAssign) && binary->getRHS()->getType()->isIntegerType()) {
                const Expr *divisor = binary->getRHS()->IgnoreParenImpCasts();
                if (const Slot *var = tracked(divisor)) event(text, 'Z', var, divisor->getBeginLoc());
                else if (const auto *call = dyn_cast<CallExpr>(divisor); call != nullptr && call->getDirectCallee() != nullptr)
                    text += "Z;-1;" + place(divisor->getBeginLoc()) + ";" + std::to_string(callee_of(call)) + "\n";
            }
            if ((opcode == BO_Shl || opcode == BO_Shr || opcode == BO_ShlAssign || opcode == BO_ShrAssign) && binary->getLHS()->getType()->isIntegerType() && !binary->getLHS()->getType()->isDependentType()) {
                const Expr *amount = binary->getRHS()->IgnoreParenImpCasts();
                QualType shifted = binary->isCompoundAssignmentOp() ? cast<CompoundAssignOperator>(binary)->getComputationLHSType() : binary->getLHS()->getType();
                if (const Slot *var = tracked(amount)) {
                    if (!shifted.isNull() && shifted->isIntegerType()) event(text, 'S', var, amount->getBeginLoc(), ";" + std::to_string(context_.getIntWidth(shifted)));
                } else if (const auto *call = dyn_cast<CallExpr>(amount); call != nullptr && call->getDirectCallee() != nullptr && !shifted.isNull() && shifted->isIntegerType()) {
                    text += "S;-1;" + place(amount->getBeginLoc()) + ";" + std::to_string(context_.getIntWidth(shifted)) + ";" + std::to_string(callee_of(call)) + "\n";
                }
            }
            if (!binary->isAssignmentOp()) return;
            const Slot *var = tracked(binary->getLHS());
            if (var == nullptr) {
                havoc(text, false, binary->getOperatorLoc());
                return;
            }
            if (split_.count(stmt) > 0) return;
            if (binary->isCompoundAssignmentOp()) event(text, 'U', var, binary->getLHS()->getBeginLoc());
            if (binary->isCompoundAssignmentOp() && var->getType()->isAnyPointerType()) {
                event(text, 'D', var, binary->getOperatorLoc(), ";8;0");
                return;
            }
            define(text, var, binary->getOperatorLoc(), binary->isCompoundAssignmentOp() ? nullptr : binary->getRHS());
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->getOpcode() == UO_Deref) {
                if (const Slot *var = pointer_read(unary->getSubExpr())) event(text, stored_to(unary) ? 'M' : 'R', var, unary->getBeginLoc(), ";" + place(unary->getSubExpr()->IgnoreParenImpCasts()->getBeginLoc()));
                return;
            }
            if (!unary->isIncrementDecrementOp()) return;
            const Slot *var = tracked(unary->getSubExpr());
            if (var == nullptr) {
                havoc(text, false, unary->getOperatorLoc());
                return;
            }
            event(text, 'U', var, unary->getSubExpr()->getBeginLoc());
            if (var->getType()->isAnyPointerType()) {
                event(text, 'D', var, unary->getOperatorLoc(), ";8;0");
                return;
            }
            define(text, var, unary->getOperatorLoc(), nullptr);
            return;
        }
        if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            if (member->isArrow()) {
                if (const Slot *var = pointer_read(member->getBase())) event(text, stored_to(member) ? 'M' : 'R', var, member->getBeginLoc(), ";" + place(member->getBase()->IgnoreParenImpCasts()->getBeginLoc()));
            }
            if (const Slot *var = tracked(member)) {
                if (targets_.count(member) > 0) return;
                event(text, reads_.count(member) > 0 ? 'U' : 'A', var, member->getBeginLoc());
                if (reads_.count(member) > 0 && var->getType()->isAnyPointerType() && value_leaves(member)) event(text, 'E', var, member->getBeginLoc());
                return;
            }
            return;
        }
        if (const auto *element = dyn_cast<ArraySubscriptExpr>(stmt)) {
            if (const Slot *var = pointer_read(element->getBase())) event(text, stored_to(element) ? 'M' : 'R', var, element->getBeginLoc(), ";" + place(element->getBase()->IgnoreParenImpCasts()->getBeginLoc()));
            bounded_index(element, text);
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee != nullptr && callee->getBuiltinID() == Builtin::BI__builtin_expect) return;
            int callee_uid = callee_of(call);
            unsigned index = 0;
            for (const Expr *arg : call->arguments()) {
                if (const Slot *var = tracked(arg->IgnoreParenCasts())) {
                    event(text, 'P', var, arg->getBeginLoc(), ";" + std::to_string(callee_uid) + ";" + std::to_string(index));
                }
                ++index;
            }
            // an integer constant as an argument of a function of the unit: the
            // engine runs the callee once more with that value
            if (callee_uid >= 0 && !isa<CXXOperatorCallExpr>(call)) {
                index = 0;
                for (const Expr *arg : call->arguments()) {
                    long long number = 0;
                    if (arg->getType()->isIntegerType() && int_constant(arg, number)) {
                        text += "k;" + std::to_string(index) + ";" + place(arg->getBeginLoc()) + ";" + std::to_string(callee_uid) + ";" + std::to_string(number) + "\n";
                    }
                    ++index;
                }
            }
            // the address of a local scalar as an argument: the callee may read through it
            index = 0;
            for (const Expr *arg : call->arguments()) {
                const auto *taken = dyn_cast<UnaryOperator>(arg->IgnoreParenCasts());
                const Slot *var = taken != nullptr && taken->getOpcode() == UO_AddrOf ? tracked(taken->getSubExpr()->IgnoreParens()) : nullptr;
                if (var != nullptr && var->field == nullptr) event(text, 'N', var, arg->getBeginLoc(), ";" + std::to_string(callee_uid) + ";" + std::to_string(index));
                ++index;
            }
            bool library = callee != nullptr && sm_.isInSystemHeader(sm_.getExpansionLoc(callee->getLocation()));
            // a library function may write through the pointers it is given
            for (const Expr *arg : call->arguments()) {
                const Slot *given = tracked(arg->IgnoreParenCasts());
                if (library && given != nullptr && given->field == nullptr) forget_arrows(text, call->getBeginLoc(), given->var);
            }
            havoc(text, !library, call->getBeginLoc(), callee_uid);
            return;
        }
        if (const auto *gone = dyn_cast<CXXDeleteExpr>(stmt)) {
            if (const Slot *var = pointer_read(gone->getArgument())) event(text, 'F', var, gone->getArgument()->IgnoreParenImpCasts()->getBeginLoc());
        }
        if (isa<CXXConstructExpr>(stmt) || isa<CXXNewExpr>(stmt) || isa<CXXDeleteExpr>(stmt)) {
            havoc(text, true, stmt->getBeginLoc());
            return;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            const Slot *var = tracked(ref);
            if (var == nullptr || targets_.count(ref) > 0) return;
            event(text, reads_.count(ref) > 0 ? 'U' : 'A', var, ref->getBeginLoc());
            if (reads_.count(ref) > 0 && var->getType()->isAnyPointerType() && value_leaves(ref)) event(text, 'E', var, ref->getBeginLoc());
            return;
        }
        if (const auto *back = dyn_cast<ReturnStmt>(stmt)) {
            const Expr *value = back->getRetValue();
            const Slot *var = value != nullptr ? tracked(value->IgnoreParenCasts()) : nullptr;
            text += "Q;" + std::to_string(var != nullptr ? index_of(var) : -1) + ";" + place(value != nullptr ? value->getBeginLoc() : back->getBeginLoc()) + value_class(value) + "\n";
            return;
        }
        if (const auto *lambda = dyn_cast<LambdaExpr>(stmt)) {
            for (const LambdaCapture &capture : lambda->captures()) {
                if (!capture.capturesVariable() || capture.getCaptureKind() != LCK_ByRef) continue;
                const Slot *var = tracked_var(dyn_cast<VarDecl>(capture.getCapturedVar()));
                if (var != nullptr) event(text, 'A', var, capture.getLocation());
            }
        }
    }

    // Whether `access` is the left side of a plain assignment: the object is
    // written, not read.
    // An I line: a tracked variable indexes an array of known size.  Left out:
    // `&array[index]` (one past the end is an address), the last member of a
    // record (a flexible array in the old style).
    void bounded_index(const ArraySubscriptExpr *element, std::string &text) {
        const Expr *base = element->getBase()->IgnoreParenImpCasts();
        const ConstantArrayType *array = context_.getAsConstantArrayType(base->getType());
        if (array == nullptr || base->getType()->isDependentType()) return;
        uint64_t size = array->getSize().getZExtValue();
        if (size == 0 || size > 2000000000ULL) return;
        if (const auto *member = dyn_cast<MemberExpr>(base)) {
            const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
            if (field == nullptr) return;
            const RecordDecl *record = field->getParent();
            const FieldDecl *last = nullptr;
            for (const FieldDecl *each : record->fields()) last = each;
            if (last == field) return;
        }
        const Expr *index = element->getIdx()->IgnoreParenImpCasts();
        if (!index->getType()->isIntegerType()) return;
        const Slot *var = tracked(index);
        if (var == nullptr) return;
        DynTypedNode below = DynTypedNode::create<Stmt>(*element);
        for (int guard = 0; guard < 8; ++guard) {
            auto parents = context_.getParents(below);
            if (parents.empty()) break;
            const Stmt *user = parents[0].get<Stmt>();
            if (const auto *unary = dyn_cast_or_null<UnaryOperator>(user); unary != nullptr && unary->getOpcode() == UO_AddrOf) return;
            if (user == nullptr || !isa<ParenExpr>(user)) break;
            below = parents[0];
        }
        event(text, 'I', var, index->getBeginLoc(), ";" + std::to_string(size));
    }

    bool stored_to(const Expr *access) const {
        DynTypedNode below = DynTypedNode::create<Stmt>(*access);
        for (int guard = 0; guard < 8; ++guard) {
            auto parents = context_.getParents(below);
            if (parents.empty()) return false;
            const Stmt *user = parents[0].get<Stmt>();
            if (user == nullptr) return false;
            if (const auto *binary = dyn_cast<BinaryOperator>(user)) return binary->getOpcode() == BO_Assign && binary->getLHS()->IgnoreParens() == access;
            if (!isa<ParenExpr>(user)) return false;
            below = parents[0];
        }
        return false;
    }

    // Whether the address of the object `inner` names, or of a part of it, is taken.
    bool address_taken(const DynTypedNode &inner) const {
        DynTypedNode below = inner;
        for (int guard = 0; guard < 16; ++guard) {
            auto parents = context_.getParents(below);
            if (parents.empty()) return false;
            const Stmt *user = parents[0].get<Stmt>();
            if (user == nullptr) return false;
            if (const auto *unary = dyn_cast<UnaryOperator>(user)) return unary->getOpcode() == UO_AddrOf;
            const auto *member = dyn_cast<MemberExpr>(user);
            const auto *element = dyn_cast<ArraySubscriptExpr>(user);
            if (!isa<ParenExpr>(user) && (member == nullptr || member->isArrow()) &&
                (element == nullptr || element->getBase()->IgnoreParens() != below.get<Stmt>())) return false;
            below = parents[0];
        }
        return false;
    }

    // Whether the value read by `ref` goes where the events do not follow it:
    // anything but a dereference, a test, a comparison, a call argument, a copy
    // into another named variable, a return value or delete.
    bool value_leaves(const Expr *ref) const {
        DynTypedNode below = DynTypedNode::create<Stmt>(*ref);
        for (int guard = 0; guard < 64; ++guard) {
            auto parents = context_.getParents(below);
            if (parents.empty()) return true;
            const DynTypedNode &up = parents[0];
            if (const auto *holder = up.get<VarDecl>()) return tracked_var(holder) == nullptr;
            const Stmt *user = up.get<Stmt>();
            if (user == nullptr) return true;
            if (isa<ParenExpr>(user) || isa<ImplicitCastExpr>(user) || isa<CStyleCastExpr>(user) || isa<CXXStaticCastExpr>(user) ||
                isa<CXXReinterpretCastExpr>(user) || isa<CXXConstCastExpr>(user)) {
                below = up;
                continue;
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(user)) {
                if (binary->isComparisonOp() || binary->isLogicalOp()) return false;
                if (binary->getOpcode() == BO_Assign) {
                    // stored behind a pointer, the value is out of this function's hands
                    const Slot *target = tracked(binary->getLHS());
                    return target == nullptr || target->arrow;
                }
                if (binary->getOpcode() == BO_Comma) return binary->getRHS() == below.get<Stmt>();
                return true;
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(user)) return unary->getOpcode() != UO_LNot && unary->getOpcode() != UO_Deref;
            // `&p->field`, `&p[i]`: a pointer into what `p` points to goes on
            if (const auto *element = dyn_cast<ArraySubscriptExpr>(user)) return element->getBase() != below.get<Stmt>() || address_taken(up);
            if (const auto *member = dyn_cast<MemberExpr>(user)) return !member->isArrow() || address_taken(up);
            if (const auto *choice = dyn_cast<ConditionalOperator>(user)) return choice->getCond() != below.get<Stmt>();
            if (isa<CallExpr>(user) && !isa<CXXOperatorCallExpr>(user)) return false;
            if (isa<IfStmt>(user) || isa<WhileStmt>(user) || isa<ForStmt>(user) || isa<DoStmt>(user) || isa<ReturnStmt>(user) ||
                isa<UnaryExprOrTypeTraitExpr>(user) || isa<CXXDeleteExpr>(user) || isa<DeclStmt>(user) || isa<CompoundStmt>(user)) return false;
            return true;
        }
        return true;
    }

    // The branch a block ends in, as a T line.
    void branch(const CFGBlock *block, std::string &text) {
        if (const auto *choice = dyn_cast_or_null<SwitchStmt>(block->getTerminatorStmt())) {
            const Slot *var = choice->getCond() != nullptr ? tracked(choice->getCond()->IgnoreParenImpCasts()) : nullptr;
            if (var == nullptr || !var->getType()->isIntegralOrEnumerationType()) return;
            std::string cases;
            int other = -1;
            for (const CFGBlock::AdjacentBlock &next : block->succs()) {
                const CFGBlock *to = next.getReachableBlock();
                if (to == nullptr) continue;
                const auto *label = dyn_cast_or_null<CaseStmt>(to->getLabel());
                long long number = 0;
                if (label == nullptr) {
                    other = static_cast<int>(to->getBlockID());
                } else if (label->getRHS() != nullptr || !constant(label->getLHS(), number)) {
                    return;
                } else {
                    cases += (cases.empty() ? "" : ",") + std::to_string(to->getBlockID()) + ":" + std::to_string(number);
                }
            }
            text += "W;" + std::to_string(index_of(var)) + ";" + cases + ";" + std::to_string(other) + ";" + place(choice->getCond()->getBeginLoc()) + "\n";
            return;
        }
        if (block->succ_size() != 2 || !block->getTerminator().isStmtBranch()) return;
        const Stmt *terminator = block->getTerminatorStmt();
        if (terminator == nullptr || isa<SwitchStmt>(terminator) || isa<CXXTryStmt>(terminator) || isa<IndirectGotoStmt>(terminator)) return;
        const Expr *condition = block->getLastCondition();
        if (condition == nullptr || condition->isValueDependent() || condition->isTypeDependent()) return;
        const CFGBlock *holds = block->succ_begin()->getReachableBlock();
        const CFGBlock *fails = (block->succ_begin() + 1)->getReachableBlock();
        int form = 0;
        int ref = 0;
        long long value = 0;
        bool flip = false;
        atom(condition, flip, form, ref, value);
        if (form == 0) return;
        if (flip) std::swap(holds, fails);
        text += "T;" + std::to_string(holds != nullptr ? static_cast<int>(holds->getBlockID()) : -1) + ";" +
                std::to_string(fails != nullptr ? static_cast<int>(fails->getBlockID()) : -1) + ";" + std::to_string(form) + ";" +
                std::to_string(ref) + ";" + std::to_string(value) + ";" + place(condition->getBeginLoc()) + "\n";
    }

    // The condition as one of the forms of a T line; `flip` when it is the
    // negation of that form.  form stays 0 when nothing can be said.
    void atom(const Expr *condition, bool &flip, int &form, int &ref, long long &value) {
        const Expr *plain = condition->IgnoreParenImpCasts();
        // `static_cast<bool>(x)`, `(bool)x`: as x (the C++ expansion of assert)
        if (const auto *cast = dyn_cast<ExplicitCastExpr>(plain); cast != nullptr && cast->getType()->isBooleanType()) {
            atom(cast->getSubExpr(), flip, form, ref, value);
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(plain); unary != nullptr && unary->getOpcode() == UO_LNot) {
            flip = !flip;
            atom(unary->getSubExpr(), flip, form, ref, value);
            return;
        }
        if (const auto *call = dyn_cast<CallExpr>(plain)) {
            const FunctionDecl *callee = call->getDirectCallee();
            if (callee != nullptr && callee->getBuiltinID() == Builtin::BI__builtin_expect && call->getNumArgs() > 0) {
                atom(call->getArg(0), flip, form, ref, value);
                return;
            }
        }
        // `(var = value)` tested: the variable after the assignment
        if (const auto *store = dyn_cast<BinaryOperator>(plain); store != nullptr && store->getOpcode() == BO_Assign && tracked(store->getLHS()) != nullptr) {
            plain = store->getLHS()->IgnoreParens();
        }
        if (const Slot *var = tracked(plain)) {
            form = 1;
            ref = index_of(var);
            return;
        }
        if (const auto *logical = dyn_cast<BinaryOperator>(plain); logical != nullptr && logical->isLogicalOp()) {
            std::vector<const Expr *> leaves;
            std::vector<const Expr *> work{logical};
            while (!work.empty()) {
                const Expr *one = work.back()->IgnoreParenImpCasts();
                work.pop_back();
                const auto *inner = dyn_cast<BinaryOperator>(one);
                if (inner != nullptr && inner->getOpcode() == logical->getOpcode()) {
                    work.push_back(inner->getRHS());
                    work.push_back(inner->getLHS());
                } else {
                    leaves.push_back(one);
                }
            }
            std::string members;
            int group = groups_;
            for (const Expr *leaf : leaves) {
                bool leaf_flip = false;
                int leaf_form = 0;
                int leaf_ref = 0;
                long long leaf_value = 0;
                atom(leaf, leaf_flip, leaf_form, leaf_ref, leaf_value);
                if (leaf_form < 1 || leaf_form > 5) continue;
                members += "G;" + std::to_string(group) + ";" + std::to_string(leaf_form) + ";" + std::to_string(leaf_ref) + ";" +
                           std::to_string(leaf_value) + (leaf_flip ? ";1\n" : ";0\n");
            }
            if (!members.empty()) {
                ++groups_;
                conditions_ += members;
                form = logical->getOpcode() == BO_LOr ? 6 : 7;
                ref = group;
                return;
            }
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(plain); binary != nullptr && binary->isComparisonOp() && binary->getOpcode() != BO_Cmp) {
            BinaryOperatorKind op = binary->getOpcode();
            const Expr *subject = binary->getLHS();
            long long number = 0;
            bool known = constant(binary->getRHS(), number);
            if (!known && constant(binary->getLHS(), number)) {
                known = true;
                subject = binary->getRHS();
                op = op == BO_LT ? BO_GT : op == BO_GT ? BO_LT : op == BO_LE ? BO_GE : op == BO_GE ? BO_LE : op;
            }
            if (known) {
                const Expr *named = subject->IgnoreParenImpCasts();
                if (const auto *store = dyn_cast<BinaryOperator>(named); store != nullptr && store->getOpcode() == BO_Assign) named = store->getLHS()->IgnoreParens();
                if (const Slot *var = tracked(named)) {
                    ref = index_of(var);
                    value = number;
                    if (op == BO_EQ || op == BO_NE) {
                        form = number == 0 ? 1 : 2;
                        if ((op == BO_EQ) == (number == 0)) flip = !flip;
                    } else {
                        form = op == BO_LT || op == BO_GE ? 3 : 4;
                        if (op == BO_GE || op == BO_LE) flip = !flip;
                    }
                    return;
                }
                if (number == 0 && (op == BO_EQ || op == BO_NE)) {
                    if (op == BO_EQ) flip = !flip;
                    atom(subject, flip, form, ref, value);
                    return;
                }
            }
        }
        int purity = 1;
        std::set<int> reads;
        if (!pure(plain, purity, reads)) return;
        std::string compared = ";0;0;0";
        if (const auto *binary = dyn_cast<BinaryOperator>(plain); binary != nullptr && binary->isComparisonOp() && binary->getOpcode() != BO_Cmp) {
            const Slot *left = tracked(binary->getLHS()->IgnoreParenImpCasts());
            const Slot *right = tracked(binary->getRHS()->IgnoreParenImpCasts());
            if (left != nullptr && right != nullptr) {
                BinaryOperatorKind op = binary->getOpcode();
                int code = op == BO_LT ? 1 : op == BO_LE ? 2 : op == BO_GT ? 3 : op == BO_GE ? 4 : op == BO_EQ ? 5 : 6;
                compared = ";" + std::to_string(code) + ";" + std::to_string(index_of(left)) + ";" + std::to_string(index_of(right));
            } else if (binary->isEqualityOp() && (left != nullptr) != (right != nullptr)) {
                // a variable against other memory: equal means the value is known there too
                const Slot *named = left != nullptr ? left : right;
                if (named->getType()->isAnyPointerType()) {
                    compared = std::string(binary->getOpcode() == BO_EQ ? ";7;" : ";8;") + std::to_string(index_of(named)) + ";-1";
                }
            }
        }
        std::string spelled;
        llvm::raw_string_ostream os(spelled);
        plain->printPretty(os, nullptr, context_.getPrintingPolicy());
        os.flush();
        auto known = keys_.find(spelled);
        if (known == keys_.end()) {
            known = keys_.emplace(spelled, static_cast<int>(keys_.size())).first;
            conditions_ += "X;" + std::to_string(known->second) + ";" + std::to_string(purity) + ";";
            bool first = true;
            for (int index : reads) {
                conditions_ += (first ? "" : ",") + std::to_string(index);
                first = false;
            }
            conditions_ += compared + "\n";
        }
        form = 5;
        ref = known->second;
    }

    // Whether evaluating the expression twice gives the same result as long as
    // the variables in `reads` (purity 1) and no other memory (2) change.
    bool pure(const Stmt *stmt, int &purity, std::set<int> &reads) {
        if (stmt == nullptr) return true;
        if (isa<CallExpr>(stmt) || isa<CXXConstructExpr>(stmt) || isa<CXXNewExpr>(stmt) || isa<CXXDeleteExpr>(stmt) || isa<LambdaExpr>(stmt) ||
            isa<StmtExpr>(stmt) || isa<CXXThrowExpr>(stmt) || isa<CoroutineSuspendExpr>(stmt)) return false;
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt); binary != nullptr && binary->isAssignmentOp()) return false;
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (unary->isIncrementDecrementOp()) return false;
            if (unary->getOpcode() == UO_Deref) purity = 2;
        }
        if (const auto *member = dyn_cast<MemberExpr>(stmt)) {
            if (const Slot *var = tracked(member)) {
                reads.insert(index_of(var));
                return true;
            }
        }
        if (isa<MemberExpr>(stmt) || isa<ArraySubscriptExpr>(stmt)) purity = 2;
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            if (ref->getType().isVolatileQualified()) return false;
            if (const Slot *var = tracked(ref)) {
                reads.insert(index_of(var));
            } else if (!isa<EnumConstantDecl>(ref->getDecl()) && !isa<FunctionDecl>(ref->getDecl())) {
                purity = 2;
            }
        }
        for (const Stmt *child : stmt->children()) {
            if (!pure(child, purity, reads)) return false;
        }
        return true;
    }

    ASTContext &context_;
    SourceManager &sm_;
    std::set<const Expr *> reads_;
    std::set<const Expr *> targets_;
    mutable std::map<std::pair<const VarDecl *, const FieldDecl *>, Slot> slots_;
    std::set<const VarDecl *> whole_;
    std::set<std::pair<const VarDecl *, const FieldDecl *>> arrows_;
    bool resetting_ = false;
    std::set<std::pair<const VarDecl *, const FieldDecl *>> used_;
    std::map<const Slot *, int> vars_;
    // the automatic objects whose address the function takes, by key
    std::map<const VarDecl *, int> lifetimes_;
    // the locals a statement assigns, increments or takes the address of
    std::set<const VarDecl *> changed_;
    std::vector<const Slot *> order_;
    std::map<std::string, int> keys_;
    int groups_ = 0;
    std::set<const Stmt *> elements_;
    std::set<const Stmt *> split_;
    std::map<const Stmt *, std::pair<const Slot *, SourceLocation>> arms_;
    std::string conditions_;
    std::function<int(const NamedDecl *)> decl_uid_;
    // what a statement does to errno (the classes of an O line), 0 nothing
    std::function<int(const Stmt *)> errno_of_;
};
