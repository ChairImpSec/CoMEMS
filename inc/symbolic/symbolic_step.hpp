#ifndef SYMBOLIC_STEP_HPP
#define SYMBOLIC_STEP_HPP

#include "../function/instruction_v2.hpp"
#include "../annotation_v2/mappings.hpp"


std::vector<SymbolicStepAnnotation> symbolic_step(const NilInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const ALUOneSrcInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const ALUTwoSrcInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const BasicBlockHeaderInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const CallInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const ConditionalBranchInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const LoadInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const LoadDataInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const ReturnInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const StackInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const StoreInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const BranchExchangeInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const UnconditionalJumpInstruction& instruction, const AnnotationTracker& annotation_tracker);
std::vector<SymbolicStepAnnotation> symbolic_step(const VirtualAnnotationInstruction& instruction, const AnnotationTracker& annotation_tracker);


bool evaluate_condition(const ConditionalBranchInstruction& instruction, const AnnotationTracker& annotation_tracker);

int32_t normalize_offset_by_data_width(int32_t offset, uint32_t width = 4);


std::set<GiNaC::ex, GiNaC::ex_is_less> collect_symbols(const GiNaC::ex &expr);
std::set<GiNaC::ex, GiNaC::ex_is_less> collect_symbols_wo_randomness(const GiNaC::ex &expr);
bool expr_contains_symbol(GiNaC::ex expr, GiNaC::symbol symbol);

#endif