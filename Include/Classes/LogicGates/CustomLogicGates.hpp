#pragma once
#include "Classes/LogicGates/LogicGates.hpp"
#include "Classes/LogicGates/AST/BooleanAlgebraAST.hpp"
#include "Classes/LogicGates/AST/BooleanAlgebraASTTools.hpp"
#include "Classes/LogicGates/BooleanAlgebra/LogicEvaluator.hpp"

template <size_t InputCountTemplate>
class CustomLogicGate : public BaseGate<InputCountTemplate> {
    public:
        explicit BaseGate(string ClassName, array<LogicGate*, InputCountTemplate> Inputs) : LogicGate(ClassName), Inputs(Inputs) {}
        explicit BaseGate(string ClassName) : LogicGate(ClassName) {}
    private:
        bool Cache = false;
        static constexpr int InputCount = InputCountTemplate;
        const vector<Operation> CompiledOperations;
        array<LogicGate*, InputCount> Inputs{};
};