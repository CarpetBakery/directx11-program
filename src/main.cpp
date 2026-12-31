#include "systemclass.h"

// Following this series of tutorials:
// https://www.rastertek.com/dx11win10tut05.html

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR pScmdline, int iCmdshow)
{
	SystemClass* system = nullptr;
	SystemClassDesc system_desc{};
	bool result;
	
	// Config system
	system_desc.show_cursor = true;
	// system_desc.screen_width = 100;
	// system_desc.screen_height = 100;
	
	// Create the system object.
	system = new SystemClass();

	// Initialize and run the system object.
	result = system->initialize(system_desc);
	if(result)
	{
		system->run();
	}

	// Shutdown and release the system object.
	system->shutdown();
	delete system;
	system = nullptr;

	return 0;
}
