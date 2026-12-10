#pragma once

#include <functional>
#include <vector>

#include "ast/Stmt.hpp"
#include "core/Types.hpp"
#include "interpreter/CostModel.hpp"

namespace algosearch {

// Small deterministic virtual machine that executes a Mini-C AST.
//
// Execution state is a fixed number of scalar integer variables plus a
// single integer array (the structured input/output). A step counter is
// incremented for every statement/expression evaluated; exceeding
// `stepLimit` deterministically aborts the run as TIMEOUT instead of
// relying on wall-clock time.
class Interpreter {
public:
    // maxRecursionDepth guards the recursion extension's Call statement
    // (see StmtKind::Call): a hard cap on self-call nesting, independent of
    // stepLimit, because unbounded recursion overflows the real C++ call
    // stack long before a generous stepLimit would flag it as a timeout.
    // Irrelevant (never checked) for any program that never emits Call.
    // seedRecursionBounds: when true, the initial (non-recursive) call also
    // seeds v1=0/v2=n -- the same "lo"/"hi" reserved-variable convention a
    // recursive Call uses (see StmtKind::Call) -- so a divide-and-conquer
    // skeleton's top-level entry is self-similar with every recursive
    // frame instead of needing special-cased code for "am I the outermost
    // call". False (default) reproduces prior behavior exactly: v1/v2 stay
    // ordinary zero-initialized scratch scalars, unchanged for every
    // problem/run that doesn't opt into the recursion extension.
    explicit Interpreter(long stepLimit, long maxRecursionDepth = 200, bool seedRecursionBounds = false)
        : stepLimit_(stepLimit), maxRecursionDepth_(maxRecursionDepth), seedRecursionBounds_(seedRecursionBounds) {}

    // Runs `program` (a Block) with `input` loaded into the array and
    // `numVars` scalar variables (all initialized to 0, except var 0 which
    // is initialized to the array length). On COMPLETED, `output` holds the
    // final array contents. `stepsOut`, when non-null, receives the number
    // of interpreter steps the run actually consumed -- optional (default
    // null, zero cost/behavior change for every existing caller) so a
    // caller that wants a speed signal (see SearchConfig::speedBonusWeight)
    // can have one without every other call site needing to change.
    // `varsOut`, when given, receives the final scalar variables of a run
    // that COMPLETED (left untouched otherwise) -- used by TailFiller to
    // evaluate many candidate tails on one execution of a shared prefix.
    RunStatus run(const Stmt& program, const std::vector<int>& input, int numVars, std::vector<int>& output,
                  long* stepsOut = nullptr, std::vector<int>* varsOut = nullptr) const;

    // Diagnostic/synthesis hook (section 41's hole filling): every time the
    // condition of `site` (an If or While node of the program being run) is
    // about to be evaluated, or `site` (any other statement) is about to run, `onVisit` receives the current scalar
    // variables and array. Off (null) by default; the search's scoring path never sets
    // it, so it costs one pointer comparison per If/While when unused.
    void setConditionTrace(const Stmt* site, std::function<void(const std::vector<int>&, const std::vector<int>&)> onVisit) {
        traceSite_ = site;
        traceFn_ = std::move(onVisit);
    }

    // C semantics under `gcc -fwrapv` for 32-bit int (the superoptimizer
    // prototype's model, see docs/superopt.md): an overflowing multiply wraps
    // instead of being a runtime error. Add/Sub always wrap. Division by
    // zero, INT_MIN / -1 and out-of-range shifts stay runtime errors in both
    // modes (they trap or are undefined in C even with -fwrapv). Off by
    // default: every search reproduces prior behavior exactly.
    void setWrapArithmetic(bool on) { wrapArithmetic_ = on; }

    // Log 221, word64: scalar variables and expressions are 64-bit (Shl/Shr
    // take 0..63, Mul overflow checks/wraps at 64 bits). The array stays int:
    // a read sign-extends, a write keeps the low 32 bits. Off by default: the
    // 32-bit machine runs the original code path unchanged.
    void setWord64(bool on) { word64_ = on; }
    bool word64() const { return word64_; }

    // Weighted dynamic cost (interpreter/CostModel.hpp) of each run, read
    // back with lastCost() on the same thread right after run(). Null (the
    // default) turns accounting off; nothing else about a run changes.
    void setCostModel(const CostModel* model) { costModel_ = model; }
    static long long lastCost() { return lastCost_; }

private:
    template <class W>
    friend RunStatus runWith(const Interpreter&, const Stmt&, const std::vector<int>&, int, std::vector<int>&, long*,
                             std::vector<int>*);
    bool word64_ = false;
    static thread_local long long lastCost_;
    const CostModel* costModel_ = nullptr;
    bool wrapArithmetic_ = false;
    const Stmt* traceSite_ = nullptr;
    std::function<void(const std::vector<int>&, const std::vector<int>&)> traceFn_;
    long stepLimit_;
    long maxRecursionDepth_;
    bool seedRecursionBounds_;
};

}  // namespace algosearch
