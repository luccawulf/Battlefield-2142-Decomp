// The iOS app's OpenAL: OpenAL Soft, built for iOS by ios/build.sh and linked
// into the app. src/Sound/SoundEngine/BfOpenAL.cpp asks for its functions by
// name, as it does from the library it loads on the desktop; naming them here
// also keeps the linker from leaving them out.
#define AL_LIBTYPE_STATIC
#include <AL/al.h>
#include <AL/alc.h>

#include <cstring>

void* openbf2142OpenALSymbol(const char* name)
{
	struct Entry {
		const char* name;
		void* function;
	};
#define OPENBF2142_AL(f) {#f, reinterpret_cast<void*>(&f)}
	static const Entry kTable[] = {
		OPENBF2142_AL(alGetInteger),
		OPENBF2142_AL(alGetString),
		OPENBF2142_AL(alGetError),
		OPENBF2142_AL(alIsExtensionPresent),
		OPENBF2142_AL(alGetProcAddress),
		OPENBF2142_AL(alGetEnumValue),
		OPENBF2142_AL(alListenerf),
		OPENBF2142_AL(alListenerfv),
		OPENBF2142_AL(alListener3f),
		OPENBF2142_AL(alGetListenerfv),
		OPENBF2142_AL(alGenSources),
		OPENBF2142_AL(alDeleteSources),
		OPENBF2142_AL(alSourcei),
		OPENBF2142_AL(alSourcef),
		OPENBF2142_AL(alSourcefv),
		OPENBF2142_AL(alGetSourcei),
		OPENBF2142_AL(alGetSourcef),
		OPENBF2142_AL(alGetSourcefv),
		OPENBF2142_AL(alSourcePlay),
		OPENBF2142_AL(alSourceStop),
		OPENBF2142_AL(alSourceRewind),
		OPENBF2142_AL(alGenBuffers),
		OPENBF2142_AL(alDeleteBuffers),
		OPENBF2142_AL(alBufferData),
		OPENBF2142_AL(alGetBufferi),
		OPENBF2142_AL(alSourceUnqueueBuffers),
		OPENBF2142_AL(alSourceQueueBuffers),
		OPENBF2142_AL(alDopplerFactor),
		OPENBF2142_AL(alDistanceModel),
		OPENBF2142_AL(alcCreateContext),
		OPENBF2142_AL(alcMakeContextCurrent),
		OPENBF2142_AL(alcDestroyContext),
		OPENBF2142_AL(alcGetError),
		OPENBF2142_AL(alcOpenDevice),
		OPENBF2142_AL(alcCloseDevice),
		OPENBF2142_AL(alcIsExtensionPresent),
		OPENBF2142_AL(alcGetString),
		OPENBF2142_AL(alcGetIntegerv),
		OPENBF2142_AL(alcGetProcAddress),
	};
#undef OPENBF2142_AL
	for (const Entry& entry : kTable) {
		if (std::strcmp(entry.name, name) == 0) {
			return entry.function;
		}
	}
	// Anything else (the EFX and extension functions): OpenAL Soft's own lookup.
	return alGetProcAddress(name);
}
