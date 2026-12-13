// The control flow graph of one function for the flow analyses of Oculus
// (doc/ir.md section 6): Clang builds it, this file only writes it down.  The
// analyses themselves run on the AIML side (src/flow).  Included by unit_tables.h;
// one text per function definition, one line per record, fields separated by ';':
//
//   C;blocks;entry;exit          the graph: number of blocks and the two end blocks
//   V;index;decl;kind            a local variable or parameter the events name:
//                                its index in this function (0, 1, ...), its
//                                declaration (uid in the unit's table) and
//                                p (parameter) or l (local)
//   B;id;succ,succ,...           a block and the blocks control may go to next;
//                                the events that follow belong to it, in the
//                                order they are evaluated
//   D;var;line;col               the variable gets a value (initialiser,
//                                assignment, ++ and --)
//   U;var;line;col               its value is read
//   A;var;line;col               it escapes: its address is taken, it is bound
//                                to a reference or captured by reference
//
// Only variables of scalar type (numbers, enumerations, pointers) with automatic
// storage are named; a compound assignment and ++ or -- are a U followed by a D.
// Edges that Clang proves dead (`if (0)`) are left out.  Code of an unevaluated
// operand (sizeof) and the body of a lambda are not part of the graph; the lambda's
// call operator has a graph of its own.

#pragma once

class CfgExport {
public:
    explicit CfgExport(ASTContext &context) : context_(context), sm_(context.getSourceManager()) {}

    template <typename DeclUid>
    std::string function_cfg(const FunctionDecl *fn, DeclUid decl_uid) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr || fn->isDependentContext()) return "";
        if (fn->isImplicit() || fn->isDefaulted() || fn->isDeleted() || fn->isInvalidDecl()) return "";
        // a unit that does not compile has no reliable graph (and the builder asserts on broken records)
        if (context_.getDiagnostics().hasUncompilableErrorOccurred()) return "";
        SourceLocation where = sm_.getSpellingLoc(fn->getLocation());
        if (where.isInvalid() || sm_.isInSystemHeader(where) || sm_.isInSystemHeader(sm_.getExpansionLoc(fn->getLocation()))) return "";
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        std::unique_ptr<CFG> cfg = CFG::buildCFG(fn, fn->getBody(), &context_, options);
        if (cfg == nullptr) return "";
        reads_.clear();
        targets_.clear();
        vars_.clear();
        classify(fn->getBody());
        std::string blocks;
        for (const CFGBlock *block : *cfg) {
            if (block == nullptr) continue;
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
            for (const CFGElement &element : *block) {
                std::optional<CFGStmt> item = element.getAs<CFGStmt>();
                if (!item) continue;
                events(item->getStmt(), blocks);
            }
        }
        std::string text = "C;" + std::to_string(cfg->getNumBlockIDs()) + ";" + std::to_string(cfg->getEntry().getBlockID()) + ";" +
                           std::to_string(cfg->getExit().getBlockID()) + "\n";
        for (const VarDecl *var : order_) {
            text += "V;" + std::to_string(vars_[var]) + ";" + std::to_string(decl_uid(var)) + (isa<ParmVarDecl>(var) ? ";p\n" : ";l\n");
        }
        order_.clear();
        return text + blocks;
    }

private:
    // A variable the events name: scalar, automatic, of this function or a block
    // inside it.
    const VarDecl *tracked(const Expr *expr) const {
        if (expr == nullptr) return nullptr;
        const auto *ref = dyn_cast<DeclRefExpr>(expr->IgnoreParens());
        if (ref == nullptr || ref->refersToEnclosingVariableOrCapture()) return nullptr;
        return tracked_var(dyn_cast<VarDecl>(ref->getDecl()));
    }

    const VarDecl *tracked_var(const VarDecl *var) const {
        if (var == nullptr || !var->hasLocalStorage() || var->isInvalidDecl()) return nullptr;
        QualType type = var->getType();
        if (type.isNull() || type->isDependentType() || type->isReferenceType() || !type->isScalarType()) return nullptr;
        if (type.isVolatileQualified()) return nullptr;
        return var;
    }

    // Which references are plain reads (under an lvalue-to-rvalue conversion) and
    // which are the target of an assignment, ++ or --; every other reference lets
    // the variable escape.
    void classify(const Stmt *root) {
        std::vector<const Stmt *> work{root};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (const auto *cast = dyn_cast<ImplicitCastExpr>(stmt)) {
                if (cast->getCastKind() == CK_LValueToRValue) {
                    if (const auto *ref = dyn_cast<DeclRefExpr>(cast->getSubExpr()->IgnoreParens())) reads_.insert(ref);
                }
            } else if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) {
                    if (const auto *ref = dyn_cast<DeclRefExpr>(binary->getLHS()->IgnoreParens())) targets_.insert(ref);
                }
            } else if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) {
                    if (const auto *ref = dyn_cast<DeclRefExpr>(unary->getSubExpr()->IgnoreParens())) targets_.insert(ref);
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
    }

    int index_of(const VarDecl *var) {
        auto known = vars_.find(var);
        if (known != vars_.end()) return known->second;
        int index = static_cast<int>(vars_.size());
        vars_[var] = index;
        order_.push_back(var);
        return index;
    }

    void event(std::string &text, char kind, const VarDecl *var, SourceLocation loc) {
        SourceLocation at = sm_.getExpansionLoc(loc);
        text += kind;
        text += ";" + std::to_string(index_of(var)) + ";";
        if (at.isInvalid()) {
            text += "0;0\n";
        } else {
            text += std::to_string(sm_.getExpansionLineNumber(at)) + ";" + std::to_string(sm_.getExpansionColumnNumber(at)) + "\n";
        }
    }

    void events(const Stmt *stmt, std::string &text) {
        if (stmt == nullptr) return;
        if (const auto *decls = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *one : decls->decls()) {
                const VarDecl *var = tracked_var(dyn_cast<VarDecl>(one));
                if (var != nullptr && var->hasInit()) event(text, 'D', var, var->getLocation());
            }
            return;
        }
        if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
            if (!binary->isAssignmentOp()) return;
            const VarDecl *var = tracked(binary->getLHS());
            if (var == nullptr) return;
            if (binary->isCompoundAssignmentOp()) event(text, 'U', var, binary->getLHS()->getBeginLoc());
            event(text, 'D', var, binary->getOperatorLoc());
            return;
        }
        if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
            if (!unary->isIncrementDecrementOp()) return;
            const VarDecl *var = tracked(unary->getSubExpr());
            if (var == nullptr) return;
            event(text, 'U', var, unary->getSubExpr()->getBeginLoc());
            event(text, 'D', var, unary->getOperatorLoc());
            return;
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(stmt)) {
            const VarDecl *var = tracked(ref);
            if (var == nullptr || targets_.count(ref) > 0) return;
            event(text, reads_.count(ref) > 0 ? 'U' : 'A', var, ref->getBeginLoc());
            return;
        }
        if (const auto *lambda = dyn_cast<LambdaExpr>(stmt)) {
            for (const LambdaCapture &capture : lambda->captures()) {
                if (!capture.capturesVariable() || capture.getCaptureKind() != LCK_ByRef) continue;
                const VarDecl *var = tracked_var(dyn_cast<VarDecl>(capture.getCapturedVar()));
                if (var != nullptr) event(text, 'A', var, capture.getLocation());
            }
        }
    }

    ASTContext &context_;
    SourceManager &sm_;
    std::set<const DeclRefExpr *> reads_;
    std::set<const DeclRefExpr *> targets_;
    std::map<const VarDecl *, int> vars_;
    std::vector<const VarDecl *> order_;
};
