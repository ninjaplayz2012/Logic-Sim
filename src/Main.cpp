#include "Configs.hpp"
#include <math.h>

const glm::ivec2 WindowSize{400, 400};
static bool ShowTruthTables = false;

// Functions
void HandleGraphics();
void HandleLogic(vector<string>& Equations);

// Main
int wmain(int ArgumentCount, wchar_t** Arguments) {
    SetConsoleOutputCP(CP_UTF8);
    
    vector<string> Equations;
    
    bool DoGraphics = false;
    bool DoLogic = false;
    
    for (int i = 1; i < ArgumentCount; i++) {
        int Length = WideCharToMultiByte(CP_UTF8, 0, Arguments[i], -1, nullptr, 0, nullptr, nullptr);
        if (Length <= 0) continue;
        
        string Equation(Length - 1, '\0');
        WideCharToMultiByte(CP_UTF8, 0, Arguments[i], -1, Equation.data(), Length, nullptr, nullptr);
        
        if (Equation == "--debug" || Equation == "-d") { LogicSimplifier::Debug = true; LogicEvaluator::Debug = true; }
        else if (Equation == "--debug-logic-simplifier" || Equation == "-dls") LogicSimplifier::Debug = true;
        else if (Equation == "--debug-logic-evaluator" || Equation == "-dle") LogicEvaluator::Debug = true;
        else if (Equation == "--show-truth-tables" || Equation == "-stt") ShowTruthTables = true;
        else if (Equation == "--logic" || Equation == "-l") DoLogic = true;
        else if (Equation == "--graphics" || Equation == "-g") DoGraphics = true;
        else Equations.push_back(Equation);
    }
    
    if (DoLogic) HandleLogic(Equations);
    if (DoGraphics) HandleGraphics();
    
    return 0;
}

void HandleGraphics() {
    if (!glfwInit()) throw std::runtime_error("Failed to initialize GLFW.");
    
    // --{ Window Creations }--
    GraphicsEngine Engine{};
    OpenGLWindow Window{&Engine, (glm::ivec2)WindowSize};
    Window.Display();
    Window.Maximize();
    Window.SetBackgroundColorHex("#1e1e2eFF");
    
    // --{ Shaders }--
    Shader ShaderObject = Shader::FromSource(DefaultVertexShader_vert, DefaultFragmentShader_frag);
    
    vector<Shader*> Shaders = {&ShaderObject};
    Window.Update(Shaders);
    
    // --{ Objects }--
    const float Size = 100.0f;
    
    vector<BaseVector> SquareVertices = {
        BaseVector(glm::vec3(0.0f, Size, 0.0f), glm::vec2(0.0f, 0.0f), std::nullopt, std::vector<float>{1.0f, 0.2f, 0.2f, 1.0f}),
        BaseVector(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec2(0.0f, 0.0f), std::nullopt, std::vector<float>{1.0f, 0.2f, 0.2f, 1.0f}),
        BaseVector(glm::vec3(Size, 0.0f, 0.0f), glm::vec2(0.0f, 0.0f), std::nullopt, std::vector<float>{1.0f, 0.2f, 0.2f, 1.0f}),
        BaseVector(glm::vec3(Size, Size, 0.0f), glm::vec2(0.0f, 0.0f), std::nullopt, std::vector<float>{1.0f, 0.2f, 0.2f, 1.0f})
    };
    
    vector<GLuint> SquareIndices = {
        0, 1, 2,
        0, 2, 3
    };
    
    int Square = CreateEntity(ShaderObject, SquareVertices, SquareIndices);
    AnchorPoints[Square] = glm::vec2(0.5f, 0.5f);
    PositionScales[Square] = glm::vec2(0.5f, 0.5f);
    Positions[Square] = glm::vec3(0.0f, 0.0f, 0.0f);
    Generate(Square);
    SetDefaultUniforms(Square);
    GetEntitySize(glm::vec2(Window.GetSize()), Square);
    
    int SquareId = Engine.AddEntity(Square);
    
    // --{ Render Loop }--
    auto UpdateLoop = [Square](double DeltaTime){
        Rotation(glfwGetTime(), Square);
        Scales[Square] = abs(sin(glfwGetTime()));
    };
    
    Window.StartRenderLoop(UpdateLoop);
    
    // --{ Clean Up }--
    Engine.RemoveEntity(SquareId);
    ShaderObject.Delete();
    Window.Delete();
    glfwTerminate();
}

void HandleLogic(vector<string>& Equations) {
    unordered_set<LogicGate*> VisitedGates;
    
    using Clock = std::chrono::steady_clock;
    const auto TotalStart = Clock::now();
    
    for (auto& Equation : Equations) {
        if (LogicEvaluator::CanEvaluate(Equation)) std::cout << Equation + " → " + (LogicEvaluator::EvaluateEquation(Equation) ? "True" : "False") + "\n";
        else {
            vector<ASTNode> ASTEquations;
            ASTEquations.push_back(BooleanAlgebraASTTools::ParseEquation(Equation));
            ASTEquations.push_back(BooleanAlgebraASTTools::ParseEquation(LogicSimplifier::SimplifyEquation(Equation)));
            std::cout << Equation + " → " + LogicSimplifier::SimplifyEquation(Equation) + "\n";
            if (ShowTruthTables) LogicEvaluator::PrintTruthTable(ASTEquations);
            std::cout << "\n";
        }
    }
    
    const auto TotalEnd = Clock::now();
    const double TotalMs = std::chrono::duration<double, std::milli>(TotalEnd - TotalStart).count();
    const double AverageMs = Equations.empty() ? 0.0 : TotalMs / Equations.size();
    
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\nEquations: " << Equations.size() << "\n";
    std::cout << "Total time: " << TotalMs << " ms (" << TotalMs / 1000.0 << " s)\n";
    std::cout << "Average per equation: " << AverageMs << " ms\n";
}

/* 
./build/LogicSim.exe -l "((¬(¬A))∨B)" "((¬(¬A))∧(¬(¬B)))" "(A∧0)" "(A∨1)" "(A∧1)" "(A∨0)" "(A∧(¬A))" "(A∨(¬A))" "(¬(¬(¬A)))" "(¬(¬(A∧0)))" "(¬(¬(A∨1)))" "((A∧0)∨B)" "((A∨1)∧B)" "((A∧1)∨(B∧0))" "((A∨0)∧(B∧1))" "(¬((A∧0)∨B))" "(¬((A∨1)∧B))" "((¬(A∧B))∧A)" "((¬(A∨B))∨A)" "(¬((A∧1)∨0))"

((¬(¬A))∨B) → (A∨B)
((¬(¬A))∧(¬(¬B))) → (A∧B)
(A∧0) → 0
(A∨1) → 1
(A∧1) → A
(A∨0) → A
(A∧(¬A)) → 0
(A∨(¬A)) → 1
(¬(¬(¬A))) → (¬A)
(¬(¬(A∧0))) → 0
(¬(¬(A∨1))) → 1
((A∧0)∨B) → B
((A∨1)∧B) → B
((A∧1)∨(B∧0)) → A
((A∨0)∧(B∧1)) → (A∧B)
(¬((A∧0)∨B)) → (¬B)
(¬((A∨1)∧B)) → 0
((¬(A∧B))∧A) → ((¬(A∧B))∧A)
((¬(A∨B))∨A) → ((¬(A∨B))∨A)
(¬((A∧1)∨0)) → (¬A)
*/