//вариант 2
//Вертикальные полосы
//Матрица пикселей делится на N вертикальных полос, по одной на поток.

//build\Release\Blur.exe test2.bmp out.bmp 1 15
//build\Release\Blur.exe test2.bmp out16.bmp 16 15
//build\Release\Blur.exe test1.bmp out.bmp 1 25
//start /wait /b /affinity 3 blur.exe test1.bmp out.bmp 1 15

//start /wait /b /affinity 1 build\Release\Blur.exe test2.bmp out.bmp 8 15 

#include "stb_image.h"
#include "stb_image_write.h"
#include <cstdint>
#include <vector>
#include <charconv>
#include <string>
#include <iostream>
#include <algorithm>
#include <stop_token>
#include <chrono>
#include <thread>


struct Rect
{
	int x0, y0, x1, y1;
};

struct Pixel
{
	uint8_t b, g, r, a;
};

struct Image
{
	int width = 0;
	int height = 0;
	std::vector<Pixel> data;

	Pixel& at(int x, int y) { return data[y * width + x]; }
	const Pixel& at(int x, int y) const { return data[y * width + x]; }
};

bool IsNumber(const char* param)
{
	int value = 0;
	const char* begin = param;
	const char* end = param + std::strlen(param);
	auto [ptr, ec] = std::from_chars(begin, end, value);

	if (ec != std::errc{} || ptr != end)
	{
		return false;
	}
	return true;
}

bool ReadBmp(const std::string& path, Image& img)
{
	int width = 0, height = 0, channelsInFile = 0;
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &channelsInFile, 4);
	if (!data)
	{
		std::cerr << "stb: cannot load '" << path << "': " << stbi_failure_reason() << "\n";
		return false;
	}
	if (width <= 0 || height <= 0)
	{
		stbi_image_free(data);
		return false;
	}

	img.width = width;
	img.height = height;
	img.data.resize(static_cast<size_t>(width) * height);

	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			const unsigned char* p = data + (static_cast<size_t>(y) * width + x) * 4;
			img.at(x, y) = Pixel{ p[2], p[1], p[0], p[3] };
		}
	}
	stbi_image_free(data);
	return true;
}

bool WriteBmp(const std::string& path, const Image& img)
{
	const int width = img.width;
	const int height = img.height;
	if (width <= 0 || height <= 0)
	{
		return false;
	}

	std::vector<unsigned char> data(static_cast<size_t>(width) * height * 3);

	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			const Pixel& px = img.at(x, y);
			unsigned char* p = data.data() + (static_cast<size_t>(y) * width + x) * 3;
			p[0] = px.r;
			p[1] = px.g;
			p[2] = px.b;
		}
	}

	int result = stbi_write_bmp(path.c_str(), width, height, 3, data.data());
	if (result == 0)
	{
		std::cerr << "stb: cannot write '" << path << "'\n";
		return false;
	}
	return true;
}

static void BlurRect(const Image& src, Image& dst, Rect rc, int radius)
{
	const int width = src.width;
	const int height = src.height;
	const int r = radius;
	const int area = (2 * r + 1) * (2 * r + 1);

	for (int y = rc.y0; y < rc.y1; ++y)
	{
		for (int x = rc.x0; x < rc.x1; ++x)
		{
			uint32_t sumB = 0, sumG = 0, sumR = 0;
			for (int dy = -r; dy <= r; ++dy)
			{
				const int py = std::clamp(y + dy, 0, height - 1);
				for (int dx = -r; dx <= r; ++dx)
				{
					const int px = std::clamp(x + dx, 0, width - 1);
					const Pixel& p = src.at(px, py);
					sumB += p.b;
					sumG += p.g;
					sumR += p.r;
				}
			}
			Pixel& out = dst.at(x, y);
			out.b = static_cast<uint8_t>(sumB / area);
			out.g = static_cast<uint8_t>(sumG / area);
			out.r = static_cast<uint8_t>(sumR / area);
			out.a = 255;
		}
	}
}

std::vector<std::vector<Rect>> MakeWork(int width, int height, int threadCount)
{
	std::vector<std::vector<Rect>> result(threadCount);
	int x0 = 0;
	for (int i = 0; i < threadCount; ++i)
	{
		const int x1 = static_cast<int>(static_cast<long long>(i + 1) * width / threadCount);
		if (x1 > x0)
		{
			result[i].push_back(Rect{ x0, 0, x1, height });
		}
		x0 = x1;
	}
	return result;
}

void Worker(std::stop_token st, const Image& src, Image& dst, std::vector<Rect> rects, int radius)
{
	(void)st;
	for (const Rect& rc : rects)
	{
		BlurRect(src, dst, rc, radius);
	}
}

int main(int argc, char* argv[])
{
	if (argc < 4 || argc > 5)
	{
		std::cerr << "Usage: blur <input.bmp> <output.bmp> <threads> [radius]\n";
		return 1;
	}

	const std::string inputFile = argv[1];
	const std::string outputFile = argv[2];

	if (!IsNumber(argv[3]))
	{
		std::cerr << "Error: the number of threads must be a number.\n";
		return 1;
	}
	const int threadCount = std::stoi(argv[3]);
	if (threadCount < 1 || threadCount > 256)
	{
		std::cerr << "Error: thread count must be in [1, 256], got "
				  << threadCount << "\n";
		return 1;
	}

	int radius = 1;
	if (argc == 5)
	{
		if (!IsNumber(argv[4]))
		{
			std::cerr << "Error: the radius must be a number.\n";
			return 1;
		}
		radius = std::stoi(argv[4]);
		if (radius < 0)
		{
			std::cerr << "Error: radius must be >= 0, got " << radius << "\n";
			return 1;
		}
	}

	Image src;
	if (!ReadBmp(inputFile, src))
	{
		return 1;
	}

	Image dst;
	dst.width = src.width;
	dst.height = src.height;
	dst.data.assign(static_cast<size_t>(src.width) * src.height, Pixel{ 0, 0, 0, 255 });

	auto work = MakeWork(src.width, src.height, threadCount);

	const auto start = std::chrono::steady_clock::now();
	{
		std::vector<std::jthread> threads;
		for (int k = 0; k < threadCount; ++k)
		{
			threads.emplace_back(Worker, std::cref(src), std::ref(dst),
				std::move(work[k]), radius);
		}
	}
	const auto finish = std::chrono::steady_clock::now();
	const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(finish - start).count();

	if (!WriteBmp(outputFile, dst))
	{
		std::cerr << "Error: cannot write output file: " << outputFile << "\n";
		return 1;
	}

	std::cout << threadCount << ","
			  << radius << ","
			  << std::thread::hardware_concurrency() << ","
			  << ms << "\n";

	return 0;
}