#include <charconv>
#include <thread>
#include <vector>
#include <iostream>
#include <syncstream>


void Worker(int index)
{
	std::osyncstream(std::cout) << "The flow " << index << " is doing its job.\n";
}

int main(int argc, char* argv[])
{
	if (argc < 2)
	{
		std::cout << "ERROR: The number of threads is missing.";
		return 1;
	}
	std::string_view arg = argv[1];
	int threadCount = 0;
	auto [ptr, ec] = std::from_chars(arg.data(), arg.data() + arg.size(), threadCount);
	if (ec != std::errc{} || ptr != arg.data() + arg.size())
	{
		std::cout << "ERROR: \"" << arg << "\" is not a valid integer.\n";
		return 1;
	}

	if (threadCount <= 0)
	{
		std::cout << "ERROR: thread count must be > 0.\n";
		return 1;
	}

	std::vector<std::jthread> threads;
	threads.reserve(threadCount);
	for (int i = 1; i <= threadCount; ++i)
	{
		threads.emplace_back(Worker, i);
	}

	return 0;
}
