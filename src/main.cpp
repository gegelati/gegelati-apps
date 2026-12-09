#include <cfloat>
#include <cmath>
#include <iostream>
#include <memory>
#include <thread>

#include <gegelati.h>

#include "pendulum.h"

int main(int argc, char* argv[])
{
    const uint64_t nbGenerations = argc > 1 ? std::stoull(argv[1]) : 1000;
    const uint64_t seed = argc > 2 ? std::stoull(argv[2]) : 0;

    // Problem
    auto env = std::make_shared<Pendulum>();
    auto problem = std::make_shared<Evaluation::ReinforcementProblem>(env, seed, "Pendulum");

    // Instructions
    Instructions::Set set;
    auto minus = [](double a, double b) -> double { return a - b; };
    auto add = [](double a, double b) -> double { return a + b; };
    auto mult = [](double a, double b) -> double { return a * b; };
    auto div = [](double a, double b) -> double { return a / b; };
    auto max = [](double a, double b) -> double { return std::max(a, b); };
    auto ln = [](double a) -> double { return std::log(a); };
    auto exp = [](double a) -> double { return std::exp(a); };
    auto cos = [](double a) -> double { return std::cos(a); };
    auto sin = [](double a) -> double { return std::sin(a); };

    set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(minus));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(add));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(mult));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(div));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double, double>>(max));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(ln));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(exp));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(cos));
    set.add(std::make_shared<Instructions::LambdaInstruction<double, double>>(sin));

    // Representation: one output register per action, the chosen action is the arg max.
    auto representation = std::make_shared<Representations::LGP>(
        problem->getInputDimensions(), Data::DataType::type<double>({8}), set,
        Data::DataType::type<double>({1}), 1, 20);
    representation->addOutputFunction(
        std::make_unique<ActivationFunctions::ReplaceNaN<double>>(
            representation->getDimensionFlow().getOutputDimension(), -std::numeric_limits<double>::infinity()));
    representation->addOutputFunction(
        std::make_unique<ActivationFunctions::Tanh<double>>(representation->getDimensionFlow().getOutputDimension()));

    // Evolution
    Evolution::BasicEvolutionConfig config;
    config.problem = problem;
    config.representation = representation;
    config.sizePopulation = 300;
    config.nbOffspring = 1000;
    config.nbTrainingIterations = 5;
    config.nbThreads = 20;
    config.addTest = true;    // Test the best individual at each generation,
    config.renderTest = true; // and show it (in a window for the pendulum, while the training goes on).
    std::shared_ptr<Evolution::Module> module = config.buildModule();

    module->evolve(nbGenerations, seed);

    return 0;
}
