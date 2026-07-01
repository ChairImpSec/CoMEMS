#include "../../inc/annotation_v2/evaluator.hpp"
#include <cassert>
#include "../../inc/function/operand_v2.hpp"
#include "../../inc/function/architectural_constraints/Armv6m.hpp"
#include <variant>
#include "../../inc/symbolic/symbolic_step.hpp"
#include <unordered_set>
#include <queue>

bool single_probe_is_memory(const AtomicProbe& probe);
bool single_probe_is_hidden_register(const AtomicClearProbe& probe);
bool single_probe_is_hidden_register(const AtomicProbe& probe);
void set_atomic_annotation(AtomicProbe& probe, const GiNaC::ex& expr);
GiNaC::ex remove_even_numeric_terms(const GiNaC::ex& expr);
std::vector<GiNaC::symbol> get_additive_randoms(GiNaC::ex expr);
std::set<uint32_t> num_shares_as_set(const std::vector<AtomicProbe>& probes);
bool is_randomness_symbol(const GiNaC::symbol& s);
void elimination(std::vector<AtomicProbe>& probe, const MASKING_TYPE masking_type, const std::optional<GiNaC::symbol>& compress_random = std::nullopt);
GiNaC::ex flatten_odd_numeric_terms(const GiNaC::ex& expr);
bool is_add_random(GiNaC::ex expr, GiNaC::symbol r);

LeakageEvaluatorV2::LeakageEvaluatorV2(const uint32_t sca_order, const AnnotationTracker& annotation_tracker, std::vector<LivenessInterval>& intervals, const uint32_t last_instr_id, const MASKING_TYPE masking_type, const FunctionInputs& inputs) : m_sca_order(sca_order), m_intervals(intervals), m_last_instr_id(last_instr_id), m_masking_type(masking_type), m_function_inputs(inputs)
{
    auto changes = annotation_tracker.changes()
    | std::views::transform([intervals](auto t) -> Change
    {
        if(std::holds_alternative<ChangedMemory>(t))
        {
            ChangedMemory mem = std::get<ChangedMemory>(t);

            return mem.with_physical(mem.m_virtual);
        }
        else if(std::holds_alternative<ChangedRegister>(t))
        {

            ChangedRegister reg = std::get<ChangedRegister>(t);

            auto it_interval = std::find_if(intervals.cbegin(), intervals.cend(), [reg](const auto& interval){
                return (interval.get_virtual_register() == reg.m_virtual) && (interval.covers(reg.m_instr_id) || interval.is_use_point(reg.m_instr_id));
            });

            //these are special registers that have been inserted after register allocation and might not be caught by the liveness analysis
            if(it_interval == intervals.cend())
            {
                if(reg.m_virtual == VIRTUAL_R13_REGISTER_NUMBER)
                {
                    return reg.with_physical(R13);
                }
                else if(reg.m_virtual == VIRTUAL_LOAD_SHADOW_REGISTER)
                {
                    return reg.with_physical(R16);
                }
                else if(reg.m_virtual == VIRTUAL_STORE_SHADOW_REGISTER)
                {
                    return reg.with_physical(R17);
                }
                else if(reg.m_virtual == VIRTUAL_LOAD_STORE_SHADOW_REGISTER)
                {
                    return reg.with_physical(R18);
                }
                else if(reg.m_virtual == VIRTUAL_SP_REGISTER_NUMBER)
                {
                    return reg.with_physical(R7);
                }
                else
                {
                    assert(false);
                }
            }
            return reg.with_physical(it_interval->get_hard_register());

        }
        else
        {
            assert(false);
        }
    });

    std::ranges::copy(changes, std::back_inserter(this->m_changes));
}

void LeakageEvaluatorV2::evaluate()
{
    try
    {
        std::vector<std::string> family_names;
        for(const auto& input_name: this->m_function_inputs.m_names)
        {
            family_names.emplace_back(input_name + "_");
        }

        auto probe_generator = this->make_generator();

        stable_vector<mArchProbe> probes;
        probes.reserve(200);

        while(!probe_generator.done())
        {
            std::optional<mArchProbe> new_probe = probe_generator.next();

            if(!new_probe.has_value())
            {
                continue;
            }

            probes.emplace_back(new_probe.value());

            //we exclude the last inserted probe as this should always be included in the combinations
            std::vector<bool> select(probes.size() - 1, false);
            if(select.size() < (this->m_sca_order - 1))
            {
                std::fill(select.begin(), select.end(), true);
            }
            else
            {
                std::fill(select.begin(), select.begin() + this->m_sca_order - 1, true);
            }
            std::vector<mArchProbe> current_probes; //is the sum of all selected probes
            current_probes.reserve(this->m_sca_order);
            std::vector<AtomicProbe> leaking_atomic_probes; //is a subset of current_probes
            leaking_atomic_probes.reserve(100);
            do {

                do
                {
                    //select d-1 previous probes
                    for (size_t i = 0; i < probes.size() - 1; ++i) {
                        if (select[i]) 
                        {
                            current_probes.emplace_back(probes.at(i));
                        }
                    }
                    
                    //insert the new probe

                    //flatten current probes to vector of atomic probes: for detection of PINI it is not necessary to distinguish between mArchProbe types, this is only important for the clearing
                    std::vector<AtomicProbe> current_atomic_probes;
                    for(const auto& current_probe: current_probes)
                    {
                        current_atomic_probes.insert(current_atomic_probes.end(), current_probe.m_atomics.begin(), current_probe.m_atomics.end());
                    }

                    leaking_atomic_probes = is_PINI(current_atomic_probes, this->m_sca_order, this->m_masking_type, family_names);

                    if(leaking_atomic_probes.empty())
                    {
                        current_probes.clear();
                        break;
                    }

                    AtomicClearProbe probe_to_clear = this->select_to_clear_v2(leaking_atomic_probes, current_probes);
                    this->clear_changes(probe_to_clear);
                    this->clear_implicit_changes(probe_to_clear);
                    this->clear_probes(probes, probe_to_clear);
                    this->clear_implicit_probes(probes, probe_to_clear);
                    this->clear_instructions(probe_to_clear);
                    current_probes.clear();

                } while(!leaking_atomic_probes.empty());   //for every violation within a single combination

            } while (std::prev_permutation(select.begin(), select.end()));
        }

        //critical annotations in the register file and on the stack must be cleared at the end of a function, i.e. right before the epilog
        //therefore we check the last annotation of each register and stack address and if its critical we insert a clear instruction
        auto it = this->m_changes.rbegin();
        std::set<uint32_t> visited_memories;
        while(true)
        {
            it = std::find_if(it, this->m_changes.rend(), [](const auto& change){
                return std::visit([](const auto& c){
                    using T = std::decay_t<decltype(c)>;
                    if(std::is_same_v<T, ChangedMemory>)
                    {
                        return true;
                    }

                    return false;
                },change);
            });

            if(it == this->m_changes.rend())
            {
                break;
            }

            AtomicClearProbe probe = AtomicClearProbe(*it);

            if(visited_memories.find(probe.m_physical) != visited_memories.end())
            {
                it = std::next(it);
                continue;
            }
            visited_memories.insert(probe.m_physical);
            
            if(!change_is_critical(*it))
            {
                it = std::next(it);
                continue;
            }

            probe.m_clear_instr_id = this->m_last_instr_id + 1;
            this->clear_instructions(probe);

            //this clear instruction will be a store thus we can clean also the VIRTUAL_STORE and VIRTUAL_LOAD_STORE hidden registers
            ChangedRegister hidden_store = ChangedRegister(VIRTUAL_STORE_SHADOW_REGISTER, this->m_last_instr_id, NilAnnotation());
            hidden_store = hidden_store.with_physical(R17);
            this->m_changes.emplace_back(ChangedRegister(hidden_store));

            ChangedRegister hidden_load_store = ChangedRegister(VIRTUAL_LOAD_STORE_SHADOW_REGISTER, this->m_last_instr_id, NilAnnotation());
            hidden_load_store = hidden_load_store.with_physical(R18);
            this->m_changes.emplace_back(ChangedRegister(hidden_load_store));

            it = std::next(it);

        }
        
        for(uint32_t reg_num = R0; reg_num <= R18; ++reg_num)
        {

            if((reg_num >= R4) && (reg_num <= R15))
            {
                continue;
            }

            it = std::find_if(this->m_changes.rbegin(), this->m_changes.rend(), [reg_num](const auto& change){
                return std::visit([reg_num](const auto& c){
                    using T = std::decay_t<decltype(c)>;
                    if(std::is_same_v<T, ChangedRegister>)
                    {
                        return c.m_physical == reg_num;
                    }

                    return false;
                },change);
            });

            if(it == this->m_changes.rend())
            {
                continue;
            }

            if(!change_is_critical(*it))
            {
                continue;
            }

            AtomicClearProbe probe_to_clear = AtomicClearProbe(*it);
            probe_to_clear.m_clear_instr_id = this->m_last_instr_id + 1;

            this->clear_instructions(probe_to_clear);
        }
    }
    catch(const IntervalSplitting& e) //rethrow to let caller handle restart logic
    {
        throw e;
    }
}

std::vector<FunctionInstruction> LeakageEvaluatorV2::insert_clears(std::vector<FunctionInstruction>&& instructions) const
{
    for(const auto& clear_instruction: this->m_clear_instructions)
    {
        assert(clear_instruction.m_instruction_id % 2 == 1);
        auto it = std::find_if(instructions.begin(), instructions.end(), [id = clear_instruction.m_instruction_id + 1](const auto& instr){return instr.m_instruction_id == id;});
        instructions.insert(it, clear_instruction);
    }

    return std::move(instructions);
}

std::optional<mArchProbe> LeakageEvaluatorV2::create_vertical(const stable_vector<Change>::const_iterator change) const
{
    if(std::holds_alternative<ChangedMemory>(*change))
    {
        return std::nullopt;
    }

    if(!change_is_critical(*change))
    {
        return std::nullopt;
    }

    ChangedRegister change_reg = std::get<ChangedRegister>(*change);

    if((change_reg.m_virtual == VIRTUAL_LOAD_SHADOW_REGISTER) ||
    (change_reg.m_virtual == VIRTUAL_STORE_SHADOW_REGISTER) ||
    (change_reg.m_virtual == VIRTUAL_LOAD_STORE_SHADOW_REGISTER))
    {
        return std::nullopt;
    }

    uint32_t change_physical = change_reg.m_physical;
    
    mArchProbe vertical;
    vertical.m_type = mArchProbeType::VERTICAL;
    vertical.m_atomics.reserve(R15);

    auto rev_change = std::make_reverse_iterator(change);
    auto rev_end    = std::make_reverse_iterator(m_changes.cbegin());

    for(uint32_t physical_register_number = 0; physical_register_number < R15; ++physical_register_number)
    {
        if(physical_register_number == change_physical)
        {
            continue;
        }

        //we misuse the Change type to not introduce another physical equal function
        change_reg = change_reg.with_physical(physical_register_number);
        auto physical_change = std::find_if(rev_change, rev_end, [change_reg](const auto& t){
            return equal_physical(t, change_reg);
        });

        if((physical_change != rev_end) && (change_is_critical(*physical_change)))
        {
            vertical.m_atomics.emplace_back(*physical_change);
        }
    }

    // a critical transition is also part of a vertical probe
    auto prev_change = std::find_if(rev_change, rev_end, [change](const auto& t){
        return equal_physical(t, *change);
    });

    if((prev_change != rev_end) && (change_is_critical(*prev_change)))
    {
        vertical.m_atomics.emplace_back(*prev_change);
    }

    vertical.m_atomics.emplace_back(*change);

    if(vertical.m_atomics.size() == 1) //behaves like standard probe
    {
        return std::nullopt;
    }

    return vertical;

}

std::optional<mArchProbe> LeakageEvaluatorV2::create_transitional(const stable_vector<Change>::const_iterator change) const
{
    if(!change_is_critical(*change))
    {
        return std::nullopt;
    }

    auto rev_change = std::make_reverse_iterator(change);
    auto rev_end    = std::make_reverse_iterator(m_changes.cbegin());

    auto prev_change = std::find_if(rev_change, rev_end, [change](const auto& t){
        return equal_physical(t, *change);
    });

    if(prev_change == rev_end)
    {
        return std::nullopt;
    }

    if(!change_is_critical(*prev_change))
    {
        return std::nullopt;
    }

    mArchProbe transition;
    transition.m_type = mArchProbeType::TRANSITION;
    transition.m_atomics.emplace_back(*prev_change);
    transition.m_atomics.emplace_back(*change);

    return transition;

}

std::optional<mArchProbe> LeakageEvaluatorV2::create_standard(const stable_vector<Change>::const_iterator change) const
{
    mArchProbe standard;
    standard.m_type = mArchProbeType::STANDARD;
    if(change_is_critical(*change))
    {
        standard.m_atomics.emplace_back(*change);
        return standard;
    }
    return std::nullopt;
}

void linear_SIS(std::vector<AtomicProbe>& probes, const MASKING_TYPE masking_type)
{
    elimination(probes, masking_type);
    num_shares(probes);
}

void expand_annotations(std::vector<AtomicProbe>& probes)
{

    for(auto& probe: probes)
    {
        GiNaC::ex expr = get_current_expr(probe.m_annotation);
        expr = expr.expand();
        set_atomic_annotation(probe, expr);
    }
}

std::vector<std::pair<GiNaC::ex, GiNaC::ex>> family_factors(const GiNaC::ex &expr, const std::string &prefix, const std::unordered_set<std::string>& extra_family_symbols)
{

    auto is_family_symbol = [](const GiNaC::ex &e, const std::string &pf, const std::unordered_set<std::string>& extra)
    {
        if (!GiNaC::is_a<GiNaC::symbol>(e)) return false;

        const std::string name = GiNaC::ex_to<GiNaC::symbol>(e).get_name();

        return name.starts_with(pf) || extra.count(name);
    };

    std::vector<std::pair<GiNaC::ex, GiNaC::ex>> result;

    std::vector<GiNaC::ex> terms;
    if (GiNaC::is_a<GiNaC::add>(expr)) 
    {
        for (const GiNaC::ex &t : expr)
        {
            terms.push_back(t);
        }
    } 
    else 
    {
        terms.push_back(expr);
    }

    for (const GiNaC::ex &term : terms) {

        GiNaC::ex family_factor = 1;
        GiNaC::ex other_factor  = 1;

        // If term is a product, walk the factors
        if (GiNaC::is_a<GiNaC::mul>(term)) {
            for (const GiNaC::ex &f : term) {
                if (is_family_symbol(f, prefix, extra_family_symbols))
                    family_factor *= f;
                else
                    other_factor *= f;
            }
        } else {
            // Single atom term
            if (is_family_symbol(term, prefix, extra_family_symbols))
                family_factor = term;
            else
                other_factor = term;
        }

        result.emplace_back(family_factor, other_factor);
    }

    return result;
}

std::unordered_map<std::string, std::vector<AtomicProbe>> fact_extract(const AtomicProbe& probe, const std::unordered_map<std::string, std::set<std::string>>& family_name_to_rand, [[maybe_unused]]const std::vector<std::string>& input_family_names)
{

    GiNaC::ex expr = get_current_expr(probe.m_annotation);

    std::unordered_map<std::string, std::vector<AtomicProbe>> result; //family name (input_) to coefficients

    std::unordered_map<std::string, std::vector<std::string>> family_name_to_elementary_names;

    //TODO: add
    for(size_t i = 0; i < input_family_names.size() - 1; ++i)
    {
        family_name_to_elementary_names[input_family_names.at(i)] = std::vector<std::string>{};
    }

    for(const auto& [family_name, rand_names]: family_name_to_rand)
    {
        for(const auto& rand_name: rand_names)
        {
            family_name_to_elementary_names[family_name].emplace_back(rand_name);
        }
    }

    auto elementary_names = collect_symbols(expr)
            | std::views::transform([](const auto& t){return GiNaC::ex_to<GiNaC::symbol>(t);})
            | std::views::filter([](const auto& t){return !(t.get_name().starts_with("comems_randomness"));})
            | std::views::transform([](const auto& t){return t.get_name();});

    for(const auto& elementary_name: elementary_names)
    {
        std::string family_name = elementary_name.substr(0, elementary_name.find_last_of("_") + 1);
        family_name_to_elementary_names[family_name].emplace_back(elementary_name);
    }

    for(const auto& [family_name, elt_names]: family_name_to_elementary_names)
    {
        //to get "1" factor
        GiNaC::ex remaining = expr;

        for(const auto& elementary_name: elt_names)
        {

            //get coefficients of the elementary_name in the expression
            GiNaC::ex coeff = expr.coeff(make_symbol(elementary_name, ""));

            if(!GiNaC::is_zero(coeff))
            {
                AtomicProbe new_probe = probe;
                set_atomic_annotation(new_probe, coeff);
                result[family_name].emplace_back(new_probe);
                remaining -= coeff * make_symbol(elementary_name, "");
                remaining = remaining.expand();
            }
        }
        if(!GiNaC::is_zero(remaining))
        {
            AtomicProbe new_probe = probe;
            set_atomic_annotation(new_probe, remaining);
            result[family_name].emplace_back(new_probe);
        }

    }

    return result;
}

// Collect all symbols occurring anywhere inside the expression e.
static void collect_symbols(const GiNaC::ex& e,
                            std::vector<GiNaC::symbol>& out)
{
    if (GiNaC::is_a<GiNaC::symbol>(e)) {
        out.push_back(GiNaC::ex_to<GiNaC::symbol>(e));
        return;
    }
    for (size_t i = 0; i < e.nops(); ++i)
        collect_symbols(e.op(i), out);
}

// Main function to detect the (symbol ± randomness) pattern.
void rec_identify_refresh_randomness(const GiNaC::ex& expr,
                                     std::unordered_map<std::string, std::set<std::string>>& map)
{
    // Look only at addition nodes (sum of terms)
    if (GiNaC::is_a<GiNaC::add>(expr))
    {
        //if add is symbol + comems_randomness or symbol - comems_randomness we add it to the map
        std::vector<GiNaC::symbol> randoms = get_randoms(expr);

        for(const auto& r: randoms)
        {
            if(!is_add_random(expr, r))
            {
                continue;
            }
            auto non_randomness_symbols = collect_symbols_wo_randomness(expr);
            for(const auto& non_randomness_symbol: non_randomness_symbols)
            {
                std::string name = GiNaC::ex_to<GiNaC::symbol>(non_randomness_symbol).get_name();
                name = name.substr(0, name.find_last_of('_') + 1);
                map[name].insert(r.get_name());
            }
        }

    }

    // Recurse into subexpressions
    for (size_t i = 0; i < expr.nops(); ++i)
    {
        rec_identify_refresh_randomness(expr.op(i), map);
    }
}

std::unordered_map<std::string, std::set<std::string>> identify_refresh_randomness(std::vector<AtomicProbe>& probes)
{
    std::unordered_map<std::string, std::set<std::string>> family_name_to_rand;
    for(const auto& probe: probes)
    {
        GiNaC::ex expr = get_current_expr(probe.m_annotation);

        rec_identify_refresh_randomness(expr, family_name_to_rand);
    }
    return family_name_to_rand;

}

std::vector<GiNaC::symbol> compression_randomness(std::vector<AtomicProbe>& probes)
{
    std::vector<GiNaC::symbol> compression_random;

    auto cmp = [](const GiNaC::symbol& x, const GiNaC::symbol& y) {
        return x.get_name() < y.get_name();
    };

    for(const auto& probe: probes)
    {
        std::vector<GiNaC::symbol> current_additive_randoms = get_additive_randoms(get_current_expr(probe.m_annotation).expand());
        compression_random.insert(compression_random.end(), current_additive_randoms.begin(), current_additive_randoms.end());
    }
    std::sort(compression_random.begin(), compression_random.end(), cmp);
    compression_random.erase(std::unique(compression_random.begin(), compression_random.end()), compression_random.end());

    return compression_random;
}

void nonlinear_SIS(std::vector<AtomicProbe>& probes, const MASKING_TYPE masking_type, const std::vector<std::string>& input_family_names)
{

    auto cmp = [](const GiNaC::symbol& x, const GiNaC::symbol& y) {
        return x.get_name() < y.get_name();
    };

    std::unordered_map<std::string, std::set<std::string>> family_name_to_rand = identify_refresh_randomness(probes);
    expand_annotations(probes);
    std::vector<GiNaC::symbol> compression_randoms = compression_randomness(probes);
    //TODO: add

    for(const auto& compression_random: compression_randoms)
    {
        elimination(probes, masking_type, compression_random);
    }

    std::unordered_map<std::string, std::vector<AtomicProbe>> partial_probes;

    for(auto& probe: probes)
    {
        std::vector<GiNaC::symbol> randoms = get_additive_randoms(get_current_expr(probe.m_annotation));
        std::sort(randoms.begin(), randoms.end(), cmp);
        std::vector<GiNaC::symbol> tmp;
        std::set_intersection(randoms.begin(), randoms.end(), compression_randoms.begin(), compression_randoms.end(), std::back_inserter(tmp));

        if(!tmp.empty())
        {
            continue;
        }

        std::unordered_map<std::string, std::vector<AtomicProbe>> curr_partials = fact_extract(probe, family_name_to_rand, input_family_names);
        for(const auto& [k,v]: curr_partials)
        {
            std::vector<AtomicProbe> partial_probe = partial_probes[k];
            partial_probe.insert(partial_probe.end(), v.begin(), v.end());
            partial_probes[k] = partial_probe;
        }
    }

    probes.clear();
    for(auto& [_, partial_probe]: partial_probes)
    {
        linear_SIS(partial_probe, masking_type);
        probes.insert(probes.end(), partial_probe.begin(), partial_probe.end());
    }

}

bool is_linear(const AtomicProbe& probe)
{
    GiNaC::ex expr = get_current_expr(probe.m_annotation);
    expr = expr.expand();
    std::vector<GiNaC::symbol> randoms = get_randoms(expr);
    
    bool res = std::all_of(randoms.cbegin(), randoms.cend(), [expr](const auto& r)
    {

        if (expr.is_equal(r))
        {
            return true; // avoid matching trivial randomness
        }

        GiNaC::ex pattern = r * GiNaC::wild(0);
        GiNaC::exset matches;
        expr.find(pattern, matches);
        for (const auto& m : matches)
        {
            if (!m.is_equal(r) && !m.is_equal(-r))
            {
                // r is multiplied by something other than ±1
                return false;
            }
        }
        return true;
    });
    return res;
}

bool are_linear(const std::vector<AtomicProbe>& probes)
{
    return std::all_of(probes.cbegin(), probes.cend(), is_linear);
}

std::vector<AtomicProbe> is_PINI(std::vector<AtomicProbe>& probes, const uint32_t sca_order, const MASKING_TYPE masking_type, const std::vector<std::string>& input_family_names)
{
    if(num_shares_as_set(probes).size() <= sca_order)
    {
        return {};
    }

    if(are_linear(probes))
    {
        linear_SIS(probes, masking_type);
    }
    else
    {
        nonlinear_SIS(probes, masking_type, input_family_names);
    }

    return select_leaking_probes(probes, sca_order);
}

AtomicClearProbe LeakageEvaluatorV2::select_to_clear_v2(std::vector<AtomicProbe>& leaking_atomic_probes, std::vector<mArchProbe> current_probes)
{

    //remove atomic probes from current_probes that are not in leaking_atomic_probes
    std::vector<AtomicProbe> flattened_leaking_atomic_probes;
    for(const auto& leaking_atomic_probe: leaking_atomic_probes)
    {
        for (const auto& [m_virtual, m_physical, m_instr_id] : std::views::zip(leaking_atomic_probe.m_virtuals, leaking_atomic_probe.m_physicals, leaking_atomic_probe.m_instr_ids)) 
        {
            flattened_leaking_atomic_probes.emplace_back(AtomicProbe(m_virtual, m_physical, m_instr_id));
        }
    }

    std::sort(flattened_leaking_atomic_probes.begin(), flattened_leaking_atomic_probes.end());
    for(auto& current_probe: current_probes)
    {
        current_probe.m_atomics.erase(
            std::remove_if(current_probe.m_atomics.begin(), current_probe.m_atomics.end() - 1, //ignore the last probe as this must not be cleared and used later
                [flattened_leaking_atomic_probes](const auto& t) {
                    return !std::binary_search(flattened_leaking_atomic_probes.begin(), flattened_leaking_atomic_probes.end(), t);
                }),
            current_probe.m_atomics.end() - 1
        );
    }

    auto vertical_probes = current_probes
    | std::views::filter([](const auto& t){return t.m_type == mArchProbeType::VERTICAL;});

    auto transitional_probes = current_probes
    | std::views::filter([](const auto& t){return t.m_type == mArchProbeType::TRANSITION;});

    if(!transitional_probes.empty())
    {
        //select plain registers
        for(const auto& transitional_probe: transitional_probes)
        {
            if((!single_probe_is_memory(transitional_probe.m_atomics.at(0))) && (!single_probe_is_hidden_register(transitional_probe.m_atomics.at(0))))
            {
                AtomicClearProbe to_clear = AtomicClearProbe(transitional_probe.m_atomics.at(0));
                to_clear.m_instr_id = std::find_if(this->m_intervals.cbegin(), m_intervals.cend(), [to_clear](const auto& interval)
                {
                    return (interval.get_virtual_register() == get_virtual_elt(to_clear.m_virtual));
                })->get_end_use_point() + 1;
                to_clear.m_insert_after = true;

                return to_clear;
            }
        }

        //select hidden registers
        for(const auto& transitional_probe: transitional_probes)
        {
            if(single_probe_is_hidden_register(transitional_probe.m_atomics.at(0)))
            {
                AtomicClearProbe to_clear = AtomicClearProbe(transitional_probe.m_atomics.at(0));
                to_clear.m_clear_instr_id = to_clear.m_instr_id + 1;
                to_clear.m_insert_after = true;

                return to_clear;
            }
        }

        //select memory
        for(const auto& transitional_probe: transitional_probes)
        {
            if(single_probe_is_memory(transitional_probe.m_atomics.at(0)))
            {
                AtomicClearProbe to_clear = AtomicClearProbe(transitional_probe.m_atomics.at(0));
                if(transitional_probe.m_atomics.at(0).m_instr_ids.at(0) == transitional_probe.m_atomics.at(1).m_instr_ids.at(0))
                {
                    to_clear.m_clear_instr_id = to_clear.m_instr_id - 1;
                    to_clear.m_insert_after = false;
                }
                else
                {
                    to_clear.m_clear_instr_id = to_clear.m_instr_id + 1;
                    to_clear.m_insert_after = true;

                }
                return to_clear;
            }
        }
    }

    if(!vertical_probes.empty())
    {
        //select intervals that are not active
        for(const auto& vertical_probe: vertical_probes)
        {

            auto vertical_atomic_non_active = std::find_if(vertical_probe.m_atomics.begin(), vertical_probe.m_atomics.end() - 1, [intervals = this->m_intervals, non_clearing_probe = vertical_probe.m_atomics.back()](const auto& t)
            {
                auto it_interval = std::find_if(intervals.cbegin(), intervals.cend(), [t](const auto& interval){
                    return (interval.get_virtual_register() == get_virtual_elt(t.m_virtuals.at(0))) &&
                    (interval.is_use_point(t.m_instr_ids.at(0))); 
                });
                return !it_interval->covers(non_clearing_probe.m_instr_ids.at(0));
            });

            if(vertical_atomic_non_active != vertical_probe.m_atomics.end() - 1)
            {
                AtomicClearProbe to_clear = AtomicClearProbe(*vertical_atomic_non_active);
                to_clear.m_clear_instr_id = std::find_if(this->m_intervals.cbegin(), m_intervals.cend(), [to_clear](const auto& interval)
                {
                    return (interval.get_virtual_register() == get_virtual_elt(to_clear.m_virtual));
                })->get_end_use_point() + 1;
                to_clear.m_insert_after = true;

                return to_clear; 
            }
        }

        //at this point we have a vertical probe that requires a spill, we choose the interval with the latest use pos
        for(const auto& vertical_probe: vertical_probes)
        {
            //we have to spill, here we choose the interval with the latest use pos
            AtomicProbe to_clear = *std::max_element(vertical_probe.m_atomics.cbegin(), vertical_probe.m_atomics.cend() - 1, [intervals = this->m_intervals, non_clearing_probe = vertical_probe.m_atomics.back()](const auto& lhs, const auto& rhs)
            {
                auto it_interval_lhs = std::find_if(intervals.cbegin(), intervals.cend(), [lhs](const auto& interval){
                    return (interval.get_virtual_register() == get_virtual_elt(lhs.m_virtuals.at(0))) && (interval.is_use_point(lhs.m_instr_ids.at(0))); 
                });

                auto it_interval_rhs = std::find_if(intervals.cbegin(), intervals.cend(), [rhs](const auto& interval){
                    return (interval.get_virtual_register() == get_virtual_elt(rhs.m_virtuals.at(0))) && (interval.is_use_point(rhs.m_instr_ids.at(0))); 
                });

                assert(it_interval_lhs != intervals.cend());
                assert(it_interval_rhs != intervals.cend());

                std::optional<uint32_t> lhs_use_point_after = it_interval_lhs->get_use_point_after_inclusive(non_clearing_probe.m_instr_ids.at(0));
                std::optional<uint32_t> rhs_use_point_after = it_interval_rhs->get_use_point_after_inclusive(non_clearing_probe.m_instr_ids.at(0));
                
                return (lhs_use_point_after.has_value() ? lhs_use_point_after.value() : UINT32_MAX) < (rhs_use_point_after.has_value() ? rhs_use_point_after.value() : UINT32_MAX );
            });

            //we have to split and spill the interval, we throw as we have to redo the evaluation after the interval has been split as previous changes might not have been caught that have been induced by the splitting

            auto interval_to_split = std::find_if(this->m_intervals.begin(), this->m_intervals.end(), [to_clear](const auto& t){return t.get_virtual_register() == get_virtual_elt(to_clear.m_virtuals.at(0));});
            assert(interval_to_split != this->m_intervals.end());

            uint32_t split_position = interval_to_split->get_use_point_before_exclusive(vertical_probe.m_atomics.back().m_instr_ids.at(0)).value() + 1; //split at odd position
            throw IntervalSplitting(interval_to_split->get_virtual_register(), split_position);

        }

    }

    assert(false);
}

// may THROW IntervalSplitting
AtomicProbe LeakageEvaluatorV2::select_to_clear(std::vector<AtomicProbe>& leaking_probes, const AtomicProbe& non_clearing_probe)
{

    std::vector<AtomicProbe> clears;
    clears.reserve(50);

    uint32_t new_instr_id = non_clearing_probe.m_instr_ids.at(0);
    
    for(const auto& probe: leaking_probes)
    {
        for (const auto& [m_virtual, m_physical, m_instr_id] : std::views::zip(probe.m_virtuals, probe.m_physicals, probe.m_instr_ids)) 
        {
            clears.emplace_back(AtomicProbe(m_virtual, m_physical, m_instr_id));
        }
    }

    //we must not clear the newly inserted probe for logical correctness, therefore we remove it, we remove only the first occurrence if the probes only consist of multiple non_clearing_probe s
    auto it = std::find(clears.begin(), clears.end(), non_clearing_probe);
    if (it != clears.end()) 
    {
        clears.erase(it);
    }

    assert(!clears.empty());

    AtomicProbe to_clear;
    /**
     * @brief how to select the clear
     *      1. select intervals that are not active
     *      2. select hidden memory registers
     *      3. select intervals that are active
     *      4. select memory
     */

    auto clear_with_intervals = 
    clears
    | std::views::filter([](const auto& t){return !single_probe_is_memory(t);})
    | std::views::filter([](const auto& t){return !single_probe_is_hidden_register(t);});

    /**
     * @brief CASE 1
     * 
     */

    auto clear_with_intervals_not_active =
    clear_with_intervals
    | std::views::filter([intervals = this->m_intervals, new_instr_id](const auto& t){

        auto it_interval = std::find_if(intervals.cbegin(), intervals.cend(), [t](const auto& interval){
            return (interval.get_virtual_register() == get_virtual_elt(t.m_virtuals.at(0))) &&
            (interval.is_use_point(t.m_instr_ids.at(0))); 
        });
        return !it_interval->covers(new_instr_id);
    });

    if(!clear_with_intervals_not_active.empty())
    {
        to_clear = *clear_with_intervals_not_active.begin();

        //we clear after the last use position thus we set the instr id to the last use position
        to_clear.m_clear_instr_id = std::find_if(this->m_intervals.cbegin(), m_intervals.cend(), [to_clear](const auto& interval)
        {
            return (interval.get_virtual_register() == get_virtual_elt(to_clear.m_virtuals.at(0)));
        })->get_end_use_point() + 1;

        return to_clear;
    }

    /**
     * @brief CASE 2
     * 
     */

    auto clear_hidden_memory_register = 
    clears
    | std::views::filter([](const auto& t){return single_probe_is_hidden_register(t);});

    if(!clear_hidden_memory_register.empty())
    {
        to_clear = *clear_hidden_memory_register.begin();
        to_clear.m_clear_instr_id = to_clear.m_instr_ids.at(0) + 1;
        return to_clear;
    }

    /**
     * @brief CASE 3
     * 
     */

    if(!clear_with_intervals.empty())
    {
        //we have to spill, here we choose the interval with the latest use pos
        to_clear = *std::max_element(clear_with_intervals.cbegin(), clear_with_intervals.cend(), [intervals = this->m_intervals, new_instr_id](const auto& lhs, const auto& rhs)
        {
            auto it_interval_lhs = std::find_if(intervals.cbegin(), intervals.cend(), [lhs](const auto& interval){
                return (interval.get_virtual_register() == get_virtual_elt(lhs.m_virtuals.at(0))) && (interval.is_use_point(lhs.m_instr_ids.at(0))); 
            });

            auto it_interval_rhs = std::find_if(intervals.cbegin(), intervals.cend(), [rhs](const auto& interval){
                return (interval.get_virtual_register() == get_virtual_elt(rhs.m_virtuals.at(0))) && (interval.is_use_point(rhs.m_instr_ids.at(0))); 
            });

            assert(it_interval_lhs != intervals.cend());
            assert(it_interval_rhs != intervals.cend());

            std::optional<uint32_t> lhs_use_point_after = it_interval_lhs->get_use_point_after_inclusive(new_instr_id);
            std::optional<uint32_t> rhs_use_point_after = it_interval_rhs->get_use_point_after_inclusive(new_instr_id);
            
            return (lhs_use_point_after.has_value() ? lhs_use_point_after.value() : UINT32_MAX) < (rhs_use_point_after.has_value() ? rhs_use_point_after.value() : UINT32_MAX );
        });

        //we have to split and spill the interval, we throw as we have to redo the evaluation after the interval has been split as previous changes might not have been caught that have been induced by the splitting

        auto interval_to_split = std::find_if(this->m_intervals.begin(), this->m_intervals.end(), [to_clear](const auto& t){return t.get_virtual_register() == get_virtual_elt(to_clear.m_virtuals.at(0));});
        assert(interval_to_split != this->m_intervals.end());

        uint32_t split_position = interval_to_split->get_use_point_before_exclusive(non_clearing_probe.m_instr_ids.at(0)).value() + 1; //split at odd position
        throw IntervalSplitting(interval_to_split->get_virtual_register(), split_position);

    }

    /**
     * @brief CASE 4
     * 
     */

    auto clear_memory =
    clears 
    | std::views::filter([](const auto& t){return single_probe_is_memory(t);});

    to_clear = *clear_memory.begin();
    if(to_clear == non_clearing_probe)
    {
        to_clear.m_clear_instr_id = to_clear.m_instr_ids.at(0) - 1;
    }
    else
    {
        to_clear.m_clear_instr_id = to_clear.m_instr_ids.at(0) + 1;
    }
    return to_clear;

}

void LeakageEvaluatorV2::clear_implicit_changes(const AtomicClearProbe& probe)
{

    auto is_hidden_register_of_type = [](const AtomicClearProbe& p, const uint32_t hidden_register_number)
    {
        return std::visit([hidden_register_number](const auto& v)
        {
            using T = std::decay_t<decltype(v)>;
            if constexpr(std::is_same_v<T, VirtualRegister>)
            {
                if(v.m_elt == hidden_register_number)
                {
                    return true;
                }
            }
            return false;
        }, p.m_virtual);
    };

    if(!single_probe_is_hidden_register(probe))
    {
        return;
    }

    //a clear on the hidden memory registers effectively clear the other one implicitly. Therefore we add a clear of the respective one as well
    //clear hidden memory load -> at same time also hidden memory load/store
    //clear hidden memory store -> at same time also hidden memory load/store
    //clear hidden memory load/store -> at same time either hidden memory load or hidden memory store
    if(is_hidden_register_of_type(probe, VIRTUAL_LOAD_SHADOW_REGISTER) || is_hidden_register_of_type(probe, VIRTUAL_STORE_SHADOW_REGISTER))
    {
        AtomicClearProbe hidden_load_store_probe = probe;
        hidden_load_store_probe.m_virtual = VirtualRegister(VIRTUAL_LOAD_STORE_SHADOW_REGISTER);
        hidden_load_store_probe.m_physical = R18;
        this->clear_changes(hidden_load_store_probe);
    }
    else if(is_hidden_register_of_type(probe, VIRTUAL_LOAD_STORE_SHADOW_REGISTER))
    {
        AtomicClearProbe hidden_load_probe = probe;
        hidden_load_probe.m_virtual = VirtualRegister(VIRTUAL_LOAD_SHADOW_REGISTER);
        hidden_load_probe.m_physical = R16;
        this->clear_changes(hidden_load_probe);

        AtomicClearProbe hidden_store_probe = probe;
        hidden_store_probe.m_virtual = VirtualRegister(VIRTUAL_STORE_SHADOW_REGISTER);
        hidden_store_probe.m_physical = R17;
        this->clear_changes(hidden_store_probe);
    }

}

void LeakageEvaluatorV2::clear_changes(const AtomicClearProbe& probe)
{

    auto get_next_change = [&](const auto& iter){
        return std::find_if(iter, this->m_changes.end(), [probe](const auto& t){
                    return std::visit([probe](const auto& change, const auto& virtual_probe){
                        using C = std::decay_t<decltype(change)>;
                        using V = std::decay_t<decltype(virtual_probe)>;
                        if((std::is_same_v<C, ChangedRegister> && std::is_same_v<V, VirtualRegister>) || (std::is_same_v<C, ChangedMemory> && std::is_same_v<V, VirtualMemory>))
                        {
                            return (change.m_virtual == virtual_probe.m_elt) && 
                            (change.m_physical == probe.m_physical) && 
                            (change.m_instr_id == probe.m_instr_id); 
                        }

                        return false;
                    }, t, probe.m_virtual);

                });
    };

    auto it = this->m_changes.begin();

    it = get_next_change(it);

    while(it != this->m_changes.end())
    {

        Change cleared = std::visit([probe](auto change) -> Change {
            using T = std::decay_t<decltype(change)>;
            if constexpr (std::is_same_v<T, ChangedRegister> || std::is_same_v<T, ChangedMemory>) 
            {
                change.m_annotation = NilAnnotation();
                if(probe.m_insert_after)
                {
                    change.m_instr_id = change.m_instr_id + 1;
                }
                else
                {
                    change.m_instr_id = change.m_instr_id - 1;
                }
                return change;
            }
            else
            {
                assert(false);
            }
        }, *it);

        if(probe.m_insert_after)
        {
            it = this->m_changes.insert(std::next(it), cleared);
        }
        else
        {
            it = this->m_changes.insert(it, cleared);
            it = std::next(it);
            it = std::next(it);
        }

        it = get_next_change(it);
    }

}

void LeakageEvaluatorV2::clear_probes(stable_vector<mArchProbe>& probes, const AtomicClearProbe& clear_probe)
{
    for(auto& probe: probes)
    {

        //we must not clear standard probes
        if(probe.m_atomics.size() == 1)
        {
            continue;
        }

        for(auto& p: probe.m_atomics)
        {
            if(
            (p.m_virtuals.at(0) == clear_probe.m_virtual) && 
            (p.m_physicals.at(0) == clear_probe.m_physical) && 
            (p.m_instr_ids.at(0) == clear_probe.m_instr_id) 
            )
            {
                p.m_annotation = NilAnnotation(); 
            }
        }
    }
}

void LeakageEvaluatorV2::clear_implicit_probes(stable_vector<mArchProbe>& probes, const AtomicClearProbe& clear_probe)
{
    auto is_hidden_register_of_type = [](const AtomicClearProbe& p, const uint32_t hidden_register_number)
    {
        return std::visit([hidden_register_number](const auto& v)
        {
            using T = std::decay_t<decltype(v)>;
            if constexpr(std::is_same_v<T, VirtualRegister>)
            {
                if(v.m_elt == hidden_register_number)
                {
                    return true;
                }
            }
            return false;
        }, p.m_virtual);
    };

    if(!single_probe_is_hidden_register(clear_probe))
    {
        return;
    }

    if(is_hidden_register_of_type(clear_probe, VIRTUAL_LOAD_SHADOW_REGISTER) || is_hidden_register_of_type(clear_probe, VIRTUAL_STORE_SHADOW_REGISTER))
    {
        AtomicClearProbe hidden_load_store_probe = clear_probe;
        hidden_load_store_probe.m_virtual = VirtualRegister(VIRTUAL_LOAD_STORE_SHADOW_REGISTER);
        hidden_load_store_probe.m_physical = R18;
        this->clear_probes(probes, hidden_load_store_probe);
    }
    else if(is_hidden_register_of_type(clear_probe, VIRTUAL_LOAD_STORE_SHADOW_REGISTER))
    {
        AtomicClearProbe hidden_load_probe = clear_probe;
        hidden_load_probe.m_virtual = VirtualRegister(VIRTUAL_LOAD_SHADOW_REGISTER);
        hidden_load_probe.m_physical = R16;
        this->clear_probes(probes, hidden_load_probe);

        AtomicClearProbe hidden_store_probe = clear_probe;
        hidden_store_probe.m_virtual = VirtualRegister(VIRTUAL_STORE_SHADOW_REGISTER);
        hidden_store_probe.m_physical = R17;
        this->clear_probes(probes, hidden_store_probe);
    }
}

void LeakageEvaluatorV2::clear_instructions(const AtomicClearProbe& clear_probe)
{

    std::visit([&](const auto& v){
        using T = std::decay_t<decltype(v)>;
        InstructionFactory instruction_factory;

        if constexpr(std::is_same_v<T, VirtualRegister>)
        {
            if(v.m_elt == VIRTUAL_LOAD_SHADOW_REGISTER)
            {
                //TODO: we have to ensure that the stack pointer is at this address in the function prolog
                this->m_clear_instructions.emplace_back(FunctionInstruction(instruction_factory.create(MNEMONIC::LOAD, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}), clear_probe.m_clear_instr_id));
            }
            else if((v.m_elt == VIRTUAL_STORE_SHADOW_REGISTER) || (v.m_elt == VIRTUAL_LOAD_STORE_SHADOW_REGISTER))
            {
                this->m_clear_instructions.emplace_back(FunctionInstruction(instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}), clear_probe.m_clear_instr_id));
            }
            else
            {
                this->m_clear_instructions.emplace_back(FunctionInstruction(instruction_factory.create(MNEMONIC::MOV, std::vector<variant_operand>{RegisterOperand(v.m_elt), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER)}), clear_probe.m_clear_instr_id));
            }
        }
        else if(std::is_same_v<T, VirtualMemory>)
        {
            if(clear_probe.m_physical <= ((IMM5 - 1) << 2))
            {
                this->m_clear_instructions.emplace_back(FunctionInstruction(instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(clear_probe.m_physical)}), clear_probe.m_clear_instr_id));
            }
            else if(clear_probe.m_physical <= ((IMM8 - 1) << 2))
            {
                this->m_clear_instructions.emplace_back(FunctionInstruction(instruction_factory.create(MNEMONIC::STORE, std::vector<variant_operand>{RegisterOperand(VIRTUAL_R13_REGISTER_NUMBER), RegisterOperand(VIRTUAL_SP_REGISTER_NUMBER), ConstOperand(clear_probe.m_physical)}), clear_probe.m_clear_instr_id));
            }
            else {
                //need to find a way to clear higher offsets
            }

        }
        else
        {
            assert(false);
        }

    }, clear_probe.m_virtual);

}

void set_atomic_annotation(AtomicProbe& probe, const GiNaC::ex& expr)
{
    probe.m_annotation = std::visit([expr](const auto& ann) -> variant_annotation {
                        using T = std::decay_t<decltype(ann)>;
                        if constexpr (std::is_same_v<T, VariableAnnotation>
                        || std::is_same_v<T, MemoryAnnotation>
                        ) 
                        {
                            return T(Sexpr(expr));
                        }
                        else
                        {
                            return ann;
                        }

                    }, probe.m_annotation);
}

bool has_additive_term_of_symbol(GiNaC::ex expr, const GiNaC::symbol& s)
{
    expr = expr.expand();

    if(GiNaC::is_a<GiNaC::symbol>(expr))
    {
        return expr.is_equal(s);
    }

    // If this node is an addition, check its direct children
    if(GiNaC::is_a<GiNaC::add>(expr)) {
        for (size_t i = 0; i < expr.nops(); ++i) {
            const GiNaC::ex& term = expr.op(i);
            if (term.is_equal(s)) {
                return true;  // found additive term exactly equal to s
            }
            if (term.is_equal(-s)) {
                return true;  // found additive term exactly equal to s
            }
        }
    }

    return false;
}

bool is_add_random(GiNaC::ex expr, GiNaC::symbol r)
{

    if (expr.is_equal(r))
    {
        return true;
    } 
    if (expr.is_equal(-r)) 
    {
        return false;
    }

    if (GiNaC::is_a<GiNaC::add>(expr)) 
    {
        for (const auto& term : expr) 
        {

            if (!term.has(r))
            {
                continue;
            }

            if (term.is_equal(r))
            {
                return true;
            }

            // If it's -s represented as (-1)*s
            if (GiNaC::is_a<GiNaC::mul>(term)) 
            {
                GiNaC::ex coeff = term / r;
                if (GiNaC::is_a<GiNaC::numeric>(coeff)) {
                    int c = GiNaC::ex_to<GiNaC::numeric>(coeff).to_int();
                    if (c == -1)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;

}

void elimination(std::vector<AtomicProbe>& probe, const MASKING_TYPE masking_type, const std::optional<GiNaC::symbol>& compress_random)
{
    for(uint32_t i = 0; i < probe.size(); ++i)
    {
        std::vector<GiNaC::symbol> randoms = get_additive_randoms(get_current_expr(probe.at(i).m_annotation));

        if(randoms.empty())
        {
            continue;
        }
        
        GiNaC::symbol random;
        
        if(compress_random.has_value())
        {
            if(std::find_if(randoms.begin(), randoms.end(), [compress_random](const auto& t){ return t == compress_random.value();}) != randoms.end())
            {
                random = compress_random.value();
            }
            else
            {
                continue;
            }
        }
        else
        {
            random = randoms.at(0);
        }

        for(uint32_t j = 0; j < probe.size(); ++j)
        {
            if(i == j)
            {
                continue;
            }

            if(has_additive_term_of_symbol(get_current_expr(probe.at(j).m_annotation), random)) //p_j contains additive randomness
            {
                //this only substitutes the annotations, not any other field in the struct
                GiNaC::ex substituted_j;
                if(masking_type == MASKING_TYPE::ARITHMETIC)
                {
                    substituted_j = get_current_expr(probe.at(j).m_annotation) - get_current_expr(probe.at(i).m_annotation);
                }
                else if(masking_type == MASKING_TYPE::BOOLEAN)
                {
                    substituted_j = remove_even_numeric_terms(get_current_expr(probe.at(j).m_annotation) + get_current_expr(probe.at(i).m_annotation));
                    substituted_j = flatten_odd_numeric_terms(substituted_j);

                }

                set_atomic_annotation(probe.at(j), substituted_j);

                probe.at(j).m_virtuals.insert(probe.at(j).m_virtuals.end(), probe.at(i).m_virtuals.cbegin(), probe.at(i).m_virtuals.cend());
                probe.at(j).m_instr_ids.insert(probe.at(j).m_instr_ids.end(), probe.at(i).m_instr_ids.cbegin(), probe.at(i).m_instr_ids.cend());
                probe.at(j).m_physicals.insert(probe.at(j).m_physicals.end(), probe.at(i).m_physicals.cbegin(), probe.at(i).m_physicals.cend());
            }
        }

        set_atomic_annotation(probe.at(i), random);

    }
}

std::set<uint32_t> num_shares_as_set(const std::vector<AtomicProbe>& probes)
{
    std::set<uint32_t> num_shares;
    for(auto& probe: probes)
    {
        auto domains_view = collect_symbols(get_current_expr(probe.m_annotation))
            | std::views::transform([](const auto& t){return GiNaC::ex_to<GiNaC::symbol>(t);})
            | std::views::filter([](const auto& t){return !(t.get_name().starts_with("comems_randomness"));})
            | std::views::transform([](const auto& t){
                std::string symbol_name = t.get_name();

                return stoi(symbol_name.substr(symbol_name.find_last_of("_") + 1));});

        std::ranges::copy(domains_view, std::inserter(num_shares, num_shares.end()));
    }
    return num_shares;
}

void num_shares(std::vector<AtomicProbe>& probes)
{

    for(auto& probe: probes)
    {
        auto domains_view = collect_symbols(get_current_expr(probe.m_annotation))
            | std::views::transform([](const auto& t){return GiNaC::ex_to<GiNaC::symbol>(t);})
            | std::views::filter([](const auto& t){return !(t.get_name().starts_with("comems_randomness"));})
            | std::views::transform([](const auto& t){
                std::string symbol_name = t.get_name();

                return stoi(symbol_name.substr(symbol_name.find_last_of("_") + 1));});

        std::ranges::copy(domains_view, std::inserter(probe.m_domains , probe.m_domains.end()));
    }
}

bool is_subset_of(const std::vector<AtomicProbe>& existing,
                  const std::vector<AtomicProbe>& candidate)
{
    return std::all_of(candidate.begin(), candidate.end(),
        [&](AtomicProbe const& a) {
            return std::find(existing.begin(), existing.end(), a) != existing.end();
        });
}

bool exists_superset(const std::vector<AtomicProbe>& existing,
                     const std::vector<AtomicProbe>& incoming)
{

    if (is_subset_of(existing, incoming))
    {
        return true;
    }        
    
    return false;
}

void update_probes(std::optional<mArchProbe>& existing, const std::optional<mArchProbe>& incoming)
{
    if(!incoming.has_value())
    {
        return;
    }

    if(!existing.has_value())
    {
        existing = incoming;
        return;
    }

    if (!exists_superset(existing.value().m_atomics, incoming.value().m_atomics)) {
        existing = incoming;
    }
}

bool change_is_critical(const Change& change)
{
    return std::visit([](const auto& c) { 
        if(annotation_is_critical(c.m_annotation))
        {
            return true;
        }
        return false;
    }, change);
}

bool equal_physical(ChangedMemory const& a, ChangedMemory const& b)
{
    return a.m_physical == b.m_physical;
}

bool equal_physical(ChangedRegister const& a, ChangedRegister const& b)
{
    return a.m_physical == b.m_physical;
}

bool equal_physical(Change const& a, Change const& b)
{
    return std::visit(
        [](auto const& lhs, auto const& rhs) -> bool {
            using L = std::decay_t<decltype(lhs)>;
            using R = std::decay_t<decltype(rhs)>;

            if constexpr (std::is_same_v<L, R>)
                return equal_physical(lhs, rhs);
            else
                return false;  // type mismatch
        },
        a, b
    );
}

std::vector<GiNaC::symbol> get_additive_randoms(GiNaC::ex expr)
{

    expr = expr.expand();

    auto randoms_view =
        collect_symbols(expr) 
        | std::views::transform([](const auto& t) { return GiNaC::ex_to<GiNaC::symbol>(t); })
        | std::views::filter([&](const GiNaC::symbol& s) {
            if (!s.get_name().starts_with("comems_randomness"))
                return false;

            // allowed only if free-standing
            if (expr.is_equal(s))
                return true;

            // or appears as standalone additive term
            if (GiNaC::is_a<GiNaC::add>(expr)) {
                for (const auto& term : expr) {
                    if (term.is_equal(s))
                    {
                        return true;
                    }

                    if (GiNaC::is_a<GiNaC::mul>(term)) {
                        GiNaC::ex ratio = term / s;
                        if (GiNaC::is_a<GiNaC::numeric>(ratio) && GiNaC::ex_to<GiNaC::numeric>(ratio).to_int() == -1)
                        {
                            return true;
                        }
                    }
                }
            }

            return false;
        });
    
    std::vector<GiNaC::symbol> randoms;

    std::ranges::copy(randoms_view, std::back_inserter(randoms));
    return randoms;
}

std::vector<GiNaC::symbol> get_randoms(GiNaC::ex expr)
{
    auto randoms_view = collect_symbols(expr) 
    | std::views::transform([](const auto& t){return GiNaC::ex_to<GiNaC::symbol>(t);})
    | std::views::filter([](const auto& t){return t.get_name().starts_with("comems_randomness");});
                                                
    std::vector<GiNaC::symbol> randoms;

    std::ranges::copy(randoms_view, std::back_inserter(randoms));
    return randoms;
}

// Detect randomness symbols
bool is_randomness_symbol(const GiNaC::symbol& s) {
    return s.get_name().starts_with("comems_randomness_");
}

// Recursively collect additive terms
void collect_terms(const GiNaC::ex& e, std::unordered_set<std::string>& symbol_seen) {
    if (GiNaC::is_a<GiNaC::add>(e)) {
        // If it's a sum, recurse on each operand
        for (size_t i = 0; i < e.nops(); ++i) {
            collect_terms(e.op(i), symbol_seen);
        }
    } 
    else if (GiNaC::is_a<GiNaC::symbol>(e)) {
        // Linear randomness term: XOR behavior
        std::string name = GiNaC::ex_to<GiNaC::symbol>(e).get_name();
        if (symbol_seen.count(name))
        {
            symbol_seen.erase(name); // cancel if already seen
        }
        else
        {
            symbol_seen.insert(name);
        }
    } 
}

// Build final expression after cancellation
GiNaC::ex sum_and_cancel_randomness_recursive(const std::vector<GiNaC::ex>& exprs) {
    std::unordered_set<std::string> symbol_seen;

    GiNaC::ex expr = exprs.at(0) + exprs.at(1);
    collect_terms(expr, symbol_seen);

    GiNaC::ex result = 0;

    // Add remaining randomness symbols
    for (const auto& name : symbol_seen)
    {
        result += make_symbol(name, ""); //GiNaC::symbol(name);
    }

    return result;
}

GiNaC::ex flatten_odd_numeric_terms(const GiNaC::ex& expr)
{

    // If this is an integer, reduce mod 2
    if (GiNaC::is_a<GiNaC::numeric>(expr)) {
        GiNaC::numeric n = GiNaC::ex_to<GiNaC::numeric>(expr);

        if (n.is_integer()) {
            int reduced = (n.to_int() % 2 + 2) % 2;
            return GiNaC::numeric(reduced);
        }
        return expr;  // non-integer numeric stays the same
    }

    // If expression has children, map recursively
    GiNaC::ex new_e = expr.map(flatten_odd_numeric_terms);

    return new_e.expand();
    
}

GiNaC::ex remove_even_numeric_terms(const GiNaC::ex& expr)
{
    GiNaC::ex expanded = expr.expand();
    GiNaC::ex result = 0;

    // Iterate over all additive terms
    for (const auto& term : expanded) {

        bool remove_term = false;

        // Check if the term is a product
        if (GiNaC::is_a<GiNaC::mul>(term)) {
            GiNaC::numeric numeric_coeff = 1;
            bool has_symbol = false;

            // Scan term factors
            for (size_t i = 0; i < term.nops(); ++i) {
                const GiNaC::ex& op = term.op(i);

                if (GiNaC::is_a<GiNaC::numeric>(op)) {
                    numeric_coeff = GiNaC::ex_to<GiNaC::numeric>(op);
                }
                else if (GiNaC::is_a<GiNaC::symbol>(op)) {
                    has_symbol = true;
                }
            }

            // Rule: if term = numeric * symbol and numeric is even → remove
            if (has_symbol &&
                numeric_coeff.is_integer() &&
                numeric_coeff.is_even() &&
                term.is_equal(numeric_coeff * (term / numeric_coeff)))
            {
                remove_term = true;
            }
        }

        // Also handle the simple case: term is numeric * symbol but not a mul
        else if (GiNaC::is_a<GiNaC::symbol>(term)) {
            // treat symbol as 1*symbol → odd → keep
            remove_term = false;
        }

        if (!remove_term)
            result += term;
    }

    return result;
}

std::vector<AtomicProbe> select_leaking_probes(std::vector<AtomicProbe>& probes, uint32_t order)
{
    std::vector<AtomicProbe> leaking_probes;
    leaking_probes.reserve(probes.size());

    const std::size_t TARGET = order + 1;

    struct State {
        std::set<uint32_t> covered;
        std::vector<std::size_t> chosen;
    };

    std::queue<State> q;
    std::vector<State> seen;

    q.push(State{}); // empty state

    while (!q.empty()) {
        State cur = std::move(q.front());
        q.pop();

        for (std::size_t i = 0; i < probes.size(); ++i) {

            // avoid picking the same probe twice
            if (std::find(cur.chosen.begin(), cur.chosen.end(), i) != cur.chosen.end())
            {
                continue;
            }

            State next = cur;
            next.chosen.push_back(i);

            // union domains
            next.covered.insert(
                probes.at(i).m_domains.begin(),
                probes.at(i).m_domains.end()
            );

            // goal reached → minimal by BFS
            if (next.covered.size() >= TARGET) {
                for (auto idx : next.chosen)
                {
                    leaking_probes.emplace_back(probes[idx]);
                }
                return leaking_probes;
            }

            // dominance pruning
            bool dominated = false;
            for (const auto& s : seen) {
                if (std::includes(
                        s.covered.begin(), s.covered.end(),
                        next.covered.begin(), next.covered.end()
                    ) &&
                    s.chosen.size() <= next.chosen.size())
                {
                    dominated = true;
                    break;
                }
            }

            if (!dominated) {
                seen.push_back(next);
                q.push(std::move(next));
            }
        }
    }

    // no solution
    return leaking_probes;

}

bool single_probe_is_memory(const AtomicProbe& probe)
{
    return std::holds_alternative<VirtualMemory>(probe.m_virtuals.at(0));
}

bool single_probe_is_hidden_register(const AtomicClearProbe& probe)
{
    return std::visit([](const auto& t)
    {
        using T = std::decay_t<decltype(t)>;
        if constexpr (std::is_same_v<T, VirtualRegister>) 
        {
            return  (t.m_elt == VIRTUAL_LOAD_SHADOW_REGISTER) ||
                    (t.m_elt == VIRTUAL_STORE_SHADOW_REGISTER) ||
                    (t.m_elt == VIRTUAL_LOAD_STORE_SHADOW_REGISTER);
        }
        return false;

    }, probe.m_virtual);
}

bool single_probe_is_hidden_register(const AtomicProbe& probe)
{
    return std::visit([](const auto& t)
    {
        using T = std::decay_t<decltype(t)>;
        if constexpr (std::is_same_v<T, VirtualRegister>) 
        {
            return  (t.m_elt == VIRTUAL_LOAD_SHADOW_REGISTER) ||
                    (t.m_elt == VIRTUAL_STORE_SHADOW_REGISTER) ||
                    (t.m_elt == VIRTUAL_LOAD_STORE_SHADOW_REGISTER);
        }
        return false;

    }, probe.m_virtuals.at(0));
}

bool operator==(AtomicProbe const& a, AtomicProbe const& b)
{
    return a.m_instr_ids     == b.m_instr_ids &&
           a.m_virtuals      == b.m_virtuals &&
           a.m_physicals     == b.m_physicals;

}

bool operator<(AtomicProbe const& a, AtomicProbe const& b)
{
    return std::tie(a.m_virtuals, a.m_physicals, a.m_instr_ids)
         < std::tie(b.m_virtuals, b.m_physicals, b.m_instr_ids);

}

bool operator==(VirtualMemory const& a, VirtualMemory const& b)
{
    return a.m_elt == b.m_elt;
}

bool operator==(VirtualRegister const& a, VirtualRegister const& b)
{
    return a.m_elt == b.m_elt;
}

bool operator==(Virtual const& a, Virtual const& b)
{
    return std::visit([](auto const& lhs, auto const& rhs) {
        using LHS = std::decay_t<decltype(lhs)>;
        using RHS = std::decay_t<decltype(rhs)>;

        if constexpr (std::is_same_v<LHS, RHS>) {
            return lhs == rhs;   
        } else {
            return false;   
        }
    }, a, b);
}

bool operator<(VirtualMemory const& a, VirtualMemory const& b)
{
    return a.m_elt < b.m_elt;
}

bool operator<(VirtualRegister const& a, VirtualRegister const& b)
{
    return a.m_elt < b.m_elt;
}

bool operator<(Virtual const& a, Virtual const& b)
{
    return std::visit([](auto const& lhs, auto const& rhs) {
        using LHS = std::decay_t<decltype(lhs)>;
        using RHS = std::decay_t<decltype(rhs)>;

        if constexpr (std::is_same_v<LHS, RHS>) {
            return lhs < rhs;   
        } else {
            return false;   
        }
    }, a, b);
}

uint32_t get_virtual_elt(const Virtual& v)
{
    return std::visit([](auto const& elt) {
        return elt.m_elt;
    }, v);
}
