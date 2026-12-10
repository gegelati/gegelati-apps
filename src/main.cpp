#include <cfloat>
#include <cmath>
#include <iostream>
#include <memory>
#include <thread>

#include <gegelati.h>

#include "pendulum.h"
//#include "aleWrapper.h"
//#include "stickGame.h"
//#include "ticTacToe.h"
//#include "gridWorld.h"
//#include "lunarLander.h"
//#include "mountainCar.h"

int main(int argc, char* argv[])
{
	const uint64_t nbGenerations = argc > 1 ? std::stoull(argv[1]) : 1000;
	const uint64_t seed = argc > 2 ? std::stoull(argv[2]) : 0;

	// Problem
	auto env = std::make_shared<Pendulum>(true, std::vector<double>{0.5, 1.0});
	auto problem = std::make_shared<Evaluation::ReinforcementProblem>(env, seed, "lunar");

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
	auto lgpRep = std::make_shared<Representations::LGP>(
		problem->getInputDimensions(), Data::DataType::type<double>({8}), set,
		Data::DataType::type<double>({1}), 1, 20);
	lgpRep->addOutputFunction(
		std::make_unique<ActivationFunctions::ReplaceNaN<double>>(
			lgpRep->getDimensionFlow().getOutputDimension(), -std::numeric_limits<double>::infinity()));

	auto tpgRep = std::make_shared<Representations::TPG>(problem->getInputDimensions(), 3, 2, 10);

	// Evolution
	Evolution::OriginTPGEvolutionConfig config;
	config.problem = problem;
	config.memberRepresentation = lgpRep;
	config.representation = tpgRep;
	config.sizePopulation = 300;
	config.nbOffspring = 1000;
	config.nbTrainingIterations = 5;
	config.nbThreads = 20;
	config.isArchiveFixed=false;
	config.teamDestinationProbability = 0.1;
	config.protectAggregated = true;
	config.addTest = true;
	config.renderTest = true; 
	std::shared_ptr<Evolution::Module> module = config.buildModule();

	module->evolve(nbGenerations, seed);

	return 0;
}
