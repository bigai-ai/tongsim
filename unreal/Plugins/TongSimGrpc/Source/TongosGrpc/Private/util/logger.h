#pragma once
#include "Containers/StringConv.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <cstring>

namespace tongos
{
	constexpr int DEBUG = 0;
	constexpr int INFO = 1;
	constexpr int WARN = 2;
	constexpr int FATAL = 4;

	void TONGOSGRPC_API setLogLevel(int log_level);
	void TONGOSGRPC_API closeLogFile();

	//   // This effectively ignores overflow.
	//   int_type overflow(int_type ch) { return ch; }
	// };

	static const char* basename(const char* filepath)
	{
		const char* base = strrchr(filepath, '/');
#if defined(WIN32) || defined(_WIN32) || defined(__WIN32)
		if (!base)
			base = strrchr(filepath, '\\');
#endif
		return base ? (base + 1) : filepath;
	}

	class TONGOSGRPC_API Logger
	{
	public:
		Logger(const char* filepath, int line, int level);
		~Logger();

		template <typename T>
		friend std::ostream& operator<<(Logger&& logger, T&& t)
		{
			logger.oss << t;
			return logger.oss;
		}

	private:
		std::ostringstream oss;
		int level_;
	};

	class BlankLogger
	{
	public:
		BlankLogger()
		{
		}

		template <typename T>
		friend const BlankLogger& operator<<(const BlankLogger& logger, T&& t)
		{
			return logger;
		}
	};

#define tonglog(level)                                                              \
  Logger { __FILE__, __LINE__, level}
} // namespace tongos
