#ifndef EVALUATOR_HPP
#define EVALUATOR_HPP

#include "./mappings.hpp"
#include "../register_allocation/live_interval_v2.hpp"
#include "../function/function_v2.hpp"
#include "../parser/sca_config.hpp"
#include "boost/container/stable_vector.hpp"



// create an alias
template <typename T>
using stable_vector = boost::container::stable_vector<T>;

struct VirtualMemory
{
    uint32_t m_elt;
};

struct VirtualRegister
{
    uint32_t m_elt;
};

using Virtual = std::variant<VirtualMemory, VirtualRegister>;

struct IntervalSplitting
{
    explicit IntervalSplitting(const uint32_t virtual_register_of_interval, const uint32_t split_position): m_virtual_register_of_interval(virtual_register_of_interval), m_split_position(split_position) {}
    uint32_t m_virtual_register_of_interval;
    uint32_t m_split_position;
};



struct AtomicProbe
{
    AtomicProbe() = default;
    AtomicProbe(const Change& change)
    {
        std::visit([&](auto& t) {
            using T = std::decay_t<decltype(t)>;
            if constexpr (std::is_same_v<T, ChangedRegister>)
            {
                this->m_annotation = t.m_annotation; 
                this->m_instr_ids = std::vector<uint32_t>{t.m_instr_id};
                this->m_virtuals = std::vector<Virtual>{VirtualRegister(t.m_virtual)};
                this->m_physicals = std::vector<uint32_t>{t.m_physical};
            }
            else if constexpr (std::is_same_v<T, ChangedMemory>)
            {
                this->m_annotation = t.m_annotation; 
                this->m_instr_ids = std::vector<uint32_t>{t.m_instr_id};
                this->m_virtuals = std::vector<Virtual>{VirtualMemory(t.m_virtual)};
                this->m_physicals = std::vector<uint32_t>{t.m_physical};
            }

        }, change);
    }
    AtomicProbe(Virtual v, uint32_t p, uint32_t i) : m_annotation(NilAnnotation()), m_instr_ids(std::vector<uint32_t>{i}), m_virtuals(std::vector<Virtual>{v}), m_physicals(std::vector<uint32_t>{p}) {}

    void print() const
    {
        annotation_utility::print_variant(this->m_annotation);
        for(const auto& m_domain: this->m_domains)
        {
            std::cout << " d_" << m_domain;
        }
        for(const auto& m_virtual: this->m_virtuals)
        {
            std::visit([](const auto& t){
                 using T = std::decay_t<decltype(t)>;

                if constexpr(std::is_same_v<T, VirtualRegister>)
                {
                    std::cout << " v_" << t.m_elt;
                }
                else if constexpr(std::is_same_v<T, VirtualMemory>)
                {
                    std::cout << " m_" << t.m_elt;
                }
                
            }, m_virtual);
        }
        for(const auto& m_instr_id: this->m_instr_ids)
        {
            std::cout << " id_" << m_instr_id;
        }
        std::cout << " clear_instr id ";
        this->m_clear_instr_id.has_value() ? std::cout << this->m_clear_instr_id.value() : std::cout << "NIL";
        std::cout << std::endl;
    }
    variant_annotation m_annotation;
    std::vector<uint32_t> m_instr_ids;
    std::vector<Virtual> m_virtuals;
    std::vector<uint32_t> m_physicals;
    std::set<uint32_t> m_domains;
    std::optional<uint32_t> m_clear_instr_id;
};

struct AtomicClearProbe
{
    explicit AtomicClearProbe(const AtomicProbe& probe) : m_instr_id(probe.m_instr_ids.at(0)), m_virtual(probe.m_virtuals.at(0)), m_physical(probe.m_physicals.at(0)) {}
    explicit AtomicClearProbe(const Change& change)
    {
        std::visit([&](auto& t) {
            using T = std::decay_t<decltype(t)>;
            if constexpr (std::is_same_v<T, ChangedRegister>)
            {
                this->m_instr_id = t.m_instr_id;
                this->m_virtual = VirtualRegister(t.m_virtual);
                this->m_physical = t.m_physical;
            }
            else if constexpr (std::is_same_v<T, ChangedMemory>)
            {
                this->m_instr_id = t.m_instr_id;
                this->m_virtual = VirtualMemory(t.m_virtual);
                this->m_physical = t.m_physical;
            }

        }, change);
    }
    uint32_t m_instr_id;
    Virtual m_virtual;
    uint32_t m_physical;
    uint32_t m_clear_instr_id;
    bool m_insert_after;
};

enum class mArchProbeType
{
    STANDARD,
    TRANSITION,
    VERTICAL
};

struct mArchProbe
{
    mArchProbeType m_type;
    std::vector<AtomicProbe> m_atomics;
};


void update_probes(std::optional<mArchProbe>& existing, const std::optional<mArchProbe>& incoming);
bool change_is_critical(const Change& change);
bool equal_physical(Change const& a, Change const& b);
bool operator==(AtomicProbe const& a, AtomicProbe const& b);
bool operator==(Virtual const& a, Virtual const& b);
bool operator<(AtomicProbe const& a, AtomicProbe const& b);
bool operator<(Virtual const& a, Virtual const& b);
std::vector<GiNaC::symbol> get_randoms(GiNaC::ex expr);
GiNaC::ex sum_and_cancel_randomness_recursive(const std::vector<GiNaC::ex>& exprs);
void num_shares(std::vector<AtomicProbe>& probes);
std::vector<AtomicProbe> select_leaking_probes(std::vector<AtomicProbe>& probes, uint32_t order);
std::vector<AtomicProbe> is_PINI(std::vector<AtomicProbe>& probes, const uint32_t sca_order, const MASKING_TYPE masking_type, const std::vector<std::string>& input_family_names);
uint32_t get_virtual_elt(const Virtual& v);

class LeakageEvaluatorV2
{
    public:
        LeakageEvaluatorV2(const uint32_t sca_order, const AnnotationTracker& annotation_tracker, std::vector<LivenessInterval>& intervals, const uint32_t last_instr_id, const MASKING_TYPE masking_type, const FunctionInputs& inputs);
        void evaluate();
        std::vector<FunctionInstruction> insert_clears(std::vector<FunctionInstruction>&& instructions) const;
    private:

        class ProbeGenerator {
        public:
            ProbeGenerator(const LeakageEvaluatorV2& eval)
                : evaluator(eval),
                it(eval.m_changes.begin())
            {}

            bool done() const {
                return it == evaluator.m_changes.end();
            }

            std::optional<mArchProbe> next()
            {
                if (done())
                {
                    return std::nullopt;
                }

                std::optional<mArchProbe> probe = std::nullopt;

                // Call evaluator’s existing probe creation methods
                auto vertical     = evaluator.create_vertical(it);
                auto transitional = evaluator.create_transitional(it);
                auto standard     = evaluator.create_standard(it);


                update_probes(probe, vertical);
                update_probes(probe, transitional);
                update_probes(probe, standard);
   

                ++it;
                return probe;
            }

        private:
            const LeakageEvaluatorV2& evaluator;
            boost::container::stable_vector<Change>::const_iterator it;
        };

        // Factory
        ProbeGenerator make_generator() const {
            return ProbeGenerator(*this);
        }

        std::optional<mArchProbe> create_vertical(const boost::container::stable_vector<Change>::const_iterator change) const;
        std::optional<mArchProbe> create_transitional(const stable_vector<Change>::const_iterator change) const;
        std::optional<mArchProbe> create_standard(const stable_vector<Change>::const_iterator change) const;
        AtomicProbe select_to_clear(std::vector<AtomicProbe>& leaking_probes, const AtomicProbe& non_clearing_probe);
        AtomicClearProbe select_to_clear_v2(std::vector<AtomicProbe>& leaking_atomic_probes, std::vector<mArchProbe> current_probes);
        void clear_changes(const AtomicClearProbe& probe);
        void clear_implicit_changes(const AtomicClearProbe& probe);
        void clear_probes(stable_vector<mArchProbe>& probes, const AtomicClearProbe& clear_probe);
        void clear_implicit_probes(stable_vector<mArchProbe>& probes, const AtomicClearProbe& clear_probe);
        void clear_instructions(const AtomicClearProbe& clear_probe);

        uint32_t m_sca_order;
        boost::container::stable_vector<Change> m_changes;
        std::vector<LivenessInterval>& m_intervals; //borrowed by the LivenessAnalysis container
        std::vector<FunctionInstruction> m_clear_instructions;
        uint32_t m_last_instr_id;
        MASKING_TYPE m_masking_type;
        FunctionInputs m_function_inputs;

};


#endif