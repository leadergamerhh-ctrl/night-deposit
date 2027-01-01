// The rules of Core/ for the small Unreal test. Everything in Trial/ and its tests takes them from here, never by itself:
// the two big headers bring a helper of the same name, and Unreal's default of fast, careless float arithmetic is switched off for them,
// so that a walk and a chase go the same way as in the browser.
#pragma once
#include <functional> // for std::greater: NRRoom.h and NRWorld.h use it before NRJob.h brings it
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4244 4267 4305 4456 4457 4458 4459 4701 4703 4996) // shortened numbers and reused names: the rules are checked by their own tests, not by Unreal's stricter list
#pragma float_control(precise, on, push)
#endif
#include "Core/NRJob.h"
#include "Core/NRClimb.h"
#define YawOf YawOfDrive
#include "Core/NRDrive.h"
#undef YawOf
#include "Core/NRDay.h"
#include "Core/NRScenes.h"
#include "Core/NRStores.h" // step 3, until now only for what the city and the pin board show
#include "Core/NRSpy.h"
#if defined(_MSC_VER)
#pragma float_control(pop)
#pragma warning(pop)
#endif
