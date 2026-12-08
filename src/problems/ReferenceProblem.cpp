#include "problems/ReferenceProblem.hpp"

#include <algorithm>
#include <climits>
#include <fstream>
#include <mutex>
#include <sstream>
#include <stdexcept>

#include "ast/Stmt.hpp"
#include "core/Random.hpp"
#include "problems/ArrayInstances.hpp"

namespace algosearch {

namespace {

// Log 210: the integer constants of a program (comparisons against '\\',
// 0xe2, ...), for dictionary inputs.
void collectConstants(const Expr* e, std::vector<int>& out) {
    if (!e) return;
    if (e->kind == ExprKind::IntConst) out.push_back(e->intValue);
    collectConstants(e->lhs.get(), out);
    collectConstants(e->rhs.get(), out);
}
void collectConstants(const Stmt& s, std::vector<int>& out) {
    for (const Expr* e : {s.valueExpr.get(), s.indexExpr.get(), s.indexExpr2.get(), s.cond.get()}) collectConstants(e, out);
    for (const auto& b : s.body) collectConstants(*b, out);
    for (const auto& b : s.elseBody) collectConstants(*b, out);
}

}  // namespace

namespace {

constexpr size_t cacheCap = 2'000'000;
constexpr int instancesPerLevel = 40;

const std::vector<int> intEdges = {0,          1,           -1,          2,        -2,       31,
                                   32,         255,         256,         -256,     1 << 16,  (1 << 30),
                                   INT_MAX,    INT_MIN,     INT_MAX - 1, INT_MIN + 1};

}  // namespace

size_t ReferenceProblem::VecHash::operator()(const std::vector<int>& v) const {
    uint64_t h = 1469598103934665603ULL ^ v.size();
    for (int x : v) {
        h ^= static_cast<uint32_t>(x);
        h *= 1099511628211ULL;
    }
    return static_cast<size_t>(h);
}

// Reference runs get a budget of their own (10M by default): the search's
// step limit bounds the candidates, not the specification.
ReferenceProblem::ReferenceProblem(CImport reference, int numVars, uint64_t seed, long referenceStepLimit)
    : reference_(std::move(reference.program)),
      abi_(std::move(reference.abi)),
      numVars_(numVars),
      seed_(seed),
      referenceInterp_(referenceStepLimit) {
    referenceInterp_.setWrapArithmetic(true);
    referenceInterp_.setWord64(abi_.word64);
}

std::vector<int> ReferenceProblem::expandArgs(const std::vector<int>& args, Random* rng, double bigHigh) const {
    if (!rng || bigHigh <= 0.0) return abiExpandArgs(abi_, args);
    return abiExpandArgs(abi_, args, [&](int& hi) {
        if (rng->chance(bigHigh)) hi = rng->uniformInt(INT_MIN, INT_MAX);
        return true;
    });
}

std::vector<int> ReferenceProblem::structuredWide(Random& rng) const {
    if (!abi_.word64 || abi_.kind != CFunctionAbi::Kind::Scalars) return {};
    bool anyWide = false;
    for (int s : abi_.paramSlots) anyWide |= s == 2;
    if (!anyWide) return {};
    auto u64 = [&] { return static_cast<unsigned long long>(rng.engine()()); };
    auto edge = [&]() -> unsigned long long {
        static const unsigned long long e[] = {0ULL, 1ULL, ~0ULL, 2ULL, 1ULL << 31, 1ULL << 32, (1ULL << 32) - 1,
                                               (1ULL << 32) + 1, 1ULL << 63, (1ULL << 63) - 1, (1ULL << 63) + 1};
        switch (rng.uniformInt(0, 4)) {
            case 0: return e[rng.uniformInt(0, static_cast<int>(sizeof e / sizeof e[0]) - 1)];
            case 1: return 1ULL << rng.uniformInt(0, 63);
            case 2: return u64() >> rng.uniformInt(0, 63);  // any magnitude
            case 3: return static_cast<unsigned long long>(static_cast<long long>(rng.uniformInt(-1000, 1000)));
            default: return u64();
        }
    };
    unsigned long long base = edge();
    std::vector<int> out;
    for (size_t i = 0; i < abi_.params.size(); ++i) {
        bool wide = i < abi_.paramSlots.size() && abi_.paramSlots[i] == 2;
        if (!wide) {
            out.push_back(rng.chance(0.5) ? static_cast<int>(edge()) : rng.uniformInt(-1000, 1000));
            continue;
        }
        unsigned long long v;
        switch (rng.uniformInt(0, 6)) {
            case 0: v = base; break;
            case 1: v = base + static_cast<unsigned long long>(static_cast<long long>(rng.uniformInt(-2, 2))); break;
            case 2: v = base * static_cast<unsigned long long>(static_cast<long long>(rng.uniformInt(-9, 9))); break;
            case 3: v = base * static_cast<unsigned long long>(static_cast<unsigned>(rng.engine()())); break;
            case 4: v = base << rng.uniformInt(0, 63); break;
            case 5: v = base >> rng.uniformInt(0, 63); break;
            default: v = edge(); break;
        }
        out.push_back(static_cast<int>(static_cast<unsigned>(v)));
        out.push_back(static_cast<int>(static_cast<unsigned>(v >> 32)));
    }
    while (out.size() < static_cast<size_t>(abi_.inputSlots)) out.push_back(0);
    return out;
}

std::vector<std::vector<int>> ReferenceProblem::expandAll(std::vector<std::vector<int>> in, Random* rng,
                                                          double bigHigh) const {
    for (auto& a : in) a = expandArgs(a, rng, bigHigh);
    return in;
}

std::unique_ptr<ReferenceProblem> ReferenceProblem::fromFile(const std::string& path, const std::string& func,
                                                             int numVars, uint64_t seed) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot read " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return std::make_unique<ReferenceProblem>(importCFunction(ss.str(), func), numVars, seed);
}

int ReferenceProblem::numVars() const { return std::max(numVars_, abi_.numVars); }

int ReferenceProblem::magnitude(int level) {
    if (level >= 30) return INT_MAX;
    return static_cast<int>((1LL << (std::max(level, 0) + 1)) - 1);
}

ReferenceProblem::Run ReferenceProblem::reference(const std::vector<int>& input) const {
    {
        std::shared_lock lock(cacheMutex_);
        auto it = cache_.find(input);
        if (it != cache_.end()) return it->second;
    }
    // Interpreter::run uses one thread-local environment; this is never
    // called while a candidate run is in flight on the same thread (callers
    // classify a run only after it returned), so sharing it is safe.
    std::vector<int> out;
    Run r;
    long steps = 0;
    if (referenceInterp_.run(*reference_, input, abi_.numVars, out, &steps) == RunStatus::COMPLETED) {
        r.result = abiResult(abi_, out);
        r.steps = steps;
    }
    std::unique_lock lock(cacheMutex_);
    if (cache_.size() < cacheCap) cache_.emplace(input, r);
    return r;
}

std::optional<std::vector<int>> ReferenceProblem::expected(const std::vector<int>& input) const {
    return reference(input).result;
}

long ReferenceProblem::referenceSteps(const std::vector<int>& input) const { return reference(input).steps; }

std::vector<Instance> ReferenceProblem::toInstances(const std::vector<std::vector<int>>& inputs) const {
    std::vector<Instance> out;
    for (const auto& in : inputs) {
        if (std::find_if(out.begin(), out.end(), [&](const Instance& i) { return i.input == in; }) != out.end())
            continue;
        std::optional<std::vector<int>> e = expected(in);
        if (e) out.push_back({in, *e});
    }
    return out;
}

std::vector<std::vector<int>> ReferenceProblem::scalarGrid(int lo, int hi) const {
    std::vector<std::vector<int>> out;
    size_t k = abi_.params.size();
    std::vector<int> cur(k, lo);
    for (;;) {
        out.push_back(cur);
        size_t i = 0;
        while (i < k && cur[i] == hi) cur[i++] = lo;
        if (i == k) return out;
        ++cur[i];
    }
}

std::vector<Instance> ReferenceProblem::generateInstances(int level) const {
    Random rng(seed_ + static_cast<uint64_t>(level) * 1000003ULL);
    std::vector<std::vector<int>> inputs;
    if (abi_.kind == CFunctionAbi::Kind::Array) {
        int n = level;
        // n = 0 is a valid C call (log 188: a candidate looping on `v1 - v0`
        // instead of `v1 < v0` read past an empty array); level 1 tests it.
        if (n == 1) inputs.push_back({});
        if (n <= 4) {
            for (auto& a : allArraysOver(n, -1, 2)) inputs.push_back(a);
        } else {
            inputs = randomArraysOver(n, -1, 2, instancesPerLevel / 2, seed_ + static_cast<uint64_t>(n));
        }
        for (auto& a : randomArraysOver(n, -n - 2, n + 2, instancesPerLevel / 2, seed_ + 7919ULL * n)) inputs.push_back(a);
        for (auto& a : generateStructuralArrays(n, seed_, 1, 4)) inputs.push_back(a);
        // Log 210: byte/short buffers are compared against character
        // constants that small random values never reach (a candidate that
        // ignored "\\\n" won at 4.2x). Half of these arrays draw each element
        // from the reference's constants (and their neighbours), as a
        // dictionary fuzzer does; int arrays keep their inputs unchanged.
        if (abi_.structFields == 0 && abi_.pointee != "int" && n > 0) {
            std::vector<int> dict;
            collectConstants(*reference_, dict);
            std::vector<int> words;
            for (int c : dict)
                for (int d : {c - 1, c, c + 1})
                    if (d >= -128 && d <= 255) words.push_back(d);
            std::sort(words.begin(), words.end());
            words.erase(std::unique(words.begin(), words.end()), words.end());
            if (!words.empty()) {
                for (int i = 0; i < instancesPerLevel; ++i) {
                    std::vector<int> a(static_cast<size_t>(n));
                    for (auto& x : a)
                        x = rng.uniformInt(0, 9) < 7 ? words[static_cast<size_t>(rng.uniformInt(0, static_cast<int>(words.size()) - 1))]
                                                     : rng.uniformInt(-128, 255);
                    inputs.push_back(std::move(a));
                }
            }
        }
        return toInstances(inputs);
    }
    int m = magnitude(level);
    size_t k = abi_.params.size();
    double gridSize = 1.0;
    for (size_t i = 0; i < k; ++i) gridSize *= 2.0 * m + 1.0;
    if (gridSize <= 81) return toInstances(expandAll(scalarGrid(-m, m)));
    // Values near the bounds and powers of two inside the range, then
    // uniform samples, so a level is not won by small values alone.
    std::vector<int> special = {0, 1, -1, m, -m, m - 1, -m + 1};
    for (int p = 2; p > 0 && p <= m; p *= 2) {
        special.push_back(p);
        special.push_back(-p);
        if (p > INT_MAX / 2) break;
    }
    if (level >= 30) special.push_back(INT_MIN);
    // Every special value appears at least once (rotating over the
    // argument positions), then random combinations of them.
    for (size_t s = 0; s < special.size(); ++s) {
        std::vector<int> args(k);
        for (size_t j = 0; j < k; ++j)
            args[j] = j == s % k ? special[s]
                                 : special[static_cast<size_t>(rng.uniformInt(0, static_cast<int>(special.size()) - 1))];
        inputs.push_back(args);
    }
    for (int i = 0; i < instancesPerLevel / 2; ++i) {
        std::vector<int> args(k);
        for (auto& a : args) a = special[static_cast<size_t>(rng.uniformInt(0, static_cast<int>(special.size()) - 1))];
        inputs.push_back(args);
    }
    for (int i = 0; i < instancesPerLevel; ++i) {
        std::vector<int> args(k);
        for (auto& a : args) a = rng.uniformInt(-m, m);
        inputs.push_back(args);
    }
    inputs = expandAll(std::move(inputs), &rng, level >= 8 ? 0.25 : 0.0);
    if (level >= 8)  // log 221b: related 64-bit arguments
        for (int i = 0; i < instancesPerLevel / 2; ++i)
            if (auto w = structuredWide(rng); !w.empty()) inputs.push_back(std::move(w));
    return toInstances(inputs);
}

std::string ReferenceProblem::describeLevel(int level) const {
    if (abi_.kind == CFunctionAbi::Kind::Array) return "N = " + std::to_string(level) + " (array length)";
    return "arguments in [-" + std::to_string(magnitude(level)) + ", " + std::to_string(magnitude(level)) + "]";
}

std::vector<Instance> ReferenceProblem::generateAdversarialInstances(int level) const {
    Random rng(seed_ + 999983ULL + static_cast<uint64_t>(level) * 7919ULL);
    std::vector<std::vector<int>> inputs;
    if (abi_.kind == CFunctionAbi::Kind::Array) {
        int n = level;
        inputs = generateStructuralArrays(n, seed_, 2, 8);
        for (int i = 0; i < 10; ++i) {
            std::vector<int> a(static_cast<size_t>(n));
            for (auto& x : a) x = rng.chance(0.5) ? intEdges[rng.uniformInt(0, static_cast<int>(intEdges.size()) - 1)]
                                                  : rng.uniformInt(INT_MIN, INT_MAX);
            inputs.push_back(a);
        }
        return toInstances(inputs);
    }
    // Scalars: the whole int range, whatever the level.
    size_t k = abi_.params.size();
    for (int i = 0; i < 40; ++i) {
        std::vector<int> args(k);
        for (auto& a : args)
            a = rng.chance(0.5) ? intEdges[rng.uniformInt(0, static_cast<int>(intEdges.size()) - 1)]
                                : rng.uniformInt(INT_MIN, INT_MAX);
        inputs.push_back(args);
    }
    inputs = expandAll(std::move(inputs), &rng, 0.5);
    for (int i = 0; i < 40; ++i)  // log 221b: related 64-bit arguments
        if (auto w = structuredWide(rng); !w.empty()) inputs.push_back(std::move(w));
    return toInstances(inputs);
}

std::vector<std::vector<int>> ReferenceProblem::exhaustiveInputs(int n) const {
    if (abi_.kind == CFunctionAbi::Kind::Array) {
        if (n > 5) return {};
        return allArraysOver(n, -2, 2);
    }
    // Scalar functions have one input size (their arity); verifyGeneralization
    // walks n = 1, 2, ... until an empty list, so everything is returned at
    // n = 1. The grid shrinks with the arity to stay near 40k inputs.
    if (n != 1) return {};
    size_t k = abi_.params.size();
    int r = k == 1 ? 1024 : k == 2 ? 64 : k == 3 ? 16 : 4;
    // Only the reference's domain (log 192: musl's days_in_month shifts by
    // m - 1, undefined outside m in 1..32; a candidate failing exactly where
    // the reference fails is not a generalization failure).
    std::vector<std::vector<int>> grid = expandAll(scalarGrid(-r, r)), in;
    for (auto& g : grid)
        if (expected(g)) in.push_back(std::move(g));
    return in;
}

bool ReferenceProblem::isSolution(const std::vector<int>& input, const std::vector<int>& output) const {
    std::optional<std::vector<int>> e = expected(input);
    if (!e) return true;  // outside the reference's domain
    if (output.size() != input.size()) return false;
    return abiResult(abi_, output) == *e;
}

double ReferenceProblem::partialScore(const std::vector<int>& input, const std::vector<int>& output) const {
    std::optional<std::vector<int>> e = expected(input);
    if (!e) return 1.0;
    if (output.size() != input.size()) return 0.0;
    std::vector<int> got = abiResult(abi_, output);
    if (got == *e) return 1.0;
    // Void array functions: fraction of positions already right. A single
    // int result gets no partial credit (no distance is meaningful for every
    // function).
    if (abi_.returnsValue || e->empty()) return 0.0;
    size_t same = 0;
    for (size_t i = 0; i < e->size(); ++i) same += got[i] == (*e)[i];
    return 0.99 * static_cast<double>(same) / static_cast<double>(e->size());
}

Instance ReferenceProblem::generateBenchmarkInstance(int n, uint64_t seed) const {
    Random rng(seed ^ (static_cast<uint64_t>(n) * 0x9e3779b97f4a7c15ULL));
    std::vector<int> input;
    if (abi_.kind == CFunctionAbi::Kind::Array) {
        input.resize(static_cast<size_t>(std::max(n, 1)));
        for (auto& x : input) x = rng.uniformInt(-n, n);
    } else {
        // n is the magnitude of the arguments (as for gcd / is_prime).
        input.resize(abi_.params.size());
        for (auto& x : input) x = rng.uniformInt(std::max(1, n / 2), std::max(1, n));
        input = expandArgs(input);
    }
    std::optional<std::vector<int>> e = expected(input);
    return {input, e ? *e : std::vector<int>{}};
}

}  // namespace algosearch
