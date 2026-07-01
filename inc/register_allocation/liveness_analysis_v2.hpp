#ifndef LIVE_ANALYSIS_V2_HPP
#define LIVE_ANALYSIS_V2_HPP


#include "./live_interval_v2.hpp"
#include <set>
#include <map>

class Function;


class LocalLive
{
    public:
        void live_kill_insert(uint32_t k);
        void live_gen_insert(uint32_t g);
        bool is_in_live_kill(uint32_t k) const;
        std::set<uint32_t> get_live_kill() const;
        std::set<uint32_t> get_live_gen() const;
        void print() const;
    private:
        std::set<uint32_t> m_live_kill;
        std::set<uint32_t> m_live_gen;
};

class GlobalLive
{
    public:
        void live_in_insert(uint32_t i);
        void live_out_insert(uint32_t o);
        void live_out_insert(std::set<uint32_t> o);
        void set_live_in(std::set<uint32_t> i);
        void clear_live_out();
        std::set<uint32_t> get_live_in() const;
        std::set<uint32_t> get_live_out() const;
        void print() const;

    private:
        std::set<uint32_t> m_live_in;
        std::set<uint32_t> m_live_out;
};

struct LivenessAnalysis
{
    explicit LivenessAnalysis(const std::map<uint32_t,LocalLive>& local_live, const std::map<uint32_t,GlobalLive>& global_live, const std::vector<LivenessInterval>& intervals): m_local_live(local_live), m_global_live(global_live), m_intervals(intervals) {}
    std::map<uint32_t,LocalLive> m_local_live;
    std::map<uint32_t,GlobalLive> m_global_live;
    std::vector<LivenessInterval> m_intervals;
};


LivenessAnalysis liveness_analysis(const Function& function);
LivenessAnalysis recompute_liveness_analysis(const Function& function, const std::vector<LivenessInterval>& intervals);
bool operator==(const GlobalLive& lhs, const GlobalLive& rhs);

#endif