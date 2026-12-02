// Phase 2 flow facts of one function (doc/ir.md section 8.3): what the project
// rules over the call graph read (OC-0313, OC-0385, OC-0408, OC-0413).  Included by
// unit_tables.h; one text per function definition, one line per record, fields
// separated by ';', lists by '|':
//
//   F;key;spec;line;col              the function (each lambda inside follows as a
//                                    block of its own)
//   E;kind;target;line;col;handlers;held;extra
//
// key: the link name (C: the name or asm label, C++: mangled, constructors and
// destructors as their complete-object variant), "=" in front without external
// linkage.  spec: "nothrow" (noexcept, throw(), destructors), "throws:T|U" (a dynamic
// exception specification) or "".
//
// Events, in source order:
//   call     target: the callee's key (functions outside system headers)
//   throw    target: the thrown type and its public bases, as handlers name them
//   lock     target: the mutex (see sync_key); extra: the mutex as written
//   trylock  as lock, for a lock that does not block
//   read     target: an object of static storage (a scalar, not atomic, not const,
//   write      not thread-local), or a field of one: "key.field"; extra: as written
//   thread   target: the entry's key; extra: "repeat" inside a loop
//   join     a thread is joined
// handlers: the handlers of the try blocks around the event in this function ("..."
// for catch (...)), handlers that rethrow left out.  held: the mutexes locked on
// every path to the event in this function.

#pragma once

class FlowFacts {
public:
    explicit FlowFacts(ASTContext &context) : context_(context), sm_(context.getSourceManager()) {}

    std::string function_flow(const FunctionDecl *fn) {
        if (fn == nullptr || !fn->doesThisDeclarationHaveABody() || fn->getBody() == nullptr || fn->isDependentContext()) return "";
        if (fn->isImplicit() || fn->isDefaulted() || fn->isDeleted() || fn->isInvalidDecl()) return "";
        SourceLocation where = fn->getLocation();
        if (where.isInvalid() || !user_spot(where)) return "";
        std::string key = key_of(fn);
        if (key.empty()) return "";
        std::string text;
        block(fn, key, text, 0);
        return text;
    }

    // The key of a function as the flow facts name it ("" when it has none).
    std::string key_of(const FunctionDecl *fn) {
        if (fn == nullptr || fn->isDependentContext() || fn->isInvalidDecl()) return "";
        std::string name;
        if (const auto *label = fn->getAttr<AsmLabelAttr>()) {
            name = label->getLabel().str();
        } else if (!context_.getLangOpts().CPlusPlus) {
            name = fn->getNameAsString();
        } else {
            name = mangled(fn);
        }
        if (name.empty()) return "";
        return fn->isExternallyVisible() ? name : "=" + name;
    }

private:
    using LockSet = std::set<std::string>;

    struct Item {
        const Stmt *stmt;
        int handlers;       // index into contexts_
        const LockSet *held;
        int loops;
        int access;         // 0 read, 1 write, 2 not an access (address taken)
    };

    ASTContext &context_;
    SourceManager &sm_;
    std::unique_ptr<MangleContext> mangler_;
    std::map<const Stmt *, LockSet> held_at_;
    std::map<const VarDecl *, std::vector<std::string>> guards_;
    std::vector<std::string> contexts_;
    const LockSet empty_set_;

    bool user_spot(SourceLocation loc) const {
        SourceLocation spelled = sm_.getSpellingLoc(loc);
        return spelled.isValid() && !sm_.isInSystemHeader(spelled) && !sm_.isInSystemHeader(sm_.getExpansionLoc(loc));
    }

    std::string pos(SourceLocation loc) const {
        SourceLocation at = sm_.getExpansionLoc(loc);
        if (at.isInvalid()) return "0;0";
        return std::to_string(sm_.getExpansionLineNumber(at)) + ";" + std::to_string(sm_.getExpansionColumnNumber(at));
    }

    std::string mangled(const NamedDecl *decl) {
        if (!mangler_) mangler_.reset(context_.createMangleContext());
        if (!mangler_->shouldMangleDeclName(decl)) return decl->getNameAsString();
        GlobalDecl global;
        if (const auto *ctor = dyn_cast<CXXConstructorDecl>(decl)) global = GlobalDecl(ctor, Ctor_Complete);
        else if (const auto *dtor = dyn_cast<CXXDestructorDecl>(decl)) global = GlobalDecl(dtor, Dtor_Complete);
        else if (const auto *fn = dyn_cast<FunctionDecl>(decl)) global = GlobalDecl(fn);
        else if (const auto *var = dyn_cast<VarDecl>(decl)) global = GlobalDecl(var);
        else return "";
        std::string text;
        llvm::raw_string_ostream stream(text);
        mangler_->mangleName(global, stream);
        return stream.str();
    }

    static const FunctionDecl *library_function(const CallExpr *call, std::initializer_list<llvm::StringRef> names) {
        const FunctionDecl *callee = call != nullptr ? call->getDirectCallee() : nullptr;
        if (callee == nullptr || callee->getIdentifier() == nullptr) return nullptr;
        const DeclContext *scope = callee->getDeclContext()->getRedeclContext();
        if (!scope->isTranslationUnit() && !scope->isStdNamespace() && !scope->isExternCContext()) return nullptr;
        for (llvm::StringRef name : names) {
            if (callee->getName() == name) return callee;
        }
        return nullptr;
    }

    // A class of namespace std whose name is one of `names` (or contains "mutex"
    // when `names` is empty).
    static bool std_class(const CXXRecordDecl *record, std::initializer_list<llvm::StringRef> names) {
        if (record == nullptr || record->getIdentifier() == nullptr) return false;
        if (!record->getDeclContext()->getRedeclContext()->isStdNamespace()) return false;
        if (names.size() == 0) return record->getName().contains("mutex");
        for (llvm::StringRef name : names) {
            if (record->getName() == name) return true;
        }
        return false;
    }

    // An object of static storage: its key, "=" in front without external linkage.
    std::string var_key(const VarDecl *var) {
        if (var == nullptr || !var->hasGlobalStorage() || var->getTLSKind() != VarDecl::TLS_None || var->isInvalidDecl()) return "";
        if (var->getDeclContext()->isDependentContext()) return "";
        std::string name;
        if (!context_.getLangOpts().CPlusPlus) {
            name = var->getNameAsString();
            if (var->isStaticLocal()) {
                const auto *owner = dyn_cast<FunctionDecl>(var->getParentFunctionOrMethod());
                name = (owner != nullptr ? owner->getNameAsString() : std::string("?")) + "." + name;
            }
        } else {
            name = mangled(var);
        }
        if (name.empty()) return "";
        return var->isExternallyVisible() ? name : "=" + name;
    }

    // The object an lvalue names: a variable of static storage or a field of one
    // reached with `.`; with `by_type` also a field reached otherwise, by its class
    // ("@Class::field").  "" when it names something else.
    std::string place_key(const Expr *expr, bool by_type) {
        expr = expr->IgnoreParenNoopCasts(context_);
        if (const auto *ref = dyn_cast<DeclRefExpr>(expr)) return var_key(dyn_cast<VarDecl>(ref->getDecl()));
        const auto *member = dyn_cast<MemberExpr>(expr);
        if (member == nullptr) return "";
        const auto *field = dyn_cast<FieldDecl>(member->getMemberDecl());
        if (field == nullptr || field->getIdentifier() == nullptr) return "";
        if (!member->isArrow()) {
            std::string base = place_key(member->getBase(), false);
            if (!base.empty()) return base + "." + field->getNameAsString();
        }
        if (!by_type) return "";
        const RecordDecl *owner = field->getParent();
        if (owner == nullptr || owner->getDeclName().isEmpty()) return "";
        return "@" + owner->getQualifiedNameAsString() + "::" + field->getNameAsString();
    }

    // The mutex a pointer argument (`&m`, `&s.m`, `&p->m`) names.
    std::string sync_key(const Expr *arg) {
        const Expr *plain = arg->IgnoreParenImpCasts();
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_AddrOf) return place_key(unary->getSubExpr(), true);
        }
        return "";
    }

    std::string written(const Expr *expr) const {
        SourceRange range = expr->getSourceRange();
        CharSourceRange chars = CharSourceRange::getTokenRange(sm_.getExpansionRange(range).getAsRange());
        std::string text = Lexer::getSourceText(chars, sm_, context_.getLangOpts()).str();
        std::string out;
        for (char glyph : text) {
            if (glyph == ';' || glyph == '|' || glyph == '\n' || glyph == '\r' || glyph == '\t') continue;
            out += glyph;
        }
        if (!out.empty() && out[0] == '&') out.erase(0, 1);
        return out.size() > 80 ? out.substr(0, 80) : out;
    }

    // A lock operation: 1 lock, 2 trylock, 3 unlock, 4 a unique_lock unlocked,
    // 5 a unique_lock locked again; `object` is the mutex (or guard) expression.
    int sync_call(const CallExpr *call, const Expr *&object) const {
        unsigned count = call->getNumArgs();
        if (count >= 1 && library_function(call, {"mtx_lock", "mtx_timedlock", "pthread_mutex_lock", "pthread_mutex_timedlock",
                                                  "pthread_spin_lock", "pthread_rwlock_rdlock", "pthread_rwlock_wrlock"}) != nullptr) {
            object = call->getArg(0);
            return 1;
        }
        if (count >= 1 && library_function(call, {"mtx_trylock", "pthread_mutex_trylock", "pthread_spin_trylock",
                                                  "pthread_rwlock_tryrdlock", "pthread_rwlock_trywrlock"}) != nullptr) {
            object = call->getArg(0);
            return 2;
        }
        if (count >= 1 && library_function(call, {"mtx_unlock", "pthread_mutex_unlock", "pthread_spin_unlock", "pthread_rwlock_unlock"}) != nullptr) {
            object = call->getArg(0);
            return 3;
        }
        const auto *member = dyn_cast<CXXMemberCallExpr>(call);
        if (member == nullptr || member->getMethodDecl() == nullptr || member->getMethodDecl()->getIdentifier() == nullptr) return 0;
        llvm::StringRef name = member->getMethodDecl()->getName();
        const CXXRecordDecl *owner = member->getMethodDecl()->getParent();
        object = member->getImplicitObjectArgument();
        if (object == nullptr) return 0;
        if (std_class(owner, {})) {
            if (name == "lock" || name == "lock_shared") return 1;
            if (name == "try_lock" || name == "try_lock_shared" || name == "try_lock_for" || name == "try_lock_until") return 2;
            if (name == "unlock" || name == "unlock_shared") return 3;
            return 0;
        }
        if (std_class(owner, {"unique_lock", "shared_lock"})) {
            if (name == "unlock") return 4;
            if (name == "lock") return 5;
        }
        return 0;
    }

    // The mutexes a guard declaration (lock_guard, unique_lock, shared_lock,
    // scoped_lock) locks; `blocking` false for try_to_lock, nothing for defer_lock.
    std::vector<std::string> guard_locks(const VarDecl *var, bool &blocking, std::vector<const Expr *> &args) {
        std::vector<std::string> keys;
        blocking = true;
        const auto *record = var->getType()->getAsCXXRecordDecl();
        if (!std_class(record, {"lock_guard", "unique_lock", "shared_lock", "scoped_lock"}) || var->getInit() == nullptr) return keys;
        const auto *make = dyn_cast<CXXConstructExpr>(var->getInit()->IgnoreImplicit());
        if (make == nullptr || make->getNumArgs() == 0) return keys;
        bool scoped = record->getName() == "scoped_lock";
        unsigned count = make->getNumArgs();
        if (!scoped && count >= 2) {
            const auto *tag = make->getArg(1)->getType()->getAsCXXRecordDecl();
            if (tag == nullptr || tag->getIdentifier() == nullptr) return keys;
            if (tag->getName() == "defer_lock_t") return keys;
            if (tag->getName() == "try_to_lock_t") blocking = false;
            else if (tag->getName() == "adopt_lock_t") blocking = false;
            else return keys;   // a timeout: try_lock_for / try_lock_until
            count = 1;
        }
        for (unsigned at = 0; at < count; ++at) {
            const Expr *arg = make->getArg(at);
            std::string key = place_key(arg, true);
            if (key.empty()) continue;
            keys.push_back(key);
            args.push_back(arg);
        }
        return keys;
    }

    // The mutexes held on every path to each statement (a must-analysis over the
    // CFG); calls of other functions are assumed to leave them as they are.
    void step(const CFGElement &element, LockSet &held) {
        if (std::optional<CFGAutomaticObjDtor> gone = element.getAs<CFGAutomaticObjDtor>()) {
            auto known = guards_.find(gone->getVarDecl());
            if (known != guards_.end()) {
                for (const std::string &key : known->second) held.erase(key);
            }
            return;
        }
        std::optional<CFGStmt> item = element.getAs<CFGStmt>();
        if (!item.has_value()) return;
        const Stmt *stmt = item->getStmt();
        if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
            for (const Decl *inner : group->decls()) {
                const auto *var = dyn_cast<VarDecl>(inner);
                if (var == nullptr) continue;
                bool blocking = true;
                std::vector<const Expr *> args;
                std::vector<std::string> keys = guard_locks(var, blocking, args);
                if (keys.empty()) continue;
                guards_[var] = keys;
                for (const std::string &key : keys) held.insert(key);
            }
            return;
        }
        const auto *call = dyn_cast<CallExpr>(stmt);
        if (call == nullptr) return;
        const Expr *object = nullptr;
        int code = sync_call(call, object);
        if (code == 0 || object == nullptr) return;
        if (code == 4 || code == 5) {
            const auto *ref = dyn_cast<DeclRefExpr>(object->IgnoreParenImpCasts());
            const auto *var = ref != nullptr ? dyn_cast<VarDecl>(ref->getDecl()) : nullptr;
            auto known = guards_.find(var);
            if (known == guards_.end()) return;
            for (const std::string &key : known->second) {
                if (code == 4) held.erase(key);
                else held.insert(key);
            }
            return;
        }
        std::string key = isa<CXXMemberCallExpr>(call) ? place_key(object, true) : sync_key(object);
        if (key.empty()) return;
        if (code == 3) held.erase(key);
        else held.insert(key);
    }

    static bool has_locks(const Stmt *body) {
        std::vector<const Stmt *> work{body};
        while (!work.empty()) {
            const Stmt *stmt = work.back();
            work.pop_back();
            if (stmt == nullptr) continue;
            if (isa<LambdaExpr>(stmt)) continue;
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const FunctionDecl *callee = call->getDirectCallee();
                if (callee != nullptr && callee->getIdentifier() != nullptr) {
                    llvm::StringRef name = callee->getName();
                    if (name.contains("lock")) return true;
                }
            }
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *inner : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(inner);
                    const CXXRecordDecl *record = var != nullptr ? var->getType()->getAsCXXRecordDecl() : nullptr;
                    if (std_class(record, {"lock_guard", "unique_lock", "shared_lock", "scoped_lock"})) return true;
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back(child);
        }
        return false;
    }

    void compute_held(const FunctionDecl *fn) {
        held_at_.clear();
        guards_.clear();
        CFG::BuildOptions options;
        options.setAllAlwaysAdd();
        options.AddImplicitDtors = true;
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
        std::deque<const CFGBlock *> queue{&cfg->getEntry()};
        size_t budget = 64 * cfg->getNumBlockIDs() + 64;
        while (!queue.empty() && budget-- > 0) {
            const CFGBlock *block = queue.front();
            queue.pop_front();
            LockSet state;
            if (!entry_state(block, state)) continue;
            for (const CFGElement &element : *block) step(element, state);
            std::optional<LockSet> &slot = exits[block->getBlockID()];
            if (slot.has_value() && *slot == state) continue;
            slot = std::move(state);
            for (const CFGBlock::AdjacentBlock &succ : block->succs()) {
                if (const CFGBlock *next = succ.getReachableBlock()) queue.push_back(next);
            }
        }
        if (!queue.empty()) return;   // not settled: nothing counts as held
        for (const CFGBlock *block : *cfg) {
            LockSet state;
            if (!exits[block->getBlockID()].has_value() || !entry_state(block, state)) continue;
            for (const CFGElement &element : *block) {
                if (std::optional<CFGStmt> item = element.getAs<CFGStmt>()) {
                    auto known = held_at_.find(item->getStmt());
                    if (known == held_at_.end()) {
                        held_at_.emplace(item->getStmt(), state);
                    } else {
                        LockSet both;
                        for (const std::string &key : known->second) {
                            if (state.count(key) > 0) both.insert(key);
                        }
                        known->second.swap(both);
                    }
                }
                step(element, state);
            }
        }
    }

    // How handlers and thrown types are compared: the type without reference and
    // cv-qualifiers, arrays decayed, a class by its qualified name (template
    // arguments left out), a pointer by its pointee without cv-qualifiers and " *".
    std::string catch_name(QualType type) const {
        if (type.isNull()) return "?";
        type = type.getNonReferenceType().getCanonicalType().getUnqualifiedType();
        if (type->isArrayType()) type = context_.getArrayDecayedType(type).getCanonicalType();
        if (type->isFunctionType()) type = context_.getPointerType(type).getCanonicalType();
        PrintingPolicy policy(context_.getLangOpts());
        if (const auto *pointer = type->getAs<PointerType>()) {
            QualType inner = pointer->getPointeeType().getUnqualifiedType();
            if (const auto *record = inner->getAsCXXRecordDecl()) return record->getQualifiedNameAsString() + " *";
            return inner.getAsString(policy) + " *";
        }
        if (const auto *record = type->getAsCXXRecordDecl()) return record->getQualifiedNameAsString();
        return type.getAsString(policy);
    }

    // The names a handler may catch a thrown type by: the type and its public bases.
    std::string thrown_names(QualType type) const {
        type = type.getNonReferenceType().getCanonicalType().getUnqualifiedType();
        if (type->isArrayType()) type = context_.getArrayDecayedType(type).getCanonicalType();
        std::vector<std::string> names{catch_name(type)};
        std::string suffix;
        const CXXRecordDecl *record = type->getAsCXXRecordDecl();
        if (const auto *pointer = type->getAs<PointerType>()) {
            record = pointer->getPointeeType()->getAsCXXRecordDecl();
            suffix = " *";
            if (pointer->getPointeeType()->isObjectType()) names.push_back("void *");
        }
        if (record != nullptr && record->hasDefinition()) {
            std::vector<const CXXRecordDecl *> work{record->getDefinition()};
            std::set<const CXXRecordDecl *> seen;
            while (!work.empty()) {
                const CXXRecordDecl *here = work.back();
                work.pop_back();
                if (!seen.insert(here).second) continue;
                for (const CXXBaseSpecifier &base : here->bases()) {
                    if (base.getAccessSpecifier() != AS_public) continue;
                    const CXXRecordDecl *next = base.getType()->getAsCXXRecordDecl();
                    if (next == nullptr || !next->hasDefinition()) continue;
                    names.push_back(next->getQualifiedNameAsString() + suffix);
                    work.push_back(next->getDefinition());
                }
            }
        }
        std::string out;
        for (const std::string &name : names) out += (out.empty() ? "" : "|") + name;
        return out;
    }

    std::string spec_of(const FunctionDecl *fn) const {
        const auto *proto = fn->getType()->getAs<FunctionProtoType>();
        if (proto == nullptr) return "";
        ExceptionSpecificationType kind = proto->getExceptionSpecType();
        if (kind == EST_Dynamic) {
            std::string out = "throws:";
            bool first = true;
            for (QualType allowed : proto->exceptions()) {
                out += (first ? "" : "|") + catch_name(allowed);
                first = false;
            }
            return out;
        }
        if (isa<CXXDestructorDecl>(fn)) return kind == EST_NoexceptFalse ? "" : "nothrow";
        if (isUnresolvedExceptionSpec(kind)) return "";
        return proto->isNothrow() ? "nothrow" : "";
    }

    static bool rethrows(const Stmt *stmt) {
        std::vector<const Stmt *> work{stmt};
        while (!work.empty()) {
            const Stmt *here = work.back();
            work.pop_back();
            if (here == nullptr || isa<LambdaExpr>(here)) continue;
            if (const auto *raise = dyn_cast<CXXThrowExpr>(here)) {
                if (raise->getSubExpr() == nullptr) return true;
            }
            for (const Stmt *child : here->children()) work.push_back(child);
        }
        return false;
    }

    std::string held_text(const LockSet *held) const {
        std::string out;
        if (held == nullptr) return out;
        for (const std::string &key : *held) out += (out.empty() ? "" : "|") + key;
        return out;
    }

    // Collected per block and written in source order.
    std::vector<std::pair<std::pair<unsigned, unsigned>, std::string>> events_;

    void event(std::string &text, const char *kind, const std::string &target, SourceLocation loc, const Item &item,
               const std::string &extra) {
        (void)text;
        SourceLocation at = sm_.getExpansionLoc(loc);
        unsigned line = at.isValid() ? sm_.getExpansionLineNumber(at) : 0;
        unsigned column = at.isValid() ? sm_.getExpansionColumnNumber(at) : 0;
        std::string line_text = "E;";
        line_text += kind;
        line_text += ";" + target + ";" + std::to_string(line) + ";" + std::to_string(column) + ";" + contexts_[item.handlers] + ";" +
                     held_text(item.held) + ";" + extra + "\n";
        events_.push_back({{line, column}, line_text});
    }

    // The entry a thread start names: thrd_create, pthread_create, std::thread,
    // std::jthread with a function or a lambda.
    std::string thread_entry(const Stmt *stmt) {
        const Expr *entry = nullptr;
        if (const auto *call = dyn_cast<CallExpr>(stmt)) {
            if (library_function(call, {"thrd_create"}) != nullptr && call->getNumArgs() == 3) entry = call->getArg(1);
            else if (library_function(call, {"pthread_create"}) != nullptr && call->getNumArgs() == 4) entry = call->getArg(2);
        } else if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
            const CXXRecordDecl *record = make->getConstructor()->getParent();
            if (std_class(record, {"thread", "jthread"}) && make->getNumArgs() >= 1 && !make->getConstructor()->isCopyOrMoveConstructor()) {
                entry = make->getArg(0);
            }
        }
        if (entry == nullptr) return "";
        const Expr *plain = entry->IgnoreImplicit()->IgnoreParenCasts();
        if (const auto *unary = dyn_cast<UnaryOperator>(plain)) {
            if (unary->getOpcode() == UO_AddrOf) plain = unary->getSubExpr()->IgnoreParenCasts();
        }
        if (const auto *ref = dyn_cast<DeclRefExpr>(plain)) return key_of(dyn_cast<FunctionDecl>(ref->getDecl()));
        if (const auto *lambda = dyn_cast<LambdaExpr>(plain)) return key_of(lambda->getCallOperator());
        return "";
    }

    bool joins(const CallExpr *call) const {
        if (library_function(call, {"thrd_join", "pthread_join"}) != nullptr) return true;
        const auto *member = dyn_cast<CXXMemberCallExpr>(call);
        if (member == nullptr || member->getMethodDecl() == nullptr || member->getMethodDecl()->getIdentifier() == nullptr) return false;
        return member->getMethodDecl()->getName() == "join" && std_class(member->getMethodDecl()->getParent(), {"thread", "jthread"});
    }

    // A scalar object the program can race on.
    bool racy_type(QualType type) const {
        if (type.isNull() || type.isConstQualified() || type->isAtomicType()) return false;
        return type->isScalarType();
    }

    void block(const FunctionDecl *fn, const std::string &key, std::string &text, int depth) {
        text += "F;" + key + ";" + spec_of(fn) + ";" + pos(fn->getLocation()) + "\n";
        held_at_.clear();
        guards_.clear();
        if (has_locks(fn->getBody())) compute_held(fn);
        contexts_.assign(1, "");
        events_.clear();
        std::vector<const LambdaExpr *> lambdas;
        std::vector<Item> work{{fn->getBody(), 0, &empty_set_, 0, 0}};
        while (!work.empty()) {
            Item item = work.back();
            work.pop_back();
            const Stmt *stmt = item.stmt;
            if (stmt == nullptr) continue;
            auto known = held_at_.find(stmt);
            if (known != held_at_.end()) item.held = &known->second;
            if (const auto *lambda = dyn_cast<LambdaExpr>(stmt)) {
                lambdas.push_back(lambda);
                continue;
            }
            if (isa<BlockExpr>(stmt) || isa<UnaryExprOrTypeTraitExpr>(stmt) || isa<CXXNoexceptExpr>(stmt)) continue;
            if (const auto *expr = dyn_cast<Expr>(stmt)) {
                if (isa<DeclRefExpr>(expr->IgnoreParenNoopCasts(context_)) || isa<MemberExpr>(expr->IgnoreParenNoopCasts(context_))) {
                    std::string place = item.access == 2 ? "" : place_key(expr, false);
                    if (!place.empty()) {
                        if (racy_type(expr->getType())) {
                            event(text, item.access == 1 ? "write" : "read", place, expr->getBeginLoc(), item, written(expr));
                        }
                        continue;
                    }
                    if (item.access == 2 && !place_key(expr, false).empty()) continue;
                }
            }
            Item next = item;
            next.access = 0;
            if (const auto *attempt = dyn_cast<CXXTryStmt>(stmt)) {
                std::string inner;
                for (unsigned at = 0; at < attempt->getNumHandlers(); ++at) {
                    const CXXCatchStmt *handler = attempt->getHandler(at);
                    if (rethrows(handler->getHandlerBlock())) continue;
                    std::string name = handler->getExceptionDecl() == nullptr ? "..." : catch_name(handler->getCaughtType());
                    inner += (inner.empty() ? "" : "|") + name;
                }
                const std::string &outer = contexts_[item.handlers];
                if (!outer.empty()) inner += (inner.empty() ? "" : "|") + outer;
                for (unsigned at = 0; at < attempt->getNumHandlers(); ++at) work.push_back({attempt->getHandler(at)->getHandlerBlock(), item.handlers, item.held, item.loops, 0});
                contexts_.push_back(inner);
                next.handlers = static_cast<int>(contexts_.size()) - 1;
                work.push_back({attempt->getTryBlock(), next.handlers, item.held, item.loops, 0});
                continue;
            }
            if (isa<ForStmt>(stmt) || isa<WhileStmt>(stmt) || isa<DoStmt>(stmt) || isa<CXXForRangeStmt>(stmt)) next.loops = item.loops + 1;
            std::string entry = thread_entry(stmt);
            if (!entry.empty()) event(text, "thread", entry, stmt->getBeginLoc(), item, item.loops > 0 ? "repeat" : "");
            if (const auto *raise = dyn_cast<CXXThrowExpr>(stmt)) {
                if (raise->getSubExpr() != nullptr) event(text, "throw", thrown_names(raise->getSubExpr()->getType()), raise->getBeginLoc(), item, "");
            }
            if (const auto *group = dyn_cast<DeclStmt>(stmt)) {
                for (const Decl *inner : group->decls()) {
                    const auto *var = dyn_cast<VarDecl>(inner);
                    if (var == nullptr) continue;
                    bool blocking = true;
                    std::vector<const Expr *> args;
                    std::vector<std::string> keys = guard_locks(var, blocking, args);
                    for (size_t at = 0; at < keys.size(); ++at) {
                        event(text, blocking ? "lock" : "trylock", keys[at], args[at]->getBeginLoc(), item, written(args[at]));
                    }
                }
            }
            if (const auto *call = dyn_cast<CallExpr>(stmt)) {
                const Expr *object = nullptr;
                int code = sync_call(call, object);
                if ((code == 1 || code == 2) && object != nullptr) {
                    std::string mutex = isa<CXXMemberCallExpr>(call) ? place_key(object, true) : sync_key(object);
                    if (!mutex.empty()) event(text, code == 1 ? "lock" : "trylock", mutex, object->getBeginLoc(), item, written(object));
                }
                if (joins(call)) event(text, "join", "", call->getBeginLoc(), item, "");
                const FunctionDecl *callee = call->getDirectCallee();
                if (code == 0 && callee != nullptr && callee->getBuiltinID() == 0 && user_spot(callee->getLocation())) {
                    std::string target = key_of(callee);
                    if (!target.empty()) event(text, "call", target, call->getBeginLoc(), item, "");
                }
                if (const auto *member = dyn_cast<CXXMemberCallExpr>(call)) {
                    // the object of a member call is not read or written by the call itself
                    if (member->getImplicitObjectArgument() != nullptr) {
                        for (const Stmt *child : call->children()) {
                            if (child == member->getCallee()) {
                                const auto *callee_member = dyn_cast<MemberExpr>(member->getCallee()->IgnoreParens());
                                if (callee_member != nullptr) work.push_back({callee_member->getBase(), next.handlers, next.held, next.loops, 2});
                                continue;
                            }
                            work.push_back({child, next.handlers, next.held, next.loops, 0});
                        }
                        continue;
                    }
                }
            }
            if (const auto *make = dyn_cast<CXXConstructExpr>(stmt)) {
                const CXXConstructorDecl *ctor = make->getConstructor();
                if (ctor != nullptr && !ctor->isTrivial() && user_spot(ctor->getLocation())) {
                    std::string target = key_of(ctor);
                    if (!target.empty()) event(text, "call", target, make->getBeginLoc(), item, "");
                }
            }
            if (const auto *unary = dyn_cast<UnaryOperator>(stmt)) {
                if (unary->isIncrementDecrementOp()) {
                    work.push_back({unary->getSubExpr(), next.handlers, next.held, next.loops, 1});
                    continue;
                }
                if (unary->getOpcode() == UO_AddrOf) {
                    work.push_back({unary->getSubExpr(), next.handlers, next.held, next.loops, 2});
                    continue;
                }
            }
            if (const auto *binary = dyn_cast<BinaryOperator>(stmt)) {
                if (binary->isAssignmentOp()) {
                    work.push_back({binary->getRHS(), next.handlers, next.held, next.loops, 0});
                    work.push_back({binary->getLHS(), next.handlers, next.held, next.loops, 1});
                    continue;
                }
            }
            for (const Stmt *child : stmt->children()) work.push_back({child, next.handlers, next.held, next.loops, 0});
        }
        std::stable_sort(events_.begin(), events_.end(), [](const auto &left, const auto &right) { return left.first < right.first; });
        for (const auto &item : events_) text += item.second;
        events_.clear();
        if (depth > 8) return;
        for (const LambdaExpr *lambda : lambdas) {
            const CXXMethodDecl *call = lambda->getCallOperator();
            if (call == nullptr || call->getBody() == nullptr || call->isDependentContext()) continue;
            std::string inner = key_of(call);
            if (!inner.empty()) block(call, inner, text, depth + 1);
        }
    }
};
