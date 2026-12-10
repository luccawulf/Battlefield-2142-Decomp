#include "IosLaunch.h"

#include "Platform/Platform.h"

#include <SDL3/SDL.h>

#include <sys/sysctl.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#ifndef OPENBF2142_VERSION
#define OPENBF2142_VERSION "dev"
#endif
#ifndef OPENBF2142_BUILD
#define OPENBF2142_BUILD "0"
#endif

namespace openbf2142 {

namespace {

namespace fs = std::filesystem;

constexpr const char* kOptionsFile = "OpenBF2142-options.txt";
constexpr const char* kGameFolder = "Battlefield 2142";

// Written to Documents the first time; the player can edit it in the Files app.
constexpr const char* kDefaultOptions =
	"# OpenBF2142's start-up options: the same as the bf2142 command line\n"
	"# (see the project's README), any number on a line. Lines starting with #\n"
	"# are ignored. {Documents} is this app's Documents folder.\n"
	"#\n"
	"# The game's files: copy your Battlefield 2142 folder (1.51 with the\n"
	"# OpenSpy patch) into Documents, so that this path holds its mods folder.\n"
	"--game \"{Documents}/Battlefield 2142\"\n"
	"# The main menu in the app's window.\n"
	"--menu --view\n"
	"# Everything the game prints, for sending back after a test.\n"
	"--log \"{Documents}/openbf2142-log.txt\"\n"
	"# More examples (remove the # to use one):\n"
	"# --menu +level Camp_Gibraltar +gameMode gpm_sp +mapSize 16 --bots 15\n"
	"# +modPath mods/Project_Remaster_v17_Offline\n";

std::string g_documents;
std::string g_optionsPath;
bool g_wroteDefaults = false;
std::vector<std::string> g_arguments;
std::vector<char*> g_argv;

std::string documentsFolder()
{
	const char* home = std::getenv("HOME");
	return std::string(home && *home ? home : ".") + "/Documents";
}

// One line's arguments: split at spaces, except inside double quotes.
void splitLine(const std::string& line, std::vector<std::string>& out)
{
	std::string current;
	bool quoted = false, any = false;
	for (const char c : line) {
		if (c == '"') {
			quoted = !quoted;
			any = true;
		} else if ((c == ' ' || c == '\t') && !quoted) {
			if (any) {
				out.push_back(current);
			}
			current.clear();
			any = false;
		} else if (c != '\r') {
			current += c;
			any = true;
		}
	}
	if (any) {
		out.push_back(current);
	}
}

std::string replaceAll(std::string text, const std::string& from, const std::string& to)
{
	for (size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size())) {
		text.replace(at, from.size(), to);
	}
	return text;
}

std::string sysctlText(const char* name)
{
	char buffer[128] = {};
	size_t size = sizeof(buffer) - 1;
	return sysctlbyname(name, buffer, &size, nullptr, 0) == 0 ? std::string(buffer) : std::string("?");
}

} // namespace

bool prepareLaunch(int& argc, char**& argv)
{
	g_documents = documentsFolder();
	std::error_code error;
	fs::create_directories(g_documents, error);
	if (chdir(g_documents.c_str()) != 0) {
		std::fprintf(stderr, "openbf2142: cannot enter %s\n", g_documents.c_str());
	}
	g_optionsPath = g_documents + "/" + kOptionsFile;
	if (!fs::exists(g_optionsPath, error)) {
		std::ofstream(g_optionsPath) << kDefaultOptions;
		g_wroteDefaults = true;
	}
	std::string text;
	{
		std::ifstream in(g_optionsPath);
		std::stringstream all;
		all << in.rdbuf();
		text = all.str();
	}
	if (text.empty()) {
		text = kDefaultOptions;
	}

	g_arguments = {argc > 0 && argv[0] ? argv[0] : "OpenBF2142"};
	std::istringstream lines(text);
	std::string line;
	while (std::getline(lines, line)) {
		const size_t first = line.find_first_not_of(" \t\r");
		if (first == std::string::npos || line[first] == '#') {
			continue;
		}
		std::vector<std::string> words;
		splitLine(line, words);
		for (std::string& word : words) {
			g_arguments.push_back(replaceAll(word, "{Documents}", g_documents));
		}
	}

	// The engine's console tables ship inside the app (symbols/, beside the program).
	bool hasApi = false;
	std::string game, log;
	for (size_t i = 1; i < g_arguments.size(); ++i) {
		hasApi = hasApi || g_arguments[i] == "--api";
		if (g_arguments[i] == "--game" && i + 1 < g_arguments.size()) {
			game = g_arguments[i + 1];
		}
		if (g_arguments[i] == "--log" && i + 1 < g_arguments.size()) {
			log = g_arguments[i + 1];
		}
	}
	// The last run's log is kept beside the new one (openbf2142-log-previous.txt):
	// a test that ends in another launch keeps the one that went wrong.
	if (!log.empty() && fs::exists(log, error)) {
		const fs::path path(log);
		const fs::path previous = path.parent_path() / (path.stem().string() + "-previous" + path.extension().string());
		fs::rename(path, previous, error);
	}
	if (!hasApi) {
		const std::string symbols = platform::executableDirectory() + "symbols/";
		for (const char* table : {"BF2142.exe.console.csv", "RendDX9_ori.dll.console.csv"}) {
			g_arguments.push_back("--api");
			g_arguments.push_back(symbols + table);
		}
	}

	// Without the game's files nothing can start: say where they go.
	if (game.empty()) {
		game = g_documents + "/" + kGameFolder;
	}
	if (!fs::is_directory(fs::path(game) / "mods" / "bf2142", error)) {
		const std::string message = "Battlefield 2142's files are not there yet.\n\n"
									"Copy your Battlefield 2142 folder (version 1.51 with the OpenSpy patch) into this app's "
									"Documents folder (Files app: On My iPad, OpenBF2142), so that this folder exists:\n\n"
			+ game + "/mods/bf2142\n\nThen open the app again. The options are in " + kOptionsFile + ".";
		std::fprintf(stderr, "openbf2142: %s\n", message.c_str());
		// Keep a note in Documents too, beside the options file.
		std::ofstream(g_documents + "/openbf2142-log.txt") << "OpenBF2142 iOS " << OPENBF2142_VERSION << " (build "
														   << OPENBF2142_BUILD << ")\n" << message << "\n";
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "OpenBF2142", message.c_str(), nullptr);
		return false;
	}

	g_argv.clear();
	for (std::string& argument : g_arguments) {
		g_argv.push_back(argument.data());
	}
	g_argv.push_back(nullptr);
	argc = static_cast<int>(g_arguments.size());
	argv = g_argv.data();
	return true;
}

void printLaunchInfo()
{
	uint64_t memory = 0;
	size_t size = sizeof(memory);
	sysctlbyname("hw.memsize", &memory, &size, nullptr, 0);
	std::printf("OpenBF2142 iOS %s (build %s)\n", OPENBF2142_VERSION, OPENBF2142_BUILD);
	std::printf("device: %s, iOS %s, %.1f GB memory\n", sysctlText("hw.machine").c_str(),
		sysctlText("kern.osproductversion").c_str(), static_cast<double>(memory) / (1024.0 * 1024.0 * 1024.0));
	std::printf("options: %s%s\n", g_optionsPath.c_str(), g_wroteDefaults ? " (written with the defaults)" : "");
	std::fflush(stdout);
}

} // namespace openbf2142
