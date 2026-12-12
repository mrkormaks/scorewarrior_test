#include "BattleRunner.hpp"

#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char** argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: sw_battle_test <scenario file>\n";
		return 1;
	}

	try
	{
		std::ifstream input(argv[1]);
		if (!input)
		{
			throw std::runtime_error(std::string("Cannot open scenario: ") + argv[1]);
		}

		sw::BattleRunner runner;
		runner.Run(input);
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
	return 0;
}
