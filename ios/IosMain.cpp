// The iOS app's entry point. SDL_main.h turns main() below into SDL_main and
// supplies the real main(), which starts UIKit and then calls it. It lives
// here, not in src/Main/main.cpp, because SDL's `#define main SDL_main` would
// also rename main.cpp's `main` namespaces.
#include <SDL3/SDL_main.h>

int openbf2142Main(int argc, char** argv); // src/Main/main.cpp

int main(int argc, char* argv[])
{
	return openbf2142Main(argc, argv);
}
