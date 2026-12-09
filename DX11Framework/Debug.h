#pragma once
#include <iostream>
#include <sstream>
#include <fstream>
#include <Windows.h>
#include <errno.h>

#define LOGPATH "Logs/MessageLog.txt"
#define DEBUGPATH "Logs/DebugLog.txt"

namespace Debug
{
	namespace
	{

		enum Verbosity
		{
			Message,
			Warning,
			Error
		};

		/// <summary>
		/// Get the Date/Time
		/// </summary>
		tm GetTime()
		{
			time_t timestamp = time(&timestamp);
			tm sysTime;
			errno_t err = localtime_s(&sysTime, &timestamp);
		
		
			//Check if the time was successfully gathered.
			char buff[128];
			err = strerror_s(buff, 128, err);
			if(err == 0) return sysTime;
			else
			{
				std::fstream(DEBUGPATH, std::ios_base::app) << buff;
				return tm();
			}

			return sysTime;
		}

		/// <summary>
		/// Resets the Debug and Message Logs. 
		/// </summary>
		void ResetLogs()
		{
			std::fstream debugLog(DEBUGPATH, std::ios_base::trunc | std::ios_base::out);
			std::fstream messageLog(LOGPATH, std::ios_base::trunc | std::ios_base::out);
			if (debugLog.bad()) 
				debugLog.open(DEBUGPATH, std::ios_base::out);
			if (messageLog.bad()) 
				messageLog.open(LOGPATH, std::ios_base::out);


			tm time = GetTime(); 
			std::stringstream timeStr;
			timeStr << time.tm_mday << "/" << (time.tm_mon + 1) << "/" << (time.tm_year + 1900) <<
				"[" << time.tm_hour << ":" << time.tm_min << "." << time.tm_sec << "]";
			

			debugLog << "Date/Time: " << timeStr.str() << '\n';
			messageLog << "Date/Time: " << timeStr.str() << '\n';


			debugLog.close();
			messageLog.close();
		}

		/// <summary>
		/// Adds message to Debug File specified at DEBUGPATH.
		/// </summary>
		/// <param name="Message">What will be written.</param>
		/// <param name="Type">The severity of the message.</param>
		void Log(std::string Message, Verbosity Type = Warning)
		{
			tm sysTime = GetTime();

			std::stringstream strTime;
			strTime << "[" << sysTime.tm_hour << ":" << sysTime.tm_min << "." << sysTime.tm_sec << "]";

			if (Type == Verbosity::Warning)
			{
				std::fstream logFile(LOGPATH, std::ios_base::app);
				std::fstream debugFile(DEBUGPATH, std::ios_base::app);
				logFile << strTime.str() << " Log: " << Message << "\n";
				debugFile << strTime.str() << " Warning: " << Message << "\n";
				logFile.close();
				debugFile.close();
			}
			else 
			{	
				std::fstream file;

				if (Type == Verbosity::Message) file.open(LOGPATH, std::ios_base::app);
				else file.open(DEBUGPATH, std::ios_base::app);
			
				if (file.bad())
				{
					std::string msg = "Debug or Log File does not exist!";
					msg.append(Message);
					MessageBoxA(NULL, msg.c_str(), NULL, MB_OK);
					return;
				}

				file << strTime.str() << Message << "\n";
				file.close();
			}
		}
	}
}