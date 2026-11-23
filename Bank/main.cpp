#include "Bank/Economy.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <string>

std::atomic<bool> g_stop{ false };

static void OnSignal(int)
{
	g_stop.store(true);
}

int main(int argc, char** argv)
{
	std::string mode;
	int seconds = 0;
	bool quiet = false;

	for (int i = 1; i < argc; ++i)
	{
		std::string arg = argv[i];
		if (arg == "--mode" && i + 1 < argc)
		{
			mode = argv[++i];
		}
		else if (arg == "--seconds" && i + 1 < argc)
		{
			seconds = std::stoi(argv[++i]);
		}
		else if (arg == "--quiet")
		{
			quiet = true;
		}
		else
		{
			std::cout << "ERROR: Unknown argument: " << arg << "\n";
			return 1;
		}
	}

	if (seconds <= 0)
	{
		std::cout << "ERROR: seconds must be positive\n";
		return 1;
	}
	if (mode != "single" && mode != "parallel")
	{
		std::cout << "ERROR: bad mode: " << mode << "\n";
		return 1;
	}

	std::signal(SIGINT, OnSignal);

	Money initialAmount = 1000;
	Economy economy(initialAmount, quiet);

	if (mode == "single")
	{
		economy.RunSingle(seconds);
	}
	else
	{
		economy.RunParallel(seconds);
	}

	const auto opsCnt = economy.GetOperationsCount();
	const double sec = economy.GetExecutionTime();
	std::cout << "Operations: " << opsCnt
			  << ", time: " << sec << " s" << "\n";

	economy.CheckInvariants();
	return 0;
}